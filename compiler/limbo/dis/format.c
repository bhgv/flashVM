/* Copyright (c) 2026 bhgv
 * EN: Check Sys format arguments and generate the native variadic frame map.
 * RU: Проверка аргументов формата Sys и построение карты вариативного кадра. */
#include "internal.h"
#include <ctype.h>
#include <string.h>


/* EN: Consume the next variadic argument if its actual type matches kind.
 * RU: Принять следующий вариативный аргумент, если его тип совпадает с kind. */
static int format_argument(const Value *values, unsigned count, unsigned *index, TypeKind kind)
{
    if (*index >= count || !values[*index].type || values[*index].type->kind != kind)
    {
        return 0;
    }
    (*index)++;
    return 1;
}


/* EN: Resolve one conversion's expected type, with void for %% and %r.
 * RU: Определить тип одного преобразования; %% и %r обходятся без аргумента. */
static TypeKind verb_type(unsigned ch, int big)
{
    switch (ch)
    {
        case '%':
        case 'r':
            return T_VOID;
        case 's':
        case 'q':
            return T_STRING;
        case 'c':
            return T_INT;
        case 'd':
        case 'o':
        case 'x':
        case 'X':
            return big ? T_BIG : T_INT;
        case 'e':
        case 'E':
        case 'f':
        case 'g':
        case 'G':
            return T_REAL;
        default:
            return 0;
    }
}


/* EN: Check flags, literal or argument width and precision, and the conversion value.
 * RU: Проверить флаги, ширину, точность и тип преобразуемого значения. */
static int conversion(const char *text, size_t length, size_t *at, const Value *values,
    unsigned count, unsigned *argument)
{
    unsigned mask = 0;
    int width = 0;
    int dot = 0;
    for (; *at < length; (*at)++)
    {
        const char *flags = "+-#,bu";
        unsigned char ch = (unsigned char)text[*at];
        const char *flag = ch ? strchr(flags, ch) : NULL;
        if (flag)
        {
            unsigned bit = 1U << (flag - flags);
            if (mask & bit)
            {
                return 0;
            }
            mask |= bit;
        }
        else if (ch == '.' && !dot)
        {
            dot = 1;
            width = 0;
        }
        else if (ch == '*' && !width)
        {
            if (!format_argument(values, count, argument, T_INT))
            {
                return 0;
            }
            width = 1;
        }
        else if (isdigit(ch) && !width)
        {
            while (*at + 1 < length && isdigit((unsigned char)text[*at + 1]))
            {
                (*at)++;
            }
            width = 1;
        }
        else
        {
            TypeKind kind = verb_type(ch, (mask & (1U << 4)) != 0);
            return kind && (kind == T_VOID || format_argument(values, count, argument, kind));
        }
    }
    return 0;
}


/* EN: Check an actual constant against every supplied variadic slot.
 * RU: Проверить константу формата по всем переданным вариативным слотам. */
static int check_format(Compiler *c, const Value *values, unsigned fixed, unsigned count)
{
    Value format = values[fixed - 1];
    unsigned argument = fixed;
    const Datum *datum;
    size_t at;
    if (format.type != primitive(T_STRING) || format.mode != MP)
    {
        return 0;
    }
    datum = &c->data[format.offset / CELL];
    for (at = 0; at < datum->length; at++)
    {
        if (datum->text[at] == '%')
        {
            at++;
            if (!conversion(datum->text, datum->length, &at, values, count, &argument))
            {
                return 0;
            }
        }
    }
    return argument == count;
}


/* EN: Verify a known Sys formatting ABI and intern its call-specific native descriptor.
 * RU: Проверить ABI форматирования Sys и добавить дескриптор для данного вызова. */
unsigned format_frame(Compiler *c, Site site, const Import *import, const Value *values, unsigned count,
    unsigned *offsets)
{
    const Prototype *fn = &import->prototype;
    Descriptor descriptor = {0};
    unsigned index;
    if (!token_is(import->owner->name, "Sys") ||
        !(token_is(fn->name, "print") || token_is(fn->name, "sprint") ||
            token_is(fn->name, "aprint") || token_is(fn->name, "fprint")) ||
        !fn->count || !check_format(c, values, fn->count, count))
    {
        compiler_error(c, site, "unsupported variadic call or arguments incompatible with literal Sys format");
        return 0;
    }
    descriptor.size = fn->extent;
    for (index = 0; index < count; index++)
    {
        const Type *type = index < fn->count ? fn->formals[index] : values[index].type;
        if (index >= fn->count)
        {
            offsets[index] = align_to(descriptor.size, type->align);
            if (offsets[index] > FRAME_LIMIT || type->size > FRAME_LIMIT - offsets[index])
            {
                compiler_error(c, site, "variadic frame extent exceeds the native limit");
                return 0;
            }
            descriptor.size = offsets[index] + type->size;
        }
        map_type(descriptor.roots, type, offsets[index]);
    }
    descriptor.size = align_to(descriptor.size, CELL);
    return add_descriptor(c, site, &descriptor);
}
