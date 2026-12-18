/* Copyright (c) 2026 bhgv
 * EN: Normalize identifier tokens of the AS3 syntax tree for binding.
 * RU: Нормализовать токены идентификаторов дерева AS3 для привязки имён.
 */
#include "binding_internal.h"
#include <stdlib.h>
#include <string.h>


/* EN: Convert one validated hexadecimal escape digit to its value.
 * RU: Получить значение проверенной шестнадцатеричной цифры экранирования. */
static unsigned hex_digit(unsigned char digit)
{
    if (digit <= '9')
    {
        return digit - '0';
    }
    return digit <= 'F' ? digit - 'A' + 10U : digit - 'a' + 10U;
}


/* EN: Copy n parsed identifier bytes to output, converting Unicode escapes.
 * The output has room for n bytes. Return the number written.
 * RU: Скопировать n разобранных байтов идентификатора с декодированием Unicode.
 * В output есть место для n байтов. Вернуть число записанных байтов. */
static size_t copy_identifier(char *output, const char *input, size_t n)
{
    size_t written = 0;
    for (size_t i = 0; i < n; ++i)
    {
        if (input[i] != '\\' || n - i < 6 || input[i + 1] != 'u')
        {
            output[written++] = input[i];
            continue;
        }
        unsigned value = 0;
        for (size_t digit = 0; digit < 4; ++digit)
        {
            value = (value << 4) + hex_digit((unsigned char)input[i + 2 + digit]);
        }
        i += 5;
        if (value >= 0x800U)
        {
            output[written++] = (char)(0xe0U | (value >> 12));
            output[written++] = (char)(0x80U | ((value >> 6) & 0x3fU));
        }
        else if (value >= 0x80U)
        {
            output[written++] = (char)(0xc0U | (value >> 6));
        }
        output[written++] = value >= 0x80U ? (char)(0x80U | (value & 0x3fU)) : (char)value;
    }
    return written;
}


/* EN: Copy the qualified name via recorded parts, excluding interspersed trivia.
 * RU: Скопировать составное имя по записанным компонентам без пробелов и комментариев. */
static size_t copy_qualified(char *output, const As3BindState *state, const As3SyntaxNode *node)
{
    const As3SyntaxNode *items = state->program->syntax.items;
    size_t size = 0;
    size_t index = node->first_child;
    while (index != AS3_SYNTAX_NONE)
    {
        const As3SyntaxNode *part = &items[index];
        if (size)
        {
            if (node->kind == AS3_NODE_QUALIFIED_NAME && node->token_size && part->next_sibling == AS3_SYNTAX_NONE)
            {
                output[size++] = ':';
                output[size++] = ':';
            }
            else
            {
                output[size++] = '.';
            }
        }
        size += copy_identifier(output + size, state->source + part->begin, part->end - part->begin);
        index = part->next_sibling;
    }
    return size;
}


/* EN/RU: See binding_internal.h. / См. binding_internal.h. */
const char *as3_bind_name(As3BindState *state, size_t index)
{
    if (state->exhausted)
    {
        return NULL;
    }
    char **name = &state->sites[index + 1].name;
    if (*name)
    {
        return *name;
    }
    const As3SyntaxNode *node = &state->program->syntax.items[index];
    const int qualified = node->kind == AS3_NODE_IMPORT || node->kind == AS3_NODE_QUALIFIED_NAME;
    const size_t bytes = qualified || !node->token_size ? node->end - node->begin : node->token_size;
    *name = malloc(bytes + 1);
    if (!*name)
    {
        state->exhausted = 1;
        return NULL;
    }
    size_t size;
    if (qualified)
    {
        size = copy_qualified(*name, state, node);
    }
    else if (node->token_size)
    {
        size = copy_identifier(*name, state->source + node->token, node->token_size);
    }
    else
    {
        size = copy_identifier(*name, state->source + node->begin, node->end - node->begin);
    }
    (*name)[size] = 0;
    return *name;
}


/* EN/RU: See binding_internal.h. / См. binding_internal.h. */
char *as3_bind_join(As3BindState *state, const char *prefix, size_t length, const char *name)
{
    const size_t size = strlen(name) + 1;
    char *qualified = malloc(length + (length ? 1 : 0) + size);
    if (!qualified)
    {
        state->exhausted = 1;
        return NULL;
    }
    if (length)
    {
        memcpy(qualified, prefix, length);
        qualified[length++] = '.';
    }
    memcpy(qualified + length, name, size);
    return qualified;
}
