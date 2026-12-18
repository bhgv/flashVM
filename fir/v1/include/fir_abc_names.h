/* Copyright (c) 2026 bhgv
 * EN: Shared spelling and argument-list rules for the scalar AS3 compiler.
 * RU: Общие правила имён и списков аргументов скалярного компилятора AS3.
 */
#ifndef FIR_ABC_NAMES_H
#define FIR_ABC_NAMES_H
#include "fir.h"
#include <string.h>

#define FIR_ABC_OPEN_REFERENCE '?' /* Prefix a member use with a captured namespace set. */
#define FIR_ABC_BASE_REFERENCE '^' /* Prefix a lookup starting in the lexical base. / Поиск от лексической базы. */
#define FIR_ABC_MEMBER_NAMESPACE '#' /* Separate a trait's local name from its decoded URI. */


/* EN: Report whether text names a public primitive class callable with one value.
 * RU: Проверить, обозначает ли text открытый простой класс, вызываемый с одним значением. */
static inline int fir_abc_primitive_call(const char *text)
{
    return !strcmp(text, "String") || !strcmp(text, "Number") || !strcmp(text, "Boolean");
}


/* EN: Validate a terminated dotted AS3 name restricted to ASCII identifiers.
 * RU: Проверить завершённое нулём имя AS3 из идентификаторов ASCII через точку. */
static inline int fir_abc_name(const char *text)
{
    int first = 1;
    for (; *text; ++text)
    {
        const char ch = *text;
        if (!first && ch == '.')
        {
            first = 1;
            continue;
        }
        if (ch != '_' && ch != '$' && !(ch >= 'a' && ch <= 'z') &&
            !(ch >= 'A' && ch <= 'Z') && (first || ch < '0' || ch > '9'))
        {
            return 0;
        }
        first = 0;
    }
    return !first;
}


/* EN: Borrow the custom namespace URI from a trait operand, or return NULL.
 * RU: Заимствовать URI пользовательского пространства операнда либо вернуть NULL. */
static inline const char *fir_abc_member_namespace(const char *text)
{
    const char *separator = strchr(text, FIR_ABC_MEMBER_NAMESPACE);
    return separator ? separator + 1 : NULL;
}


/* EN: Require one local identifier with an optional namespace URI.
 * RU: Проверить короткий идентификатор с необязательным URI пространства. */
static inline int fir_abc_member_name(const char *text)
{
    const char *uri = fir_abc_member_namespace(text);
    if (!uri)
    {
        return fir_abc_name(text) && !strchr(text, '.');
    }
    const size_t length = (size_t)(uri - text - 1);
    if (!*uri || length >= FIR_TEXT || memchr(text, '.', length))
    {
        return 0;
    }
    char name[FIR_TEXT];
    memcpy(name, text, length);
    name[length] = 0;
    return fir_abc_name(name);
}


/* EN: Decode the optional one-based namespace-set reference and borrow the name.
 * Return NULL on malformed input. Explicit namespace names have set zero.
 * RU: Декодировать необязательный индекс набора от единицы и заимствовать имя.
 * Неверное представление даёт NULL. Явное пространство имеет индекс ноль. */
static inline const char *fir_abc_reference_name(const char *text, unsigned *index)
{
    unsigned set = 0;
    if (*text == FIR_ABC_BASE_REFERENCE)
    {
        ++text;
    }
    else if (*text == FIR_ABC_OPEN_REFERENCE)
    {
        ++text;
        while (*text >= '0' && *text <= '9')
        {
            set = set * 10U + (unsigned)(*text++ - '0');
            if (set > FIR_LIMIT)
            {
                return NULL;
            }
        }
        if (!set || *text++ != ':' || !*text || strchr(text, FIR_ABC_MEMBER_NAMESPACE))
        {
            return NULL;
        }
    }
    if (index)
    {
        *index = set;
    }
    return text;
}


/* EN: Validate a borrowed authored trait reference with an optional namespace set.
 * RU: Проверить ссылку на авторский член с необязательным набором пространств. */
static inline int fir_abc_member_reference(const char *text)
{
    const char *name = fir_abc_reference_name(text, NULL);
    return name && fir_abc_member_name(name);
}


/* EN: Read a verified argument chain, optionally writing its SSA ids to the
 * caller's array of FIR_ABC_CALL_ARGUMENTS entries. head=-1 means no arguments.
 * RU: Прочитать проверенную цепочку и при наличии values записать индексы SSA.
 * Размер values равен FIR_ABC_CALL_ARGUMENTS, head=-1 означает отсутствие аргументов. */
static inline unsigned fir_abc_arguments(const FirModule *module, int head, int *values)
{
    unsigned count = 0;
    while (head >= 0)
    {
        const FirInstruction *item = &module->instructions[module->values[head].definition];
        if (values)
        {
            values[count] = item->a;
        }
        ++count;
        head = item->b;
    }
    return count;
}
#endif
