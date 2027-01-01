/* Copyright (c) 2026 bhgv
 * EN: Encode Flash local-object data as an AMF0 SOL snapshot.
 * RU: Кодирование данных локального объекта Flash как снимка SOL с AMF0.
 */
#include "sol.hpp"
#include "../../avm2/amf3.hpp"
#include "../base_state.hpp"
#include "../xml/xml_internal.hpp"
#include "../../core/execution_work_scope.hpp"
#include "../../core/native_call_guard.hpp"
#include "flashvm/utf8.h"
#include "../../core/property_lookup.hpp"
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


/* [GC:] EN: Snapshot one enumerable data field before encoding nested XML.
 * RU: Скопировать перечислимое поле до кодирования вложенного XML. */
struct Field
{
    fvm_detail::string name; /* Copied key in wire order. */
    FVM_Value value;         /* Saved scalar or object under the native GC barrier. */
};


/* EN: Own the output and reference numbering during one encoding.
 * RU: Владеть выходным буфером и нумерацией ссылок одного кодирования. */
class Writer
{
    FVM_Context *context_;                     /* Borrowed owner of fields and strings. */
    Bytes bytes_;                              /* Staged output that is published on success. */
    bool little_;                              /* Native IEEE byte order. */
    size_t limit_;                             /* Byte limit for this AMF0 container. */
    FVM_Result space_error_;                  /* EN/RU: Bounded output overflow / переполнение буфера. */
    size_t reserved_;                          /* Geometrically grown backing capacity. */
    bool message_;                             /* Apply LocalConnection array snapshot rules. */
    FVM_ExecutionWorkScope *work_;              /* Borrowed AVM2 budget and strict data mode. */
    bool remoting_;                            /* Apply HTTP remoting array snapshot rules. */
    bool adobe_;                               /* Reserve SOL slot zero and track XML object references. */
    unsigned int reserved_refs_;              /* Reference slots for implicit packet containers. */
    FVM_Object *record_root_;                  /* [GC:] Borrowed Adobe data container under the native barrier. */
    unsigned int version_;                    /* Version of the local source movie. */
    Aliases aliases_;                         /* Owned alias snapshot even if XML coercion runs script. */
    fvm_detail::map<unsigned long, unsigned long> refs_; /* Complex-object indices keyed by stable heap slot. */


    /* EN: Append a bounded byte range. / RU: Добавить байты в пределах ограничения записи. */
    void append(const void *data, size_t count)
    {
        require(count <= limit_ - bytes_.size(), space_error_);
        if (count)
        {
            const size_t offset = bytes_.size();
            const size_t size = offset + count;
            if (size > reserved_)
            {
                const size_t doubled = reserved_ ? 2 * reserved_ : 256;
                const size_t grown = doubled > limit_ ? limit_ : doubled;
                reserved_ = size > grown ? size : grown;
                bytes_.reserve(reserved_);
            }
            bytes_.resize(size);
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
        require(!work_ || fvm_utf8_validate(data, size, 0) == FVM_UTF8_OK, FVM_UNSUPPORTED);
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


    /* EN: Check whether this data value can appear in the AMF0 output.
     * RU: Проверить возможность записи значения в AMF0. */
    bool eligible(FVM_Object *object, const fvm_detail::string &key, const FVM_Value &value)
    {
        if (!enumerable(object, key))
        {
            return false;
        }
        const bool valid = value.type != FVM_VALUE_OBJECT || object_marker(context_, value.object) != UNSUPPORTED;
        require(!work_ || valid, FVM_UNSUPPORTED);
        return valid;
    }


    /* [GC:] EN: Write one selected property. / RU: Записать выбранное свойство. */
    void named(const fvm_detail::string &key, const FVM_Value &value, unsigned int depth, bool root)
    {
        text(key.data(), key.size(), 2);
        encode(value, depth);
        if (root)
        {
            integer(0, 1); /* Top-level SOL properties have individual separators. */
        }
    }


    /* [GC:] EN: Capture one eligible field under the maximum possible output count.
     * RU: Сохранить одно допустимое поле с учётом максимума выходной записи. */
    void capture(fvm_detail::vector<Field> &fields, FVM_Object *object, const fvm_detail::string &key,
                 const FVM_Value &value)
    {
        if (eligible(object, key, value))
        {
            const size_t min_field_bytes = 3; /* Two key-length bytes and one AMF marker. */
            require(fields.size() < (limit_ - bytes_.size()) / min_field_bytes, space_error_);
            const Field field = {key, value};
            fields.push_back(field);
        }
    }


    /* [GC:] EN: Copy own fields before a descendant can invoke XML coercion.
     * RU: Скопировать собственные поля до возможного преобразования вложенного XML. */
    void properties(FVM_Object *object, unsigned int depth, bool root)
    {
        fvm_detail::vector<Field> fields;
        for (fvm_xml::Slots::const_iterator i = object->indexed.begin(); i != object->indexed.end(); ++i)
        {
            char index[3 * sizeof(unsigned long) + 1U];
            std::sprintf(index, "%lu", i->first);
            capture(fields, object, fvm_detail::string(index), i->second);
        }
        for (fvm_xml::Properties::const_iterator i = object->properties.begin(); i != object->properties.end(); ++i)
        {
            if (object->resource_kind != FVM_RESOURCE_ARRAY || !(i->first == "length"))
            {
                capture(fields, object, i->first, i->second);
            }
        }
        for (size_t i = 0; i < fields.size(); ++i)
        {
            named(fields[i].name, fields[i].value, depth, root);
        }
    }


    /* [GC:] EN: Snapshot an enumerable array index without executing getters or prototype methods.
     * RU: Скопировать перечислимый индекс массива без вызова геттеров и методов прототипа. */
    bool array_value(FVM_Object *object, const fvm_detail::string &key, FVM_Value &out)
    {
        unsigned long index = 0;
        const bool indexed = !std::memchr(key.data(), 0, key.size()) && fvm_as_index(key.c_str(), &index);
        for (FVM_Object *cursor = object; cursor; cursor = indexed ? cursor->prototype : 0)
        {
            if (!fvm_property_available(context_, cursor, key))
            {
                continue;
            }
            const fvm_xml::Slots::const_iterator slot = cursor->indexed.find(index);
            if (indexed && slot != cursor->indexed.end())
            {
                out = slot->second;
                return eligible(cursor, key, out);
            }
            const fvm_xml::Properties::const_iterator named = fvm_property_find(context_, cursor->properties, key);
            if (named != cursor->properties.end())
            {
                out = named->second;
                return eligible(cursor, key, out);
            }
            if (fvm_property_find(context_, cursor->accessors, key) != cursor->accessors.end())
            {
                fvm_value_undefined(&out);
                return eligible(cursor, key, out);
            }
            if (fvm_property_find(context_, cursor->methods, key) != cursor->methods.end())
            {
                return false;
            }
        }
        return false;
    }


    /* [GC:] EN: Copy enumerable array fields including inherited indices and sparse accessor placeholders.
     * RU: Скопировать перечислимые поля массива, включая унаследованные индексы и места геттеров. */
    void array_fields(FVM_Object *object, unsigned int depth)
    {
        FVM_Object *keys = 0;
        const FVM_Result result = fvm_object_enumerate(context_, object, 1, &keys);
        require(result == FVM_OK, result);
        for (fvm_xml::Slots::const_iterator i = keys->indexed.begin(); i != keys->indexed.end(); ++i)
        {
            const FVM_Value &name = i->second;
            const fvm_detail::string key(name.string, fvm_string_size(name));
            if (!(key == "length"))
            {
                FVM_Value value;
                if (array_value(object, key, value))
                {
                    named(key, value, depth, false);
                }
            }
        }
    }


#include "sol_remoting_array.inc"


#include "sol_write_reference.inc"


    /* [GC:] EN: Dispatch native data object serialization by its supported AMF0 marker.
     * RU: Выбрать сериализацию нативного объекта по поддерживаемому маркеру AMF0. */
    void data_object(FVM_Object *object, unsigned int depth)
    {
        if (record_root_ && object == record_root_)
        {
            integer(UNSUPPORTED, 1);
            return;
        }
        const Marker marker = object_marker(context_, object);
        require(!work_ || marker == OBJECT || marker == ARRAY || marker == DATE, FVM_UNSUPPORTED);
        if (marker == OBJECT || marker == ARRAY)
        {
            const fvm_detail::string *alias = marker == OBJECT ? class_alias(object, aliases_, version_) : 0;
            complex(object, alias ? TYPED_OBJECT : marker, depth, alias);
        }
        else if (marker == DATE)
        {
            integer(marker, 1);
            real(object->resource_result.number);
            integer(0, 2); /* UTC Date has no stored timezone in FlashVM. */
        }
        else if (marker == XML)
        {
            if (adobe_ && reference(object))
            {
                return;
            }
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
        if (work_)
        {
            const FVM_Result status = work_->step();
            require(status == FVM_OK, status);
        }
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
    explicit Writer(FVM_Context *context, size_t limit = FVM_SOL_MAX_BYTES, bool message = false,
                    unsigned int version = 0, FVM_Object *registry = 0, bool remoting = false,
                    FVM_ExecutionWorkScope *work = 0, FVM_Result space_error = FVM_UNSUPPORTED)
        : context_(context), little_(little_double()), limit_(limit), space_error_(space_error), reserved_(0), message_(message),
          work_(work), remoting_(remoting), adobe_(!message && !remoting &&
              context->avm1_shared.sol_format == FVM_AVM1_SHARED_SOL_ADOBE), reserved_refs_(0), record_root_(0),
          version_(version)
    {
        if (!message && !remoting)
        {
            index_classes(context, registry, version, aliases_);
        }
    }


    /* [GC:] EN: Build the header and record. Publish only the complete snapshot or an empty result.
     * RU: Собрать заголовок и данные. Вернуть только полный снимок или пустой результат. */
    void record(FVM_Object *object, const fvm_detail::string &name, unsigned int mode, Bytes &out)
    {
        integer(signature, 2);
        integer(0, 4);
        append(magic, sizeof(magic));
        text(name.data(), name.size(), 2);
        integer(mode, 4);
        const size_t header_size = bytes_.size();
        if (mode == encoding_amf3)
        {
            const FVM_Result result = fvm_avm2::write_amf3_sol_fields(context_, *object, bytes_);
            require(result == FVM_OK, result);
        }
        else
        {
            if (adobe_)
            {
                record_root_ = object;
                reserved_refs_ = 1;
            }
            properties(object, 0, true);
        }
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


    /* [GC:] EN: Encode arguments as a strict array, or one header value.
     * RU: Записать аргументы как строгий массив или значение заголовка. */
    void remoting(unsigned int count, const FVM_Value *values, bool arguments, Bytes &out)
    {
        if (arguments)
        {
            integer(STRICT_ARRAY, 1);
            integer(count, 4);
            reserved_refs_ = 1;
        }
        for (unsigned int i = 0; i < count; ++i)
        {
            encode(values[i], arguments ? 1 : 0);
        }
        out.swap(bytes_);
    }


    /* [GC:] EN: Encode a counted argument list and publish only complete results.
     * RU: Записать список аргументов с количеством и вернуть только полный результат. */
    void arguments(unsigned int count, const FVM_Value *values, Bytes &out)
    {
        require(count <= FVM_SOL_MAX_SHORT_STRING, FVM_UNSUPPORTED);
        integer(count, 2);
        for (unsigned int i = 0; i < count; ++i)
        {
            const FVM_Value &value = values[i];
            if (value.type == FVM_VALUE_OBJECT &&
                (value.object->invocable.callback || value.object->constructable.callback))
            {
                complex(value.object, OBJECT, 0); /* A top-level function loses its executable body. */
            }
            else
            {
                encode(value, 0);
            }
        }
        out.swap(bytes_);
    }
};
}


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result write(FVM_Context *context, FVM_Object *data, FVM_Object *registry, const fvm_detail::string &name,
                 unsigned int version, Bytes &output, unsigned int mode)
{
    if (!context || !data || data->owner != context || (mode != encoding && mode != encoding_amf3))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        Writer writer(context, FVM_SOL_MAX_BYTES, false, version, mode == encoding ? registry : 0);
        writer.record(data, name, mode, output);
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


#include "sol_write_api.inc"
