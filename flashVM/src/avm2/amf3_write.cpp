/* Copyright (c) 2026 bhgv
 * EN: Encode AVM2 data as AMF3, retaining object identity and String references.
 * RU: Кодировать данные AVM2 в AMF3 с сохранением идентичности объектов и ссылок на строки.
 */
#include "activation.hpp"
#include "amf3.hpp"
#include "byte_array_ids.h"
#include "../core/numeric_constants.h"
#include "../core/string_internal.hpp"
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
    Bytes output_;      /* Complete wire bytes are published only on success. */
    fvm_detail::map<unsigned long, size_t> objects_; /* Object indices keyed by stable owner slot. */
    fvm_detail::map<fvm_detail::string, size_t> strings_; /* String indices by counted bytes. */
    bool dynamic_trait_; /* Whether the anonymous dynamic trait already occupies slot zero. */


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
        const size_t start = output_.size();
        require(count <= capacity_ - start, FVM_OUT_OF_MEMORY);
        const FVM_Result status = resize_byte_array(script_, output_, start + count);
        require(status == FVM_OK, status);
        return output_.begin() + start;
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
    bool reference(const FVM_Object &object)
    {
        const unsigned long slot = static_cast<unsigned long>(object.gc_slot);
        const fvm_detail::map<unsigned long, size_t>::const_iterator found = objects_.find(slot);
        if (found != objects_.end())
        {
            u29(static_cast<unsigned long>(found->second) << FVM_AMF3_REF_SHIFT);
            return true;
        }
        const size_t index = objects_.size();
        require(index <= FVM_AMF3_REF_LIMIT, FVM_UNSUPPORTED);
        reserve(sizeof(fvm_detail::map<unsigned long, size_t>::entry));
        objects_[slot] = index;
        return false;
    }


    /* EN: Emit own named data fields, folding Array indices into its associative portion.
     * RU: Записать собственные именованные поля, включая ассоциативные индексы Array. */
    void fields(const FVM_Object &object, size_t dense, bool array, unsigned int depth)
    {
        for (Slots::const_iterator i = object.indexed.begin(); i != object.indexed.end(); ++i)
        {
            if (i->first >= dense)
            {
                const fvm_detail::string key = named_index(i->first);
                if (enumerable(object, key))
                {
                    named(key, i->second, depth);
                }
            }
        }
        for (Fields::const_iterator i = object.properties.begin(); i != object.properties.end(); ++i)
        {
            if ((!array || i->first != "length") && enumerable(object, i->first))
            {
                named(i->first, i->second, depth);
            }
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
        fields(object, dense, true, depth + 1);
        if (length > dense)
        {
            const unsigned long last = static_cast<unsigned long>(length - 1);
            const fvm_detail::string key = named_index(last);
            if (object.indexed.find(last) == object.indexed.end() || !enumerable(object, key))
            {
                FVM_Value missing;
                fvm_value_undefined(&missing);
                named(key, missing, depth + 1); /* Carry the length across trailing holes. */
            }
        }
        inline_header(0);
        for (size_t i = 0; i < dense; ++i)
        {
            value(object.indexed.find(static_cast<unsigned long>(i))->second, depth + 1);
        }
    }


    /* EN: Serialize a supported managed buffer or data object without executing accessors.
     * RU: Сериализовать поддерживаемый буфер или объект данных без вызова аксессоров. */
    void object(const FVM_Value &item, unsigned int depth)
    {
        const FVM_Object *object = item.object;
        require(object && object->owner == script_.context);
        const ByteArray *bytes = byte_array(script_.context, item);
        const bool indexed = object->resource_kind == FVM_RESOURCE_ARRAY;
        const bool date = fvm_date_calendar::native(script_.context, item) != 0;
        require(bytes || indexed || date || ((object->resource_kind == FVM_RESOURCE_OBJECT ||
            object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT) &&
            !object->constructable.callback && !object->invocable.callback), FVM_UNSUPPORTED);
        *append(1) = bytes ? AmfByteArray : indexed ? AmfArray : date ? AmfDate : AmfObject;
        if (reference(*object))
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
        else
        {
            if (dynamic_trait_)
            {
                u29(FVM_AMF3_INLINE); /* Object is inline with a reference to trait zero. */
            }
            else
            {
                u29(FVM_AMF3_INLINE | FVM_AMF3_INLINE_TRAITS | FVM_AMF3_DYNAMIC_TRAIT);
                inline_header(0); /* Empty alias. */
                dynamic_trait_ = true;
            }
            fields(*object, 0, false, depth + 1);
            inline_header(0);
        }
    }

  public:


    /* EN: Borrow the script and configure metadata and output limits for one value.
     * RU: Заимствовать скрипт и задать пределы метаданных и записи одного значения. */
    Writer(Script &script, size_t limit, size_t capacity)
        : script_(script), limit_(limit), capacity_(capacity), dynamic_trait_(false)
    {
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
        out.swap(output_);
    }
};
}


/* EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result write_amf3(Script &script, const FVM_Value &value, size_t limit, size_t capacity, Bytes &out)
{
    try
    {
        Writer writer(script, limit, capacity);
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
