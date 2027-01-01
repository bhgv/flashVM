/* Copyright (c) 2027 bhgv
 * EN: Serialize bounded raw values independently of VM string size.
 * RU: Ограничивать размер значений отчёта независимо от размера строк ВМ.
 */


/* EN: Write size as decimal JSON without narrowing size_t on Win64.
 * RU: Записать size в JSON десятичными цифрами без сужения size_t на Win64. */
void byte_count(Bytes &out, size_t size)
{
    char digits[sizeof(size_t) * 3];
    size_t i = sizeof(digits);
    do
    {
        digits[--i] = static_cast<char>('0' + size % 10);
        size /= 10;
    } while (size);
    append(out, digits + i, sizeof(digits) - i);
}


/* EN: Save a typed value in out without getters or guest code. Explicitly
 * mark a byte prefix so a large model argument cannot erase the backtrace.
 * RU: Сохранить значение без вызова скрипта. Явно помечать префикс байтов,
 * чтобы большой аргумент модели не приводил к потере стека вызовов. */
void value(Bytes &out, const FVM_Value &v)
{
    text(out, "{\"type\":");
    integer(out, (unsigned long)v.type);
    text(out, ",\"value\":");
    if (v.type == FVM_VALUE_OBJECT)
    {
        identity(out, v.object);
    }
    else if (v.type == FVM_VALUE_STRING)
    {
        const size_t size = fvm_value_string_size(&v);
        const size_t shown = size < FVM_CRASH_STRING_PREVIEW ? size : FVM_CRASH_STRING_PREVIEW;
        quoted(out, v.string, shown);
        if (shown != size)
        {
            text(out, ",\"truncated\":true,\"byte_length\":");
            byte_count(out, size);
        }
    }
    else if (v.type == FVM_VALUE_NUMBER)
    {
        char b[64];
        std::sprintf(b, "%.17g", v.number);
        quoted(out, b, std::strlen(b));
    }
    else if (v.type == FVM_VALUE_BOOLEAN)
    {
        text(out, v.boolean ? "true" : "false");
    }
    else
    {
        text(out, "null");
    }
    text(out, ",\"primitive_meta\":");
    identity(out, v.metatable);
    text(out, "}");
}
