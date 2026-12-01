/* Copyright (c) 2026 bhgv
 * EN: Produce typed literals and evaluate literal module constants, including iota.
 * RU: Типизированные литералы и вычисление констант модулей, включая iota. */
#include "internal.h"
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>


/* EN: Intern a typed MP literal; take ownership of an optional string value.
 * RU: Поместить литерал в MP, принимая владение строкой при её наличии. */
static Value data_value(Compiler *c, Site site, const Type *type, uint64_t bits, char *text, size_t length)
{
    unsigned index;
    for (index = 0; index < c->data_count; index++)
    {
        const Datum *datum = &c->data[index];
        if (datum->type == type && datum->bits == bits && datum->length == length &&
            (!text || !memcmp(datum->text, text, length)))
        {
            free(text);
            return (Value){type, MP, (int)(index * CELL), 0};
        }
    }
    if (c->data_count == DATA_LIMIT)
    {
        free(text);
        compiler_error(c, site, "too many module data literals");
        return (Value){0};
    }
    c->data[index] = (Datum){type, bits, text, length};
    c->data_count++;
    return (Value){type, MP, (int)(index * CELL), 0};
}


/* EN: Keep an integer as a signed30 immediate when it fits, otherwise in MP.
 * RU: Оставить целое в операнде signed30 либо сохранить в MP. */
Value integer(Compiler *c, Site site, int64_t number)
{
    const Type *type = primitive(T_INT);
    if (number >= -INT64_C(536870912) && number <= INT64_C(536870911))
    {
        return (Value){type, IMMEDIATE, (int)number, 0};
    }
    return data_value(c, site, type, (uint64_t)number, NULL, 0);
}


/* EN: Return a mapped MP cell initialized to the runtime's nil reference.
 * RU: Вернуть ячейку MP, инициализируемую значением nil. */
Value nil_value(Compiler *c, Site site)
{
    return data_value(c, site, primitive(T_NIL), 0, NULL, 0);
}


/* EN: Read decimal or radix digits into bits, with explicit unsigned overflow checks.
 * RU: Прочитать десятичные цифры или цифры заданного основания с проверкой переполнения. */
static int digits(const char *text, unsigned base, uint64_t *bits)
{
    uint64_t value = 0;
    if (!*text)
    {
        return 0;
    }
    for (; *text; text++)
    {
        unsigned char ch = (unsigned char)*text;
        unsigned digit = isdigit(ch) ? (unsigned)(ch - '0') : (unsigned)(tolower(ch) - 'a' + 10);
        if (!isalnum(ch) || digit >= base || value > (UINT64_MAX - digit) / base)
        {
            return 0;
        }
        value = value * base + digit;
    }
    *bits = value;
    return 1;
}


/* EN: Decode the first Unicode scalar of a checked character literal.
 * RU: Декодировать символ из проверенного литерала UTF-8. */
static uint32_t first_scalar(const char *text, size_t size)
{
    const unsigned char *bytes = (const unsigned char *)text;
    uint32_t value = bytes[0];
    size_t index;
    if (size > 1)
    {
        value &= 0x7fU >> size;
        for (index = 1; index < size; index++)
        {
            value = (value << 6) | (bytes[index] & 63U);
        }
    }
    return value;
}


/* EN: Lower one already parsed number, string, character, or nil token.
 * RU: Преобразовать разобранный числовой, строковый, символьный литерал или nil. */
Value literal(Compiler *c, Site site, Token token)
{
    uint64_t bits;
    char spelling[128];
    char *radix;
    if (token_is(token, "nil"))
    {
        return nil_value(c, site);
    }
    if (!token.size)
    {
        compiler_error(c, site, "expected a literal");
        return (Value){0};
    }
    if (token.text[0] == '"' || token.text[0] == '\'')
    {
        size_t length;
        char *text = read_string(c, site, token, &length);
        if (!text)
        {
            return (Value){0};
        }
        if (token.text[0] == '\'')
        {
            uint32_t scalar = first_scalar(text, length);
            free(text);
            return integer(c, site, scalar);
        }
        return data_value(c, site, primitive(T_STRING), 0, text, length);
    }
    if (token.size >= sizeof(spelling) || !isdigit((unsigned char)token.text[0]))
    {
        compiler_error(c, site, "expected a numeric literal");
        return (Value){0};
    }
    memcpy(spelling, token.text, token.size);
    spelling[token.size] = 0;
    radix = strpbrk(spelling, "rR");
    if (radix)
    {
        uint64_t base;
        *radix++ = 0;
        if (!digits(spelling, 10, &base) || base < 2 || base > 36 || !digits(radix, (unsigned)base, &bits))
        {
            compiler_error(c, site, "invalid based integer literal");
            return (Value){0};
        }
    }
    else if (strpbrk(spelling, ".eE"))
    {
        char *end;
        double real;
        errno = 0;
        real = strtod(spelling, &end);
        if (errno || *end || sizeof(real) != sizeof(bits))
        {
            compiler_error(c, site, "invalid binary64 real literal");
            return (Value){0};
        }
        memcpy(&bits, &real, sizeof(bits));
        return data_value(c, site, primitive(T_REAL), bits, NULL, 0);
    }
    else if (!digits(spelling, 10, &bits))
    {
        compiler_error(c, site, "integer literal out of range");
        return (Value){0};
    }
    return integer(c, site, (int64_t)bits);
}


/* EN: Decode an int constant's payload from an immediate or existing data slot.
 * RU: Взять значение целой константы из операнда или MP. */
static uint64_t integer_bits(const Compiler *c, Value value)
{
    if (value.mode == MP)
    {
        return c->data[(unsigned)value.offset / CELL].bits;
    }
    return (uint64_t)(int64_t)value.offset;
}


/* EN: Evaluate a literal expression without a running frame. ordinal supplies iota.
 * RU: Вычислить литеральное выражение без кадра. ordinal задаёт iota. */
static Value constant_expression(Compiler *c, Site site, unsigned ordinal)
{
    Site left = child(site);
    Site right = next(left);
    Token head = first_token(site);
    Value value;
    if (is_site(site, "Primary") && !left.node.kind)
    {
        if (token_is(head, "iota"))
        {
            return integer(c, site, (int64_t)ordinal);
        }
        return literal(c, site, head);
    }
    if (is_site(site, "Unary") && token_is(head, "-"))
    {
        value = constant_expression(c, left, ordinal);
        if (value.type && value.type->kind == T_INT)
        {
            return integer(c, site, (int64_t)(UINT64_C(0) - integer_bits(c, value)));
        }
    }
    else if (is_site(site, "Additive") && right.node.kind)
    {
        value = constant_expression(c, left, ordinal);
        for (; right.node.kind && !c->error[0]; left = right, right = next(right))
        {
            Cursor gap = between(left, right);
            Token op = read_token(&gap);
            Value rhs = constant_expression(c, right, ordinal);
            uint64_t a;
            uint64_t b;
            if (!value.type || !rhs.type || value.type->kind != T_INT || rhs.type->kind != T_INT ||
                !(token_is(op, "+") || token_is(op, "-")))
            {
                compiler_error(c, site, "unsupported constant arithmetic");
                return (Value){0};
            }
            a = integer_bits(c, value);
            b = integer_bits(c, rhs);
            value = integer(c, site, (int64_t)(token_is(op, "+") ? a + b : a - b));
        }
        return value;
    }
    else if (left.node.kind && !right.node.kind &&
        (!is_site(site, "Unary") || is_site(left, "Power")) &&
        (!is_site(site, "Postfix") || site.node.end == left.node.end) &&
        (!is_site(site, "LoadExpression") || !token_is(head, "load")))
    {
        return constant_expression(c, left, ordinal);
    }
    compiler_error(c, site, "unsupported constant expression");
    return (Value){0};
}


/* EN: Resolve an explicitly module-qualified constant and its iota ordinal.
 * RU: Разрешить константу по имени модуля и вычислить её значение iota. */
Value constant(Compiler *c, Site site, Module *owner, Token name)
{
    unsigned ordinal = 0;
    Site member = owner == c->implemented ? own_member(c, name, &ordinal) : find_member(owner, name, &ordinal);
    if (!token_is(first_token(member), "con"))
    {
        compiler_error(c, site, "unknown constant %.*s in %.*s", (int)name.size, name.text,
            (int)owner->name.size, owner->name.text);
        return (Value){0};
    }
    return constant_expression(c, child(member), ordinal);
}
