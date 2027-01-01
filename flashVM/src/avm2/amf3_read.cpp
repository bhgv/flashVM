/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode bounded AMF3 values with rooted object, trait and string references.
 * RU: Декодировать ограниченные значения AMF3 с удержанием объектов, описаний и строк.
 */
#include "activation.hpp"
#include "amf3.hpp"
#include "amf_contracts.hpp"
#include "byte_array_ids.h"
#include "vector_amf.hpp"
#include "amf3_dictionary.hpp"
#include "../core/numeric_words.hpp"
#include "../core/property_key.hpp"
#include "../core/string_internal.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/date_calendar.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/shared/sol.hpp"

namespace fvm_avm2
{
namespace
{
using fvm_sol::require; /* Report checked parse failures to the codec boundary. */
typedef fvm_detail::vector<FVM_Value> Values; /* Counted values rooted through the decoder. */


/* EN: Keep the names of sealed members and whether named values follow them.
 * RU: Хранить имена фиксированных полей и признак следующих за ними именованных значений. */
struct Trait
{
    FVM_Value alias; /* Counted alias, rooted by the string table. */
    bool external;   /* Guest-owned payload. */
    Values names; /* Names are owned by the string table. */
    bool dynamic; /* The record is followed by dynamic members. */
};


/* [GC:] EN: Own the AMF3 reference tables while borrowing a reading range from ByteArray.
 * RU: Владеть таблицами ссылок AMF3, заимствуя диапазон чтения из ByteArray. */
class Reader
{
    FVM_Context *context_;         /* Borrowed owner of decoded fields. */
    FVM_ExecutionWorkScope &work_; /* Shared budget for value and byte traversal. */
    Script *script_;               /* Borrowed activation, available for ByteArray callbacks. */
    const unsigned char *data_;   /* Borrowed immutable AMF3 source. */
    size_t size_;                  /* Available bytes at data_. */
    size_t at_;                    /* Bytes read in this value. */
    size_t limit_;                 /* Remaining budget for decoded data and references. */
    ByteArray snapshot_;            /* Owned input after the first guest callback is needed. */
    unsigned int call_depth_;      /* Depth of the initiating ByteArray operation. */
    FVM_Result nested_status_;     /* Reject a value after a partial nested read. */
    unsigned int encoding_;       /* Default encoding of a reconstructed ByteArray. */
    Values objects_;               /* Object references in first appearance order. */
    Values strings_;               /* Nonempty Strings in first appearance order. */
    fvm_detail::vector<Trait> traits_; /* Trait descriptors in first appearance order. */
    FVM_ValueVectorRootScope object_roots_; /* [GC:] Retain partial objects including cycles. */
    FVM_ValueVectorRootScope string_roots_; /* [GC:] Retain names and values across allocation. */


    /* EN: Account for native temporary data and owned references.
     * RU: Учесть временные нативные данные и сохраняемые ссылки. */
    void reserve(size_t bytes)
    {
        require(bytes <= limit_, FVM_OUT_OF_MEMORY);
        limit_ -= bytes;
    }


    /* EN: Borrow the next count bytes, raising EOF before any overread.
     * RU: Заимствовать count следующих байт с проверкой на конец данных. */
    const unsigned char *take(size_t count)
    {
        require(count <= size_ - at_, FVM_NOT_FOUND);
        const unsigned char *start = data_ + at_;
        at_ += count;
        return start;
    }


    /* EN: Read an unsigned AMF3 variable-width header or integer.
     * RU: Прочитать беззнаковый заголовок или целое AMF3 переменной длины. */
    unsigned long u29()
    {
        unsigned long value = 0;
        for (size_t i = 0; i < FVM_AMF3_VAR_SHORT_OCTETS; ++i)
        {
            const unsigned int next = *take(1);
            value = (value << FVM_AMF3_VAR_WIDTH) | (next & FVM_AMF3_VAR_PAYLOAD);
            if (!(next & FVM_AMF3_VAR_CONTINUES))
            {
                return value;
            }
        }
        return (value << FVM_AVM2_BYTE_BITS) | *take(1);
    }


    /* [GC:] EN: Decode an inline or referenced String, retaining embedded zero bytes.
     * RU: Прочитать строку по значению или ссылке, сохранив нулевые байты. */
    FVM_Value string()
    {
        const unsigned long header = u29();
        const size_t count = header >> FVM_AMF3_REF_SHIFT;
        if (!(header & FVM_AMF3_INLINE))
        {
            require(count < strings_.size());
            return strings_[count];
        }
        FVM_Value out;
        if (!count)
        {
            fvm_value_string(&out, "");
            return out; /* Empty Strings never occupy reference slots. */
        }
        const char *text = reinterpret_cast<const char *>(take(count));
        reserve(sizeof(FVM_Value));
        reserve(count);
        const FVM_Result charged = charge_byte_array(work_, count);
        require(charged == FVM_OK, charged);
        require(fvm_utf8_validate(text, count, 0) == FVM_UTF8_OK);
        const FVM_Result status = fvm_value_string_bytes(&out, text, count);
        const FVM_Result owned = fvm_native_result(context_, status, &out);
        require(owned == FVM_OK, owned);
        strings_.push_back(out);
        return out;
    }


    /* EN: Check both the reference index and the kind required by its marker.
     * RU: Проверить индекс ссылки и тип, обозначенный маркером. */
    FVM_Value reference(size_t index, int kind)
    {
        require(index < objects_.size());
        const int actual = objects_[index].object->resource_kind;
        require(actual == kind || (kind == FVM_RESOURCE_OBJECT && actual == FVM_RESOURCE_AVM2_INSTANCE));
        return objects_[index];
    }


    /* [GC:] EN: Insert one decoded field directly into owned data and track indexed length.
     * RU: Записать декодированное поле в собственные данные и обновить длину по индексу. */
    void field(FVM_Object &object, const FVM_Value &name, const FVM_Value &value, bool array)
    {
        const size_t size = fvm_string_size(name);
        fvm_detail::string key(name.string, size);
        unsigned long index;
        if (fvm_property_terminated(key) && fvm_as_index(key.c_str(), &index))
        {
            reserve(sizeof(fvm_detail::map<unsigned long, FVM_Value>::entry));
            object.indexed[index] = value;
            if (array && index >= object.resource_result.number)
            {
                fvm_value_number(&object.resource_result, static_cast<double>(index) + 1);
            }
        }
        else
        {
            require(!array || key != "length");
            reserve(sizeof(fvm_detail::map<fvm_detail::string, FVM_Value>::entry));
            reserve(size);
            object.properties[key] = value;
        }
    }


    /* [GC:] EN: Read local names until the AMF3 terminator, publishing each field into owner.
     * RU: Читать имена до завершителя AMF3 и сохранять поля в owner. */
    void named(FVM_Object &owner, unsigned int depth, bool array)
    {
        for (;;)
        {
            const FVM_Value name = string();
            if (!fvm_string_size(name))
            {
                return;
            }
            const FVM_Value child = value(depth);
            field(owner, name, child, array);
        }
    }


    /* [GC:] EN: Open an Array, expose its reference before reading any children, and restore indices.
     * RU: Создать Array, зарегистрировать ссылку до чтения дочерних значений и восстановить индексы. */
    FVM_Value array(unsigned int depth)
    {
        const unsigned long header = u29();
        const size_t count = header >> FVM_AMF3_REF_SHIFT;
        if (!(header & FVM_AMF3_INLINE))
        {
            return reference(count, FVM_RESOURCE_ARRAY);
        }
        require(count < size_ - at_, FVM_NOT_FOUND); /* A terminator and at least one byte per item. */
        reserve(sizeof(FVM_Object) + sizeof(FVM_Value));
        FVM_Object *object = 0;
        const FVM_Result status = fvm_array_create_like(context_, 0, static_cast<unsigned long>(count), &object, true);
        require(status == FVM_OK, status);
        const FVM_Value out = fvm_movieclip_storage::object(object);
        objects_.push_back(out);
        named(*object, depth + 1, true);
        require(count <= size_ - at_, FVM_NOT_FOUND);
        for (size_t i = 0; i < count; ++i)
        {
            reserve(sizeof(fvm_detail::map<unsigned long, FVM_Value>::entry));
            const FVM_Value child = value(depth + 1);
            object->indexed[static_cast<unsigned long>(i)] = child;
        }
        return out;
    }


    /* [GC:] EN: Load an inline trait or recover it by reference before reading values.
     * RU: Прочитать описание типа или получить его по ссылке до чтения значений. */
    size_t trait(unsigned long header)
    {
        if (!(header & FVM_AMF3_INLINE_TRAITS))
        {
            const size_t index = header >> FVM_AMF3_TRAIT_INDEX_SHIFT;
            require(index < traits_.size());
            return index;
        }

        const size_t count = header >> FVM_AMF3_TRAIT_COUNT_SHIFT;
        require(count < size_ - at_, FVM_NOT_FOUND); /* An alias and at least one byte per name. */
        require(count <= limit_ / sizeof(FVM_Value), FVM_OUT_OF_MEMORY);
        reserve(count * sizeof(FVM_Value));
        reserve(sizeof(Trait));
        Trait out;
        out.alias = string();
        out.dynamic = (header & FVM_AMF3_DYNAMIC_TRAIT) != 0;
        out.external = (header & FVM_AMF3_EXTERNALIZABLE) != 0;
        require(!out.external || (!count && !out.dynamic));
        out.names.reserve(count);
        for (size_t i = 0; i < count; ++i)
        {
            const FVM_Value name = string();
            require(fvm_string_size(name) != 0);
            out.names.push_back(name);
        }
        const size_t index = traits_.size();
        traits_.push_back(out);
        return index;
    }


    /* [GC:] EN: Read nested objects with the same cursor and reference tables.
     * RU: Читать вложенные объекты с тем же курсором и таблицами ссылок. */
    static FVM_Result external_read(AmfStream &stream, const FVM_Value *, FVM_Value &out)
    {
        Reader &reader = *static_cast<Reader *>(stream.codec);
        reader.at_ = stream.bytes.position;
        try
        {
            require(reader.nested_status_ == FVM_OK, reader.nested_status_);
            out = reader.value(stream.depth + 1);
            stream.bytes.position = reader.at_;
        }
        catch (const fvm_sol::Failure &failure)
        {
            reader.nested_status_ = failure.result;
        }
        return reader.nested_status_;
    }

    /* [GC:] EN: Copy the source before invoking constructors or deserializers that may modify it.
     * RU: Скопировать источник до вызова конструктора или десериализатора, способного его изменить. */
    FVM_Value external(const FVM_Value &alias, unsigned int depth)
    {
        require(script_ != 0, FVM_UNSUPPORTED);
        if (snapshot_.data.empty())
        {
            reserve(size_);
            const FVM_Result resized = resize_amf_bytes(work_, snapshot_.data, size_, byte_array_limit(*script_));
            require(resized == FVM_OK, resized);
            std::memcpy(snapshot_.data.begin(), data_, size_);
            data_ = snapshot_.data.begin();
        }
        FVM_Value out;
        const FVM_Result created = new_external_value(*script_, alias, limit_, call_depth_ + depth, out);
        require(created == FVM_OK, created);
        objects_.push_back(out);
        snapshot_.position = at_;
        AmfStream stream = {snapshot_, this, depth, external_read};
        const FVM_Result status = call_external_method(*script_, out, stream, true, limit_, call_depth_ + depth);
        require(status == FVM_OK, status);
        require(nested_status_ == FVM_OK, nested_status_);
        at_ = snapshot_.position;
        return out;
    }

    /* [GC:] EN: Materialize anonymous and unknown aliased Objects as owned data.
     * RU: Восстановить анонимные объекты и объекты неизвестных типов как обычные данные. */
    FVM_Value object(unsigned int depth)
    {
        const unsigned long header = u29();
        if (!(header & FVM_AMF3_INLINE))
        {
            return reference(header >> FVM_AMF3_REF_SHIFT, FVM_RESOURCE_OBJECT);
        }
        const size_t index = trait(header);
        reserve(sizeof(FVM_Object) + sizeof(FVM_Value));
        if (traits_[index].external)
        {
            return external(traits_[index].alias, depth);
        }
        FVM_Object *node = 0;
        const FVM_Result status = fvm_object_create(context_, &node);
        require(status == FVM_OK, status);
        node->resource_kind = FVM_RESOURCE_OBJECT;
        node->prototype = context_->object_builtin_prototype;
        const FVM_Value out = fvm_movieclip_storage::object(node);
        objects_.push_back(out);
        const size_t count = traits_[index].names.size();
        for (size_t i = 0; i < count; ++i)
        {
            const FVM_Value name = traits_[index].names[i]; /* A child may append traits. */
            const FVM_Value child = value(depth + 1);
            field(*node, name, child, false);
        }
        if (traits_[index].dynamic)
        {
            named(*node, depth + 1, false);
        }
        return out;
    }


    /* EN: Decode a network-order floating point value.
     * RU: Прочитать число с плавающей точкой в сетевом порядке. */
    double real()
    {
        const uint64_t bits = read_byte_word(take(sizeof(double)), sizeof(double), false);
        double number;
        std::memcpy(&number, &bits, sizeof(number));
        return number;
    }


    /* [GC:] EN: Decode a Date timestamp or a previously decoded Date.
     * RU: Прочитать время Date или ссылку на ранее прочитанный Date. */
    FVM_Value date()
    {
        const unsigned long header = u29();
        if (!(header & FVM_AMF3_INLINE))
        {
            return reference(header >> FVM_AMF3_REF_SHIFT, FVM_RESOURCE_DATE);
        }
        const double time = real();
        reserve(sizeof(FVM_Object) + sizeof(FVM_Value));
        FVM_Value out;
        const FVM_Result status = fvm_date_calendar::timestamp(context_, time, out);
        require(status == FVM_OK, status);
        objects_.push_back(out);
        return out;
    }


    /* [GC:] EN: Decode counted binary storage and register it in the object table.
     * RU: Декодировать двоичный буфер заданной длины и зарегистрировать его в таблице объектов. */
    FVM_Value bytes()
    {
        const unsigned long header = u29();
        const size_t count = header >> FVM_AMF3_REF_SHIFT;
        if (!(header & FVM_AMF3_INLINE))
        {
            return reference(count, FVM_RESOURCE_AVM2_BYTE_ARRAY);
        }
        const unsigned char *input = take(count);
        reserve(sizeof(FVM_Object) + sizeof(ByteArray) + sizeof(FVM_Value));
        reserve(count);
        FVM_Value out;
        const FVM_Result allocated = new_byte_array(context_, encoding_, out);
        require(allocated == FVM_OK, allocated);
        objects_.push_back(out);
        ByteArray &buffer = *byte_array(context_, out);
        const FVM_Result resized = resize_amf_bytes(work_, buffer.data, count,
                                                  script_ ? byte_array_limit(*script_) : size_);
        require(resized == FVM_OK, resized);
        if (count)
        {
            std::memcpy(buffer.data.begin(), input, count);
        }
        return out;
    }

#include "amf3_read_vector.inc"
#include "amf3_read_dictionary.inc"

  public:


    /* [GC:] EN: Borrow input and link reference tables to the owner collector.
     * RU: Заимствовать входные байты и связать таблицы ссылок со сборщиком владельца. */
    Reader(FVM_Context *context, FVM_ExecutionWorkScope &work, Script *script,
           const unsigned char *input, size_t size, unsigned int encoding, size_t limit, unsigned int depth)
        : context_(context), work_(work), script_(script), data_(input), size_(size), at_(0), limit_(limit),
          snapshot_(FVM_AMF_ENCODING_3), call_depth_(depth), nested_status_(FVM_OK), encoding_(encoding),
          object_roots_(script ? context : 0, objects_), string_roots_(script ? context : 0, strings_)
    {
    }


    /* [GC:] EN: Decode one value at a bounded recursion depth.
     * RU: Прочитать одно значение на ограниченной глубине. */
    FVM_Value value(unsigned int depth)
    {
        require(depth <= FVM_AMF3_DEPTH_LIMIT, FVM_UNSUPPORTED);
        const FVM_Result status = work_.step();
        require(status == FVM_OK, status);
        FVM_Value out;
        const unsigned int marker = *take(1);
        switch (marker)
        {
        case AmfUndefined:
            fvm_value_undefined(&out);
            break;
        case AmfNull:
            default_value(ObjectType, out);
            break;
        case AmfFalse:
        case AmfTrue:
            fvm_value_boolean(&out, marker == AmfTrue);
            break;
        case AmfInteger:
        {
            const unsigned long bits = u29();
            fvm_value_number(&out, static_cast<double>(bits) - ((bits & FVM_AMF3_INT_SIGN) ? FVM_AMF3_INT_MODULUS : 0));
            break;
        }
        case AmfDouble:
            fvm_value_number(&out, real());
            break;
        case AmfString:
            return string();
        case AmfDate:
            return date();
        case AmfArray:
            return array(depth);
        case AmfObject:
            return object(depth);
        case FVM_AMF3_DICTIONARY:
            return dictionary(depth);
        case FVM_AMF3_VECTOR_INT:
        case FVM_AMF3_VECTOR_UINT:
        case FVM_AMF3_VECTOR_NUMBER:
        case FVM_AMF3_VECTOR_OBJECT:
            return vector_data(marker, depth);
        case AmfByteArray:
            return bytes();
        default:
            require(false, FVM_UNSUPPORTED);
        }
        return out;
    }


    /* EN: Unspent data budget. RU: Остаток бюджета данных. */
    size_t remaining() const
    {
        return limit_;
    }


    /* EN: Return the bytes consumed so far. / RU: Вернуть длину разобранной записи. */
    size_t consumed() const
    {
        return at_;
    }


    /* [GC:] EN: Decode the SOL fields and require each field's trailing separator.
     * RU: Прочитать поля SOL, проверив завершающий разделитель каждого поля. */
    void record(FVM_Object &owner)
    {
        while (at_ < size_)
        {
            const FVM_Value name = string();
            const FVM_Value child = value(0);
            require(*take(1) == 0);
            field(owner, name, child, false);
        }
    }
};
}


#include "amf3_read_entry.inc"
}
