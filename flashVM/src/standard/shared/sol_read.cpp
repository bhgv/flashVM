/* Copyright (c) 2026 bhgv
 * EN: Read counted AMF0 local-object snapshots without invoking script property accessors.
 * RU: Чтение снимков AMF0 заданной длины без вызова скриптовых свойств.
 */
#include "sol.hpp"
#include "../base_state.hpp"
#include "../date_calendar.hpp"
#include "../xml/xml_internal.hpp"
#include "../../core/execution_work_scope.hpp"
#include "../../core/native_call_guard.hpp"
#include "../../avm2/amf3.hpp"
#include "flashvm/utf8.h"
#include <cstring>
#include <limits>
#include <new>

namespace fvm_sol
{
const unsigned char magic[10] = {'T', 'C', 'S', 'O', 0, 4, 0, 0, 0, 0}; /* TCSO file family. */


/* EN/RU: See sol.hpp. / См. sol.hpp. */
void require(bool condition, FVM_Result result)
{
    if (!condition)
    {
        const Failure error = {result};
        throw error;
    }
}


/* EN/RU: See sol.hpp. / См. sol.hpp. */
bool little_double()
{
    require(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559, FVM_UNSUPPORTED);
    const unsigned char little[] = {0, 0, 0, 0, 0, 0, 0xf0, 0x3f};
    const unsigned char big[] = {0x3f, 0xf0, 0, 0, 0, 0, 0, 0};
    unsigned char bytes[8];
    const double one = 1;
    std::memcpy(bytes, &one, sizeof(bytes));
    const bool native_little = !std::memcmp(bytes, little, sizeof(bytes));
    require(native_little || !std::memcmp(bytes, big, sizeof(bytes)), FVM_UNSUPPORTED);
    return native_little;
}

namespace
{


/* EN: Own the cursor and reference table for one bounded AMF0 record.
 * RU: Владеть курсором и таблицей ссылок одной ограниченной записи AMF0. */
class Reader
{
    FVM_Context *context_;                /* Borrowed owner, guarded across native allocations. */
    FVM_Object *factories_;               /* Retained built-in class captures. */
    const unsigned char *bytes_;          /* Borrowed counted binary input. */
    size_t size_;                         /* Total available bytes. */
    size_t pos_;                          /* Bytes consumed so far. */
    bool little_;                         /* Host IEEE byte order. */
    bool message_;                        /* Apply LocalConnection XML fallback rules. */
    bool adobe_;                          /* Reserve SOL slot zero and track XML object references. */
    unsigned int version_;               /* Version of the movie that opened this record. */
    FVM_Object *registry_;                /* Stored local class aliases, borrowed during decode. */
    FVM_ExecutionWorkScope *work_;         /* Borrowed AVM2 traversal budget for bare values. */
    Initializers *initializers_;           /* Optional record constructor work, staged until decode succeeds. */
    fvm_detail::vector<FVM_Object *> refs_; /* [GC:] Borrowed complex objects in wire order. */


    /* [GC:] EN: Retain a wire reference under the surrounding native-call barrier.
     * RU: Сохранить ссылку из потока под внешней защитой нативного вызова. */
    void add_reference(FVM_Object *object)
    {
        require(refs_.size() < FVM_SOL_MAX_REFERENCES, FVM_UNSUPPORTED);
        refs_.push_back(object);
    }


    /* EN: Consume exactly count bytes within the record. / RU: Прочитать count байтов в пределах записи. */
    const unsigned char *take(size_t count)
    {
        require(count <= size_ - pos_, work_ ? FVM_NOT_FOUND : FVM_INVALID_ARGUMENT);
        const unsigned char *out = bytes_ + pos_;
        pos_ += count;
        return out;
    }


    /* EN: Read a network-order integer of up to four bytes. / RU: Прочитать сетевое целое до четырёх байтов. */
    unsigned long integer(unsigned int width)
    {
        const unsigned char *data = take(width);
        unsigned long value = 0;
        for (unsigned int i = 0; i < width; ++i)
        {
            value = (value << 8) | data[i];
        }
        return value;
    }


    /* EN: Read a counted UTF-8 key or value without requiring a terminator.
     * RU: Прочитать ключ или значение UTF-8 заданной длины без завершающего нуля. */
    const char *text(size_t length)
    {
        const char *data = reinterpret_cast<const char *>(take(length));
        require(fvm_utf8_validate(data, length, 0) == FVM_UTF8_OK);
        return data;
    }


    /* EN: Read a network-order double, including NaN and infinity.
     * RU: Прочитать double в сетевом порядке, включая NaN и бесконечность. */
    double real()
    {
        const unsigned char *wire = take(8);
        unsigned char bytes[8];
        double result = 0;
        for (size_t i = 0; i < sizeof(bytes); ++i)
        {
            bytes[i] = wire[little_ ? sizeof(bytes) - 1 - i : i];
        }
        std::memcpy(&result, bytes, sizeof(bytes));
        return result;
    }


    /* [GC:] EN: Intern a counted string so it can outlive the borrowed input.
     * RU: Сохранить строку заданной длины независимо от заимствованного входа. */
    FVM_Value string(unsigned int width)
    {
        const unsigned long length = integer(width);
        const char *data = text(length);
        FVM_Value value;
        FVM_Result result = fvm_value_string_bytes(&value, data, length);
        result = fvm_native_result(context_, result, &value);
        require(result == FVM_OK, result);
        return value;
    }


    /* [GC:] EN: Make a plain Object with the installed ordinary prototype.
     * RU: Создать обычный Object с установленным встроенным прототипом. */
    FVM_Object *object()
    {
        FVM_Object *out = 0;
        const FVM_Result result = fvm_object_create(context_, &out);
        require(result == FVM_OK, result);
        if (work_ || initializers_)
        {
            out->resource_kind = FVM_RESOURCE_OBJECT;
        }
        out->prototype = context_->object_builtin_prototype;
        return out;
    }


    /* [GC:] EN: Construct a known native Date or XML value from its single decoded argument.
     * RU: Создать нативный Date или XML из одного прочитанного аргумента. */
    FVM_Value construct(const char *name, const FVM_Value &argument)
    {
        FVM_Object *klass = fvm_xml::edge(factories_, name), *out = 0;
        require(klass && klass->constructable.callback, FVM_UNSUPPORTED);
        const FVM_Result result = fvm_function_construct(context_, klass, 1, &argument, &out);
        require(result == FVM_OK && out, result == FVM_OK ? FVM_INVALID_ARGUMENT : result);
        return fvm_xml::object(out);
    }


    /* [GC:] EN: Insert one decoded own value, keeping sparse Array indices distinct from names.
     * RU: Записать собственное значение, отделяя индексы разреженного Array от имён. */
    void property(FVM_Object *owner, const fvm_detail::string &key, const FVM_Value &value)
    {
        unsigned long index = 0;
        if (owner->resource_kind == FVM_RESOURCE_ARRAY && key == "length")
        {
            return; /* Keep the Array length from the AMF array header. */
        }
        const bool array = owner->resource_kind == FVM_RESOURCE_ARRAY;
        if ((array || owner->resource_kind == FVM_RESOURCE_OBJECT) &&
            !std::memchr(key.data(), 0, key.size()) && fvm_as_index(key.c_str(), &index))
        {
            if (array)
            {
                const FVM_Result result = fvm_array_store_own(context_, owner, index, value);
                require(result == FVM_OK, result);
                if (static_cast<double>(index) >= owner->resource_result.number)
                {
                    owner->resource_result = fvm_xml::number(static_cast<double>(index) + 1);
                }
            }
            else
            {
                owner->indexed[index] = value;
            }
            return;
        }
        owner->properties[key] = value;
    }


    /* [GC:] EN: Read one anonymous Object or Array and register it before its children.
     * RU: Прочитать Object или Array и зарегистрировать ссылку до его дочерних значений. */
    FVM_Value complex(unsigned long marker, unsigned int depth)
    {
        FVM_Object *node = 0, *constructor = 0;
        unsigned long count = 0;
        if (marker == OBJECT || marker == TYPED_OBJECT)
        {
            node = object();
            if (marker == TYPED_OBJECT)
            {
                const size_t length = integer(2);
                const char *alias = text(length);
                constructor = attach_class(context_, node, registry_, version_, fvm_detail::string(alias, length));
            }
        }
        else
        {
            count = integer(4);
            require(marker != STRICT_ARRAY || count <= size_ - pos_, work_ ? FVM_NOT_FOUND : FVM_INVALID_ARGUMENT);
            const FVM_Result result = fvm_array_create_like(context_, 0, count, &node, true);
            require(result == FVM_OK, result);
        }
        add_reference(node);
        if (marker == STRICT_ARRAY)
        {
            for (unsigned long i = 0; i < count; ++i)
            {
                const FVM_Result result = fvm_array_store_own(context_, node, i, value(depth + 1));
                require(result == FVM_OK, result);
            }
        }
        else
        {
            for (;;)
            {
                const size_t length = integer(2);
                const char *key = text(length);
                if (!length && pos_ < size_ && bytes_[pos_] == OBJECT_END)
                {
                    ++pos_;
                    break;
                }
                property(node, fvm_detail::string(key, length), value(depth + 1));
            }
        }
        if (constructor)
        {
            const Initializer initializer = {node, constructor};
            initializers_->push_back(initializer);
        }
        return fvm_xml::object(node);
    }


    /* [GC:] EN: Decode one bounded AMF0 value. / RU: Декодировать одно ограниченное значение AMF0. */
    FVM_Value value(unsigned int depth)
    {
        require(depth <= FVM_SOL_MAX_DEPTH, FVM_UNSUPPORTED);
        if (work_)
        {
            const FVM_Result status = work_->step();
            require(status == FVM_OK, status);
        }
        const unsigned long marker = integer(1);
        FVM_Value out;
        fvm_value_undefined(&out);
        switch (marker)
        {
        case NUMBER:
            return fvm_xml::number(real());
        case BOOLEAN:
            fvm_value_boolean(&out, integer(1) != 0);
            return out;
        case STRING:
            return string(2);
        case LONG_STRING:
            return string(4);
        case NIL:
            return fvm_xml::object(0);
        case UNDEFINED:
        case UNSUPPORTED:
            return out;
        case REFERENCE:
        {
            const unsigned long index = integer(2);
            require(index < refs_.size());
            return refs_[index] ? fvm_xml::object(refs_[index]) : out;
        }
        case DATE:
        {
            const FVM_Value time = fvm_xml::number(real());
            take(2); /* The legacy timezone does not alter the stored UTC time. */
            if (work_)
            {
                const FVM_Result status = fvm_date_calendar::timestamp(context_, time.number, out);
                require(status == FVM_OK, status);
                return out;
            }
            return construct("$solDate", time);
        }
        case XML:
        {
            const FVM_Value argument = string(4);
            if (message_ && !work_ && !fvm_xml::edge(context_->global, "XML"))
            {
                add_reference(0);
                FVM_Object *empty = object();
                empty->prototype = 0;
                return fvm_xml::object(empty);
            }
            const FVM_Value xml = construct("$solXML", argument);
            if (adobe_)
            {
                add_reference(xml.object);
            }
            return xml;
        }
        case OBJECT:
        case TYPED_OBJECT:
        case ARRAY:
        case STRICT_ARRAY:
            return complex(marker, depth);
        default:
            require(false, FVM_UNSUPPORTED);
            return out;
        }
    }

  public:


    /* EN: Borrow a complete input record for the current parse.
     * RU: Заимствовать полную запись на время разбора. */
    Reader(FVM_Context *context, FVM_Object *factories, const void *input, size_t size,
           unsigned int version = 0, Initializers *initializers = 0, FVM_Object *registry = 0,
           FVM_ExecutionWorkScope *work = 0)
        : context_(context), factories_(factories), bytes_(static_cast<const unsigned char *>(input)), size_(size),
          pos_(0), little_(little_double()), message_(!initializers),
          adobe_(initializers && context->avm1_shared.sol_format == FVM_AVM1_SHARED_SOL_ADOBE), version_(version),
          registry_(registry), work_(work), initializers_(initializers)
    {
    }


    /* [GC:] EN: Validate the file envelope and read its top-level named data.
     * RU: Проверить заголовок файла и прочитать именованные данные верхнего уровня. */
    FVM_Object *record(bool accept_amf3)
    {
        require(integer(2) == signature && integer(4) == size_ - envelope_size);
        require(!std::memcmp(take(sizeof(magic)), magic, sizeof(magic)));
        const size_t name_length = integer(2);
        text(name_length);
        const unsigned long mode = integer(4);
        if (mode == encoding_amf3 && accept_amf3)
        {
            FVM_Object *out = 0;
            const FVM_Result result = fvm_avm2::read_amf3_sol_fields(context_, bytes_ + pos_, size_ - pos_, &out);
            require(result == FVM_OK, result);
            return out;
        }
        require(mode == encoding, FVM_UNSUPPORTED);
        FVM_Object *out = object();
        if (adobe_)
        {
            add_reference(0); /* Adobe reserves the implicit data object's slot. */
        }
        while (pos_ < size_)
        {
            const size_t length = integer(2);
            const char *key = text(length);
            property(out, fvm_detail::string(key, length), value(0));
            require(integer(1) == 0);
        }
        return out;
    }


    /* [GC:] EN: Decode a counted argument list, keeping identity across all arguments.
     * RU: Прочитать список аргументов, сохраняя идентичность во всём списке. */
    void arguments(fvm_detail::vector<FVM_Value> &out)
    {
        const unsigned long count = integer(2);
        require(count <= size_ - pos_, work_ ? FVM_NOT_FOUND : FVM_INVALID_ARGUMENT);
        out.resize(count);
        for (unsigned long i = 0; i < count; ++i)
        {
            out[i] = value(0);
        }
        require(pos_ == size_);
    }


    /* [GC:] EN: Parse one value and optionally return its exact wire length.
     * RU: Разобрать значение и при необходимости вернуть его длину в байтах. */
    FVM_Value bare(size_t *consumed)
    {
        const FVM_Value decoded = value(0);
        if (consumed)
        {
            *consumed = pos_;
        }
        else
        {
            require(pos_ == size_);
        }
        return decoded;
    }
};
}


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result read(FVM_Context *context, FVM_Object *factories, FVM_Object *registry, unsigned int version, const void *input,
                size_t size, FVM_Object **out, Initializers &initializers, bool accept_amf3)
{
    if (!context || !input || !size || size > FVM_SOL_MAX_BYTES || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        Initializers staged;
        Reader reader(context, factories, input, size, version, &staged, registry);
        *out = reader.record(accept_amf3);
        initializers.swap(staged);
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


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result read_arguments(FVM_Context *context, FVM_Object *factories, const Bytes &input,
    fvm_detail::vector<FVM_Value> &out)
{
    try
    {
        FVM_NativeCallGuard guard(context);
        Reader reader(context, factories, input.begin(), input.size());
        reader.arguments(out);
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


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result read_value(FVM_Context *context, FVM_Object *factories, const void *input, size_t size,
    FVM_Value *out, size_t *consumed, FVM_ExecutionWorkScope *work)
{
    if (!context || !input || !size || size > FVM_SOL_MAX_BYTES || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        Reader reader(context, factories, input, size, 0, 0, 0, work);
        *out = reader.bare(consumed);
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
