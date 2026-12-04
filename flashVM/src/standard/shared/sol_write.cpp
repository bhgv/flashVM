/* Copyright (c) 2026 bhgv
 * EN: Encode Flash local-object data as an AMF0 SOL snapshot.
 * RU: Кодирование данных локального объекта Flash как снимка SOL с AMF0.
 */
#include "sol.hpp"
#include "../xml/xml_internal.hpp"
#include "../../core/native_call_guard.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/property.h"
#include <cstdio>
#include <cstring>
#include <new>

namespace fvm_sol
{
namespace
{


/* EN: Classify a supported native data object without resolving getters or functions.
 * RU: Определить тип нативного объекта данных без обращения к свойствам или функциям. */
Marker object_marker(FVM_Context *context, FVM_Object *object)
{
    if (!object || object->owner != context || object->constructable.callback || object->invocable.callback)
    {
        return UNSUPPORTED;
    }
    if (object->resource_kind == FVM_RESOURCE_ARRAY)
    {
        return ARRAY;
    }
    if (object->resource_kind == FVM_RESOURCE_DATE && object->resource_result_valid &&
        object->resource_result.type == FVM_VALUE_NUMBER)
    {
        return DATE;
    }
    if (object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT || object->resource_kind == FVM_RESOURCE_OBJECT)
    {
        FVM_Object *xml = fvm_xml::state(context, object);
        return xml && fvm_xml::kind(xml) == FVM_XML_DOCUMENT ? XML : OBJECT;
    }
    return UNSUPPORTED;
}


/* EN: Keep only enumerable data owned by the encoded object.
 * RU: Оставить только перечислимые собственные данные кодируемого объекта. */
bool enumerable(FVM_Object *object, const fvm_detail::string &key)
{
    const fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags = object->attributes.find(key);
    return flags == object->attributes.end() || !(flags->second & FVM_PROPERTY_DONT_ENUM);
}


/* EN: Own the output and reference numbering during one encoding.
 * RU: Владеть выходным буфером и нумерацией ссылок одного кодирования. */
class Writer
{
    FVM_Context *context_;                     /* Borrowed owner of fields and strings. */
    Bytes bytes_;                              /* Staged output that is published on success. */
    bool little_;                              /* Native IEEE byte order. */
    fvm_detail::map<unsigned long, unsigned long> refs_; /* Complex-object indices keyed by stable heap slot. */


    /* EN: Append a bounded byte range. / RU: Добавить байты в пределах ограничения записи. */
    void append(const void *data, size_t count)
    {
        require(count <= FVM_SOL_MAX_BYTES - bytes_.size(), FVM_UNSUPPORTED);
        if (count)
        {
            const size_t offset = bytes_.size();
            bytes_.resize(offset + count);
            std::memcpy(bytes_.begin() + offset, data, count);
        }
    }


    /* EN: Write a network-order integer of up to four bytes.
     * RU: Записать целое до четырёх байтов в сетевом порядке. */
    void integer(unsigned long value, unsigned int width)
    {
        unsigned char bytes[4];
        for (unsigned int i = 0; i < width; ++i)
        {
            bytes[width - 1 - i] = (unsigned char)(value >> (i * 8));
        }
        append(bytes, width);
    }


    /* EN: Prefix UTF-8 bytes with their exact short or long length.
     * RU: Записать точную короткую или длинную длину и байты UTF-8. */
    void text(const char *data, size_t size, unsigned int width)
    {
        require(width == 4 || size <= FVM_SOL_MAX_SHORT_STRING, FVM_UNSUPPORTED);
        require(size <= FVM_SOL_MAX_BYTES, FVM_UNSUPPORTED);
        integer((unsigned long)size, width);
        append(data, size);
    }


    /* EN: Encode IEEE bytes in the required network order.
     * RU: Записать байты IEEE в сетевом порядке. */
    void real(double value)
    {
        unsigned char bytes[8], data[8];
        std::memcpy(bytes, &value, sizeof(bytes));
        for (size_t i = 0; i < sizeof(bytes); ++i)
        {
            data[i] = bytes[little_ ? sizeof(bytes) - 1 - i : i];
        }
        append(data, sizeof(data));
    }


    /* [GC:] EN: Write one named property, skipping functions, native handles and non-enumerable entries.
     * RU: Записать свойство, пропуская функции, нативные ресурсы и неперечислимые записи. */
    void property(FVM_Object *object, const fvm_detail::string &key, const FVM_Value &value, unsigned int depth,
        bool root)
    {
        if (!enumerable(object, key) ||
            (value.type == FVM_VALUE_OBJECT && object_marker(context_, value.object) == UNSUPPORTED))
        {
            return;
        }
        text(key.data(), key.size(), 2);
        encode(value, depth);
        if (root)
        {
            integer(0, 1); /* Top-level SOL properties have individual separators. */
        }
    }


    /* [GC:] EN: Emit indexed and named fields using their current own values.
     * RU: Записать текущие собственные индексные и именованные поля. */
    void properties(FVM_Object *object, unsigned int depth, bool root)
    {
        for (fvm_xml::Slots::const_iterator i = object->indexed.begin(); i != object->indexed.end(); ++i)
        {
            char index[3 * sizeof(unsigned long) + 1U];
            std::sprintf(index, "%lu", i->first);
            property(object, fvm_detail::string(index), i->second, depth, root);
        }
        for (fvm_xml::Properties::const_iterator i = object->properties.begin(); i != object->properties.end(); ++i)
        {
            if (object->resource_kind != FVM_RESOURCE_ARRAY || !(i->first == "length"))
            {
                property(object, i->first, i->second, depth, root);
            }
        }
    }


    /* [GC:] EN: Emit one complex value or its already assigned AMF0 reference.
     * RU: Записать сложное значение или присвоенную ему ссылку AMF0. */
    void complex(FVM_Object *object, Marker marker, unsigned int depth)
    {
        const unsigned long slot = (unsigned long)object->gc_slot;
        const fvm_detail::map<unsigned long, unsigned long>::const_iterator prior = refs_.find(slot);
        if (prior != refs_.end())
        {
            integer(REFERENCE, 1);
            integer(prior->second, 2);
            return;
        }
        const size_t index = refs_.size();
        require(index < FVM_SOL_MAX_REFERENCES, FVM_UNSUPPORTED);
        refs_[slot] = (unsigned long)index;
        integer(marker, 1);
        if (marker == ARRAY)
        {
            require(object->resource_result_valid && object->resource_result.type == FVM_VALUE_NUMBER &&
                object->resource_result.number >= 0 && object->resource_result.number <= FVM_SOL_ARRAY_MAX);
            integer((unsigned long)object->resource_result.number, 4);
        }
        properties(object, depth + 1, false);
        integer(0, 2);
        integer(OBJECT_END, 1);
    }


    /* [GC:] EN: Dispatch native data object serialization by its supported AMF0 marker.
     * RU: Выбрать сериализацию нативного объекта по поддерживаемому маркеру AMF0. */
    void data_object(FVM_Object *object, unsigned int depth)
    {
        const Marker marker = object_marker(context_, object);
        if (marker == OBJECT || marker == ARRAY)
        {
            complex(object, marker, depth);
        }
        else if (marker == DATE)
        {
            integer(marker, 1);
            real(object->resource_result.number);
            integer(0, 2); /* UTC Date has no stored timezone in FlashVM. */
        }
        else if (marker == XML)
        {
            FVM_Value contents;
            const FVM_Result result = fvm_xml::stringify(context_, object, &contents);
            require(result == FVM_OK, result);
            integer(marker, 1);
            text(contents.string, fvm_string_size(contents), 4);
        }
        else
        {
            integer(UNDEFINED, 1);
        }
    }


    /* [GC:] EN: Encode one public value under the depth and size bounds.
     * RU: Записать одно открытое значение в пределах глубины и размера. */
    void encode(const FVM_Value &value, unsigned int depth)
    {
        require(depth <= FVM_SOL_MAX_DEPTH, FVM_UNSUPPORTED);
        switch (value.type)
        {
        case FVM_VALUE_NUMBER:
            integer(NUMBER, 1);
            real(value.number);
            break;
        case FVM_VALUE_BOOLEAN:
            integer(BOOLEAN, 1);
            integer(value.boolean != 0, 1);
            break;
        case FVM_VALUE_STRING:
        {
            const size_t length = fvm_string_size(value);
            const bool long_string = length > FVM_SOL_MAX_SHORT_STRING;
            integer(long_string ? LONG_STRING : STRING, 1);
            text(value.string, length, long_string ? 4 : 2);
            break;
        }
        case FVM_VALUE_OBJECT:
            data_object(value.object, depth);
            break;
        case FVM_VALUE_NULL:
            integer(NIL, 1);
            break;
        default:
            integer(UNDEFINED, 1);
            break;
        }
    }

  public:


    /* EN: Prepare an empty encoding with the current host's IEEE representation.
     * RU: Подготовить пустую запись с текущим порядком байтов IEEE. */
    explicit Writer(FVM_Context *context) : context_(context), little_(little_double())
    {
    }


    /* [GC:] EN: Build the header and record. Publish only the complete snapshot or an empty result.
     * RU: Собрать заголовок и данные. Вернуть только полный снимок или пустой результат. */
    void record(FVM_Object *object, const fvm_detail::string &name, Bytes &out)
    {
        integer(signature, 2);
        integer(0, 4);
        append(magic, sizeof(magic));
        text(name.data(), name.size(), 2);
        integer(encoding, 4);
        const size_t header_size = bytes_.size();
        properties(object, 0, true);
        if (bytes_.size() == header_size)
        {
            bytes_.clear();
        }
        else
        {
            const size_t payload_size = bytes_.size() - envelope_size;
            for (unsigned int i = 0; i < 4; ++i)
            {
                bytes_[length_offset + i] = (unsigned char)(payload_size >> ((3 - i) * 8));
            }
        }
        out.swap(bytes_);
    }
};
}


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result write(FVM_Context *context, FVM_Object *data, const fvm_detail::string &name, Bytes &output)
{
    if (!context || !data || data->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        Writer writer(context);
        writer.record(data, name, output);
        return FVM_OK;
    }
    catch (const Failure &error)
    {
        return error.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
}
