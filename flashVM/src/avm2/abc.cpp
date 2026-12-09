/* Copyright (c) 2026 bhgv
 * EN: Read the bounded ABC tables before handing anything to an AVM2 verifier.
 * RU: Читать ограниченные таблицы ABC перед передачей в верификатор AVM2.
 */
#include "abc.hpp"

namespace
{


/* EN: Borrow an immutable payload and advance only within its extent.
 * RU: Заимствовать неизменяемый блок и перемещаться только в его пределах. */
class Reader
{
    const unsigned char *data_; /* Borrowed ABC payload. */
    size_t size_;               /* Total payload bytes. */
    size_t cursor_;             /* Next unread byte. */

  public:

    /* EN: Read an ABC image from a checked offset.
     * RU: Читать образ ABC с проверенного смещения. */
    Reader(const unsigned char *data, size_t size, size_t offset = 4)
        : data_(data), size_(size), cursor_(offset)
    {
    }


    /* EN: Return the offset of the next unread byte.
     * RU: Вернуть смещение следующего непрочитанного байта. */
    size_t offset() const
    {
        return cursor_;
    }


    /* EN: Advance by bytes, returning false if the payload ends earlier.
     * RU: Перейти на bytes байтов, вернув false при выходе за границу. */
    bool skip(unsigned long bytes)
    {
        if (bytes > size_ - cursor_)
        {
            return false;
        }
        cursor_ += bytes;
        return true;
    }


    /* EN: Consume one byte into value, returning false at the end.
     * RU: Прочитать байт в value, вернув false в конце блока. */
    bool byte(unsigned int &value)
    {
        if (cursor_ == size_)
        {
            return false;
        }
        value = data_[cursor_++];
        return true;
    }


    /* EN: Decode a variable-width integer with upper bits in the fifth byte
     * limited by mask. A missing terminator or high bits fail the read.
     * RU: Прочитать число переменной длины с маской mask пятого байта.
     * Незавершённое число или лишние старшие биты отклоняются. */
    bool number(unsigned long &value, unsigned int mask = 3)
    {
        value = 0;
        for (unsigned int shift = 0; shift <= 28; shift += 7)
        {
            unsigned int next;
            if (!byte(next) || (shift == 28 && (next & ~mask)))
            {
                return false;
            }
            value |= (unsigned long)(next & 0x7f) << shift;
            if (!(next & 0x80))
            {
                return true;
            }
        }
        return false;
    }


    /* EN: Consume count ordinary U30 operands without retaining their values.
     * RU: Прочитать count операндов U30 без сохранения значений. */
    bool numbers(unsigned long count)
    {
        unsigned long value;
        while (count != 0 && number(value))
        {
            --count;
        }
        return count == 0;
    }


    /* EN: Read a U30 length followed by that many U30 operands.
     * RU: Прочитать длину U30 и указанное число операндов U30. */
    bool list()
    {
        unsigned long count;
        return number(count) && numbers(count);
    }
};


/* EN: Consume one name record using the operand layout of its kind.
 * RU: Прочитать запись имени с форматом операндов соответствующего вида. */
bool multiname(Reader &reader)
{
    unsigned int kind;
    if (!reader.byte(kind))
    {
        return false;
    }
    switch (kind)
    {
    case 0x07:
    case 0x0d:
    case 0x09:
    case 0x0e:
        return reader.numbers(2);
    case 0x0f:
    case 0x10:
    case 0x1b:
    case 0x1c:
        return reader.numbers(1);
    case 0x11:
    case 0x12:
        return true;
    case 0x1d:
        return reader.numbers(1) && reader.list();
    default:
        return false;
    }
}


/* EN: Consume each encoded constant pool, omitting the implicit zero entry.
 * RU: Прочитать пулы констант с учётом неявной нулевой записи. */
bool pools(Reader &reader)
{
    enum Pool { Integers, Unsigned, Doubles, Strings, Namespaces, NamespaceSets, Multinames };
    for (unsigned int pool = Integers; pool <= Multinames; ++pool)
    {
        unsigned long count;
        if (!reader.number(count))
        {
            return false;
        }
        for (unsigned long i = 1; i < count; ++i)
        {
            unsigned long value;
            unsigned int kind;
            bool valid;
            switch (pool)
            {
            case Integers:
            case Unsigned:
                valid = reader.number(value, 15);
                break;
            case Doubles:
                valid = reader.skip(8);
                break;
            case Strings:
                valid = reader.number(value) && reader.skip(value);
                break;
            case Namespaces:
                valid = reader.byte(kind) && reader.numbers(1);
                break;
            case NamespaceSets:
                valid = reader.list();
                break;
            default:
                valid = multiname(reader);
                break;
            }
            if (!valid)
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Consume a method signature and its optional defaults and debug names.
 * RU: Прочитать сигнатуру метода, значения по умолчанию и имена параметров. */
bool method(Reader &reader)
{
    unsigned long parameters;
    unsigned int flags;
    if (!reader.number(parameters) || !reader.numbers(parameters + 2) || !reader.byte(flags))
    {
        return false;
    }
    if (flags & 0x08)
    {
        unsigned long defaults;
        if (!reader.number(defaults) || !defaults || defaults > parameters)
        {
            return false;
        }
        for (unsigned long i = 0; i < defaults; ++i)
        {
            if (!reader.numbers(1) || !reader.skip(1))
            {
                return false;
            }
        }
    }
    return !(flags & 0x80) || reader.numbers(parameters);
}


/* EN: Consume the own members of a class, script or activation.
 * RU: Прочитать собственные члены класса, скрипта или активации. */
bool traits(Reader &reader)
{
    unsigned long count;
    if (!reader.number(count))
    {
        return false;
    }
    for (unsigned long i = 0; i < count; ++i)
    {
        unsigned int flags;
        if (!reader.numbers(1) || !reader.byte(flags) || !reader.numbers(2))
        {
            return false;
        }
        unsigned int kind = flags & 0x0f;
        if (kind > 6)
        {
            return false;
        }
        if (kind == 0 || kind == 6)
        {
            unsigned long initial;
            if (!reader.number(initial) || (initial && !reader.skip(1)))
            {
                return false;
            }
        }
        if ((flags & 0x40) && !reader.list())
        {
            return false;
        }
    }
    return true;
}


/* EN: Consume signatures, metadata and paired class declaration tables.
 * RU: Прочитать сигнатуры, метаданные и парные таблицы объявлений классов. */
bool declarations(Reader &reader, unsigned long &methods)
{
    unsigned long metadata, classes;
    if (!reader.number(methods))
    {
        return false;
    }
    for (unsigned long i = 0; i < methods; ++i)
    {
        if (!method(reader))
        {
            return false;
        }
    }
    if (!reader.number(metadata))
    {
        return false;
    }
    for (unsigned long i = 0; i < metadata; ++i)
    {
        unsigned long entries;
        if (!reader.numbers(1) || !reader.number(entries) || !reader.numbers(entries * 2))
        {
            return false;
        }
    }
    if (!reader.number(classes))
    {
        return false;
    }
    for (unsigned long i = 0; i < classes; ++i)
    {
        unsigned int flags;
        if (!reader.numbers(2) || !reader.byte(flags) || ((flags & 0x08) && !reader.numbers(1)) ||
            !reader.list() || !reader.numbers(1) || !traits(reader))
        {
            return false;
        }
    }
    for (unsigned long i = 0; i < classes; ++i)
    {
        if (!reader.numbers(1) || !traits(reader))
        {
            return false;
        }
    }
    return true;
}


/* EN: Read a script entry point and consume the script traits.
 * RU: Прочитать точку входа скрипта и пропустить его члены. */
bool script(Reader &reader, unsigned long methods, unsigned long &initializer)
{
    return reader.number(initializer) && initializer < methods && traits(reader);
}


/* EN: Consume a body and bound its exception ranges and borrowed code.
 * RU: Прочитать тело метода и проверить границы кода и исключений. */
bool body(Reader &reader, const unsigned char *data, unsigned long methods, FVM_ABCBody &out)
{
    if (!reader.number(out.method) || out.method >= methods || !reader.number(out.max_stack) ||
        !reader.number(out.local_count) || !reader.number(out.initial_scope) ||
        !reader.number(out.max_scope) || out.initial_scope > out.max_scope || !reader.number(out.code_size))
    {
        return false;
    }
    out.code = data + reader.offset();
    unsigned long exceptions;
    if (!reader.skip(out.code_size) || !reader.number(exceptions))
    {
        return false;
    }
    for (unsigned long i = 0; i < exceptions; ++i)
    {
        unsigned long from, to, target;
        if (!reader.number(from) || !reader.number(to) || !reader.number(target) ||
            from >= to || to > out.code_size || target >= out.code_size || !reader.numbers(2))
        {
            return false;
        }
    }
    return traits(reader);
}
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read(const unsigned char *data, size_t size, FVM_ABCLayout &layout)
{
    if (!data || size < 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (data[0] != 16 || data[1] != 0 || data[2] != 46 || data[3] != 0)
    {
        return FVM_UNSUPPORTED;
    }
    Reader reader(data, size);
    FVM_ABCLayout result;
    if (!pools(reader) || !declarations(reader, result.method_count) || !reader.number(result.script_count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result.scripts = reader.offset();
    for (unsigned long i = 0; i < result.script_count; ++i)
    {
        unsigned long entry;
        if (!script(reader, result.method_count, entry))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (!reader.number(result.body_count) || result.body_count > result.method_count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result.bodies = reader.offset();
    for (unsigned long i = 0; i < result.body_count; ++i)
    {
        FVM_ABCBody record;
        if (!body(reader, data, result.method_count, record))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (reader.offset() != size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    layout = result;
    return FVM_OK;
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read_script(const unsigned char *data, size_t size, unsigned long methods,
                              size_t &offset, unsigned long &initializer)
{
    if (!data || offset < 4 || offset >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Reader reader(data, size, offset);
    unsigned long entry;
    if (!script(reader, methods, entry))
    {
        return FVM_INVALID_ARGUMENT;
    }
    offset = reader.offset();
    initializer = entry;
    return FVM_OK;
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read_body(const unsigned char *data, size_t size, unsigned long methods,
                            size_t &offset, FVM_ABCBody &out)
{
    if (!data || offset < 4 || offset >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Reader reader(data, size, offset);
    FVM_ABCBody record;
    if (!body(reader, data, methods, record))
    {
        return FVM_INVALID_ARGUMENT;
    }
    offset = reader.offset();
    out = record;
    return FVM_OK;
}
