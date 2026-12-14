/* Copyright (c) 2026 bhgv
 * EN: Encode AVM2 data as AMF3, retaining object identity and String references.
 * RU: Кодировать данные AVM2 в AMF3 с сохранением идентичности объектов и ссылок на строки.
 */
#include "amf_contracts.hpp"
#include "activation.hpp"
#include "amf3.hpp"
#include "loader.hpp"
#include "byte_array_ids.h"
#include "../core/numeric_constants.h"
#include "../core/string_internal.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/date_calendar.hpp"
#include "../standard/shared/sol.hpp"
#include "flashvm/property.h"
#include <cmath>
#include <cstdio>

namespace fvm_avm2
{
namespace
{
using fvm_sol::require; /* Report a checked encoder failure to the call boundary. */
typedef fvm_detail::map<unsigned long, FVM_Value> Slots; /* Numeric own fields. */
typedef fvm_detail::map<fvm_detail::string, FVM_Value> Fields; /* Counted own field names. */


/* EN: Test whether this own property is enumerable for serialization.
 * RU: Проверить перечислимость собственного поля при сериализации. */
bool enumerable(const FVM_Object &object, const fvm_detail::string &key)
{
    const fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags = object.attributes.find(key);
    return flags == object.attributes.end() || !(flags->second & FVM_PROPERTY_DONT_ENUM);
}


/* EN: Convert a numeric property index to a counted AMF3 key.
 * RU: Преобразовать числовой индекс в ключ AMF3 заданной длины. */
fvm_detail::string named_index(unsigned long index)
{
    char name[3 * sizeof(index) + 1U];
    const int size = std::sprintf(name, "%lu", index);
    return fvm_detail::string(name, static_cast<size_t>(size));
}


/* EN: Stage one AMF3 value and its wire reference namespace.
 * RU: Подготовить одно значение AMF3 и его пространство ссылок. */
class Writer
{
    Script &script_;    /* Work budget and owner of the borrowed value graph. */
    size_t limit_;      /* Remaining memory budget for retained reference tables. */
    size_t capacity_;   /* Maximum wire length at the destination cursor. */
    ByteArray output_;  /* Staged wire bytes and cursor shared with externalizable objects. */
    fvm_detail::map<unsigned long, size_t> objects_; /* Object indices keyed by stable owner slot. */
    fvm_detail::map<fvm_detail::string, size_t> strings_; /* String indices by counted bytes. */
    unsigned int call_depth_; /* Depth of the initiating ByteArray operation. */
    FVM_Value writer_;  /* ObjectEncoding writer for this serialization. */
    fvm_detail::vector<FVM_Value> retained_; /* Keep objects alive when a callback mutates the graph. */
    FVM_ValueVectorRootScope roots_; /* Root the writer and wire object references. */
    size_t dynamic_trait_; /* Index of the anonymous trait, or unset. */
    size_t trait_count_; /* Number of traits emitted so far. */
    FVM_Result nested_status_; /* A failed nested write invalidates the staged value. */


    /* EN: Bound memory retained in reference tables before adding data.
     * RU: Ограничить объём таблиц ссылок до сохранения данных. */
    void reserve(size_t bytes)
    {
        require(bytes <= limit_, FVM_OUT_OF_MEMORY);
        limit_ -= bytes;
    }


    /* EN: Open a counted output range under the destination's capacity.
     * RU: Открыть диапазон записи с учётом ёмкости назначения. */
    unsigned char *append(size_t count)
    {
        const size_t start = output_.position;
        require(start <= capacity_ && count <= capacity_ - start, FVM_OUT_OF_MEMORY);
        const FVM_Result status = resize_byte_array(script_, output_.data, start + count);
        require(status == FVM_OK, status);
        output_.position += count;
        return output_.data.begin() + start;
    }


    /* EN: Write one unsigned AMF3 variable-width integer.
     * RU: Записать одно беззнаковое число AMF3 переменной длины. */
    void u29(unsigned long number)
    {
        require(number <= FVM_AMF3_U29_MAX);
        unsigned char bytes[FVM_AMF3_VAR_SHORT_OCTETS + 1];
        size_t used = 0;
        if (number >= FVM_AMF3_LONG_THRESHOLD)
        {
            for (size_t offset = FVM_AMF3_VAR_SHORT_OCTETS; offset > 0; --offset)
            {
                const size_t shift = FVM_AVM2_BYTE_BITS + (offset - 1) * FVM_AMF3_VAR_WIDTH;
                bytes[used++] = static_cast<unsigned char>(((number >> shift) & FVM_AMF3_VAR_PAYLOAD) | FVM_AMF3_VAR_CONTINUES);
            }
            bytes[used++] = static_cast<unsigned char>(number);
        }
        else
        {
            size_t shift = (FVM_AMF3_VAR_SHORT_OCTETS - 1) * FVM_AMF3_VAR_WIDTH;
            while (shift && !(number >> shift))
            {
                shift -= FVM_AMF3_VAR_WIDTH;
            }
            for (; shift; shift -= FVM_AMF3_VAR_WIDTH)
            {
                bytes[used++] = static_cast<unsigned char>(((number >> shift) & FVM_AMF3_VAR_PAYLOAD) | FVM_AMF3_VAR_CONTINUES);
            }
            bytes[used++] = static_cast<unsigned char>(number & FVM_AMF3_VAR_PAYLOAD);
        }
        std::memcpy(append(used), bytes, used);
    }


    /* EN: Write the shared inline bit and a byte length or member count.
     * RU: Записать признак значения и длину в байтах либо число членов. */
    void inline_header(size_t count)
    {
        require(count <= FVM_AMF3_REF_LIMIT, FVM_UNSUPPORTED);
        u29((static_cast<unsigned long>(count) << FVM_AMF3_REF_SHIFT) | FVM_AMF3_INLINE);
    }


    /* EN: Write a counted UTF-8 string or its earlier wire reference.
     * RU: Записать строку UTF-8 с известной длиной или ссылку на неё. */
    void string(const char *text, size_t size)
    {
        if (!size)
        {
            inline_header(0);
            return;
        }
        require(size <= FVM_AMF3_REF_LIMIT && size <= capacity_, FVM_OUT_OF_MEMORY);
        const fvm_detail::string key(text, size);
        const fvm_detail::map<fvm_detail::string, size_t>::const_iterator found = strings_.find(key);
        if (found != strings_.end())
        {
            u29(static_cast<unsigned long>(found->second) << FVM_AMF3_REF_SHIFT);
            return;
        }
        const size_t index = strings_.size();
        require(index <= FVM_AMF3_REF_LIMIT, FVM_UNSUPPORTED);
        reserve(sizeof(fvm_detail::map<fvm_detail::string, size_t>::entry));
        reserve(size);
        strings_[key] = index;
        inline_header(size);
        store_byte_utf8(append(size), text, size);
    }


    /* EN: Write an IEEE double in network order.
     * RU: Записать число IEEE double в сетевом порядке. */
    void real(double n)
    {
        uint64_t bits;
        std::memcpy(&bits, &n, sizeof(bits));
        write_byte_word(append(sizeof(bits)), sizeof(bits), false, bits);
    }


    /* EN: Write a signed U29 when exact, otherwise a network double.
     * RU: Записать знаковое U29 при точном представлении, иначе сетевой double. */
    void number(double n)
    {
        const double bound = static_cast<double>(FVM_AMF3_INT_SIGN);
        if (n >= -bound && n < bound && std::floor(n) == n && (n != 0 || !std::signbit(n)))
        {
            *append(1) = AmfInteger;
            u29(static_cast<unsigned long>(static_cast<long>(n)) & FVM_AMF3_U29_MAX);
            return;
        }
        *append(1) = AmfDouble;
        real(n);
    }


    /* EN: Write one name/value pair with a nonempty, counted key.
     * RU: Записать пару имя/значение с непустым ключом заданной длины. */
    void named(const fvm_detail::string &key, const FVM_Value &child, unsigned int depth)
    {
        require(key.size() != 0, FVM_UNSUPPORTED);
        string(key.data(), key.size());
        value(child, depth);
    }


    /* EN: Emit an object reference or enroll the object before writing its children.
     * RU: Записать ссылку на объект либо зарегистрировать объект до записи его потомков. */
    bool reference(const FVM_Value &value)
    {
        const unsigned long slot = static_cast<unsigned long>(value.object->gc_slot);
        const fvm_detail::map<unsigned long, size_t>::const_iterator found = objects_.find(slot);
        if (found != objects_.end())
        {
            u29(static_cast<unsigned long>(found->second) << FVM_AMF3_REF_SHIFT);
            return true;
        }
        const size_t index = objects_.size();
        require(index <= FVM_AMF3_REF_LIMIT, FVM_UNSUPPORTED);
        reserve(sizeof(fvm_detail::map<unsigned long, size_t>::entry));
        reserve(sizeof(FVM_Value));
        objects_[slot] = index;
        retained_.push_back(value);
        return false;
    }


    /* EN: Gather named properties before nested guest callbacks may modify the source.
     * RU: Скопировать именованные свойства до изменения источника вложенными вызовами. */
    void collect_fields(const FVM_Object &object, size_t dense, bool array,
                        fvm_detail::vector<fvm_detail::string> &keys, fvm_detail::vector<FVM_Value> &values)
    {
        for (Slots::const_iterator i = object.indexed.begin(); i != object.indexed.end(); ++i)
        {
            if (i->first >= dense)
            {
                const fvm_detail::string key = named_index(i->first);
                if (enumerable(object, key))
                {
                    save_field(key, i->second, keys, values);
                }
            }
        }
        for (Fields::const_iterator i = object.properties.begin(); i != object.properties.end(); ++i)
        {
            if ((!array || i->first != "length") && enumerable(object, i->first))
            {
                save_field(i->first, i->second, keys, values);
            }
        }
    }

    /* EN: Retain a counted name and its value in the serialization snapshot.
     * RU: Сохранить имя с известной длиной и его значение для сериализации. */
    void save_field(const fvm_detail::string &key, const FVM_Value &value,
                    fvm_detail::vector<fvm_detail::string> &keys, fvm_detail::vector<FVM_Value> &values)
    {
        reserve(sizeof(fvm_detail::string) + sizeof(FVM_Value));
        reserve(key.size());
        const FVM_Result status = script_.work.step();
        require(status == FVM_OK, status);
        keys.push_back(key);
        values.push_back(value);
    }

    /* EN: Emit collected keys and their rooted values at the current object depth.
     * RU: Записать собранные ключи и удерживаемые значения на текущей глубине объекта. */
    void emit_fields(const fvm_detail::vector<fvm_detail::string> &keys,
                     const fvm_detail::vector<FVM_Value> &values, unsigned int depth)
    {
        for (size_t i = 0; i < keys.size(); ++i)
        {
            named(keys[i], values[i], depth);
        }
    }


    /* EN: Encode a dense prefix followed by explicit sparse and named data.
     * RU: Закодировать плотный префикс, разреженные индексы и именованные данные. */
    void array(const FVM_Object &object, unsigned int depth)
    {
        const double size = object.resource_result.number;
        require(object.resource_result_valid && object.resource_result.type == FVM_VALUE_NUMBER &&
            size >= 0 && size <= FVM_UINT32_MAX_NUMBER && size == std::floor(size));
        const size_t length = static_cast<size_t>(size);
        size_t dense = 0;
        while (dense < length && object.indexed.find(static_cast<unsigned long>(dense)) != object.indexed.end() &&
               enumerable(object, named_index(static_cast<unsigned long>(dense))))
        {
            const FVM_Result status = script_.work.step();
            require(status == FVM_OK, status);
            ++dense;
        }
        inline_header(dense);
        fvm_detail::vector<fvm_detail::string> keys;
        fvm_detail::vector<FVM_Value> fields, items;
        FVM_ValueVectorRootScope field_roots(script_.context, fields);
        FVM_ValueVectorRootScope item_roots(script_.context, items);
        collect_fields(object, dense, true, keys, fields);
        require(dense <= limit_ / sizeof(FVM_Value), FVM_OUT_OF_MEMORY);
        reserve(dense * sizeof(FVM_Value));
        items.reserve(dense);
        for (size_t i = 0; i < dense; ++i)
        {
            items.push_back(object.indexed.find(static_cast<unsigned long>(i))->second);
        }
        if (length > dense)
        {
            const unsigned long last = static_cast<unsigned long>(length - 1);
            const fvm_detail::string key = named_index(last);
            if (object.indexed.find(last) == object.indexed.end() || !enumerable(object, key))
            {
                FVM_Value missing;
                fvm_value_undefined(&missing);
                save_field(key, missing, keys, fields); /* Carry the length across trailing holes. */
            }
        }
        emit_fields(keys, fields, depth + 1);
        inline_header(0);
        for (size_t i = 0; i < items.size(); ++i)
        {
            value(items[i], depth + 1);
        }
    }


    /* EN: Keep nested external writes in the same AMF3 reference namespace.
     * RU: Сохранять вложенные записи в том же пространстве ссылок AMF3. */
    static FVM_Result external_write(AmfStream &stream, const FVM_Value *item, FVM_Value &)
    {
        Writer &writer = *static_cast<Writer *>(stream.codec);
        try
        {
            require(writer.nested_status_ == FVM_OK, writer.nested_status_);
            writer.value(*item, stream.depth + 1);
        }
        catch (const fvm_sol::Failure &failure)
        {
            writer.nested_status_ = failure.result;
        }
        return writer.nested_status_;
    }

    /* EN: Serialize a supported managed buffer or data object without executing accessors.
     * RU: Сериализовать поддерживаемый буфер или объект данных без вызова аксессоров. */
    void object(const FVM_Value &item, unsigned int depth)
    {
        FVM_Object *object = item.object;
        require(object && object->owner == script_.context);
        const ByteArray *bytes = byte_array(script_.context, item);
        const bool indexed = object->resource_kind == FVM_RESOURCE_ARRAY;
        const bool date = fvm_date_calendar::native(script_.context, item) != 0;
        const bool external = object->resource_kind == FVM_RESOURCE_AVM2_INSTANCE &&
            amf_implements(script_.context, item, IExternalizableType);
        require(bytes || indexed || date || external || ((object->resource_kind == FVM_RESOURCE_OBJECT ||
            object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT) &&
            !object->constructable.callback && !object->invocable.callback), FVM_UNSUPPORTED);
        *append(1) = bytes ? AmfByteArray : indexed ? AmfArray : date ? AmfDate : AmfObject;
        if (reference(item))
        {
            return;
        }
        if (bytes)
        {
            const size_t size = bytes->data.size();
            inline_header(size);
            if (size)
            {
                std::memcpy(append(size), bytes->data.begin(), size);
            }
        }
        else if (indexed)
        {
            array(*object, depth);
        }
        else if (date)
        {
            inline_header(0);
            real(object->resource_result.number);
        }
        else if (external)
        {
            FVM_Value alias;
            const FVM_Result registered = external_alias(script_, item, alias);
            require(registered == FVM_OK, registered);
            u29(FVM_AMF3_INLINE | FVM_AMF3_INLINE_TRAITS | FVM_AMF3_EXTERNALIZABLE);
            string(alias.string, fvm_string_size(alias));
            ++trait_count_;
            AmfStream stream = {output_, this, depth, external_write};
            const FVM_Result status = call_external_method(script_, item, stream, false, limit_, call_depth_ + depth);
            require(status == FVM_OK, status);
            require(nested_status_ == FVM_OK, nested_status_);
            require(output_.position <= capacity_, FVM_OUT_OF_MEMORY);
        }
        else
        {
            if (dynamic_trait_ != static_cast<size_t>(-1))
            {
                u29((static_cast<unsigned long>(dynamic_trait_) << FVM_AMF3_TRAIT_INDEX_SHIFT) | FVM_AMF3_INLINE);
            }
            else
            {
                require(trait_count_ <= (FVM_AMF3_U29_MAX >> FVM_AMF3_TRAIT_INDEX_SHIFT), FVM_UNSUPPORTED);
                u29(FVM_AMF3_INLINE | FVM_AMF3_INLINE_TRAITS | FVM_AMF3_DYNAMIC_TRAIT);
                inline_header(0); /* Empty alias. */
                dynamic_trait_ = trait_count_++;
            }
            FVM_Value custom;
            if (writer_.type == FVM_VALUE_OBJECT)
            {
                size_t used = 0;
                const FVM_Result status = collect_amf_properties(script_, writer_, item, limit_, call_depth_, custom, used);
                require(status == FVM_OK, status);
                reserve(used);
                object = custom.object;
            }
            FVM_ObjectRootScope root(script_.context, object);
            fvm_detail::vector<fvm_detail::string> keys;
            fvm_detail::vector<FVM_Value> fields;
            FVM_ValueVectorRootScope field_roots(script_.context, fields);
            collect_fields(*object, 0, false, keys, fields);
            emit_fields(keys, fields, depth + 1);
            inline_header(0);
        }
    }

  public:


    /* EN: Borrow the script and configure metadata and output limits for one value.
     * RU: Заимствовать скрипт и задать пределы метаданных и записи одного значения. */
    Writer(Script &script, size_t limit, size_t capacity, unsigned int depth)
        : script_(script), limit_(limit), capacity_(capacity), output_(FVM_AMF_ENCODING_3), call_depth_(depth),
          roots_(script.context, retained_), dynamic_trait_(static_cast<size_t>(-1)), trait_count_(0), nested_status_(FVM_OK)
    {
        FVM_Value encoding;
        const FVM_Result status = builtin_class(script.movie, NativeObjectEncoding, encoding);
        require(status == FVM_OK, status);
        writer_ = dynamic_property_writer(*encoding.object);
        retained_.push_back(writer_);
    }


    /* EN: Write one primitive or compound value within depth and execution budgets.
     * RU: Записать одно простое или составное значение в пределах глубины и бюджета. */
    void value(const FVM_Value &item, unsigned int depth)
    {
        require(depth <= FVM_AMF3_DEPTH_LIMIT, FVM_UNSUPPORTED);
        const FVM_Result status = script_.work.step();
        require(status == FVM_OK, status);
        switch (item.type)
        {
        case FVM_VALUE_NUMBER:
            number(item.number);
            break;
        case FVM_VALUE_STRING:
            *append(1) = AmfString;
            string(item.string, fvm_string_size(item));
            break;
        case FVM_VALUE_OBJECT:
            object(item, depth);
            break;
        case FVM_VALUE_BOOLEAN:
            *append(1) = item.boolean ? AmfTrue : AmfFalse;
            break;
        case FVM_VALUE_NULL:
            *append(1) = AmfNull;
            break;
        default:
            *append(1) = AmfUndefined;
        }
    }


    /* EN: Transfer the completed buffer to its caller. / RU: Передать готовый буфер вызывающей стороне. */
    void publish(Bytes &out)
    {
        out.swap(output_.data);
    }
};
}


/* EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result write_amf3(Script &script, const FVM_Value &value, size_t limit, size_t capacity, unsigned int depth, Bytes &out)
{
    try
    {
        Writer writer(script, limit, capacity, depth);
        writer.value(value, 0);
        writer.publish(out);
        return FVM_OK;
    }
    catch (const fvm_sol::Failure &failure)
    {
        return failure.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
}
