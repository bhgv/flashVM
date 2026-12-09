/* Copyright (c) 2026 bhgv
 * EN: Validate a bounded prefix tree of native debugger operands.
 * RU: Проверять ограниченное префиксное дерево нативных операндов отладчика.
 */
#include "condition.h"
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>


/* EN: Consume one decimal field followed by a colon, with a caller-provided range.
 * RU: Прочитать десятичное поле с двоеточием и диапазоном вызывающего кода. */
static int field(const char **cursor, int minimum, int maximum, int *out)
{
    const char *at = *cursor;
    const char *digits = at + (*at == '-');
    if (*digits < '0' || *digits > '9')
    {
        return 0;
    }
    errno = 0;
    char *end;
    long value = strtol(at, &end, 10);
    if (errno || *end != ':' || value < minimum || value > maximum)
    {
        return 0;
    }
    *cursor = end + 1;
    *out = (int)value;
    return 1;
}


/* EN: Decode the typed literal and advance through the required record delimiter.
 * RU: Прочитать типизированный литерал и обязательный разделитель записи. */
static int literal(DebugConditionNode *node, const char **cursor)
{
    const char *at = *cursor;
    const char *digits = at + (*at == '-');
    if (*digits < '0' || *digits > '9')
    {
        return 0;
    }
    char *end;
    errno = 0;
    if (node->kind == 'r' || node->kind == 'R')
    {
        node->value.real = strtod(at, &end);
        if (!isfinite(node->value.real))
        {
            return 0;
        }
    }
    else
    {
        node->value.integer = strtoll(at, &end, 10);
        if ((node->kind == 'p' || node->kind == 'P') && (node->value.integer != 0 || node->index != -1 ||
            (node->comparison != 'e' && node->comparison != 'n')))
        {
            return 0;
        }
    }
    if (errno || *end != ';')
    {
        return 0;
    }
    *cursor = end + 1;
    return 1;
}


/* EN: Save a bounded lowercase hex path for a typed condition leaf.
 * RU: Сохранить короткий путь hex в нижнем регистре для типизированного листа условия. */
static int operand_path(DebugCondition *condition, DebugConditionNode *node, const char **cursor)
{
    const char *path = *cursor;
    size_t size = strspn(path, "0123456789abcdef/");
    if (!size || path[size] != ':' || size >= sizeof(condition->paths) - condition->path_bytes)
    {
        return 0;
    }
    node->offset = (int)condition->path_bytes;
    node->index = -1;
    memcpy(condition->paths + condition->path_bytes, path, size);
    if (size == sizeof(DVM_DEBUG_RETURN_PATH) - 1 && !memcmp(path, DVM_DEBUG_RETURN_PATH, size))
    {
        if (node->kind == 'P')
        {
            return 0;
        }
        condition->on_return = 1;
    }
    condition->path_bytes += (unsigned)size + 1U;
    *cursor = path + size + 1;
    return 1;
}


/* EN: Consume a prefix subtree, reserving nodes only within the inline arena.
 * RU: Прочитать префиксное поддерево, выделяя узлы только в заданном массиве. */
static int subtree(DebugCondition *condition, const char **cursor, unsigned *leaves, unsigned depth)
{
    if (!**cursor || depth >= 16 || condition->count == DVM_DEBUG_CONDITION_NODES)
    {
        return 0;
    }
    DebugConditionNode *node = condition->nodes + condition->count++;
    node->kind = *(*cursor)++;
    if (node->kind == '&' || node->kind == '|' || node->kind == '!')
    {
        if (**cursor != ';')
        {
            return 0;
        }
        ++*cursor;
        node->left = (uint8_t)condition->count;
        if (!subtree(condition, cursor, leaves, depth + 1))
        {
            return 0;
        }
        if (node->kind == '!')
        {
            return 1;
        }
        node->right = (uint8_t)condition->count;
        return subtree(condition, cursor, leaves, depth + 1);
    }
    const char *at = *cursor;
    if (!strchr("wbrpWRP", node->kind) || at[0] != ':' || !at[1] || !strchr("enlgLG", at[1]) || at[2] != ':' || ++*leaves > 8)
    {
        return 0;
    }
    node->comparison = at[1];
    *cursor = at + 3;
    if (strchr("WRP", node->kind))
    {
        return operand_path(condition, node, cursor) && literal(node, cursor);
    }
    return field(cursor, 0, INT_MAX, &node->offset) && field(cursor, -1, INT_MAX, &node->index) && literal(node, cursor);
}


/* EN/RU: See condition.h. / См. condition.h. */
int dvm_debug_decode_condition(DebugCondition *output, const char *plan)
{
    DebugCondition parsed = {0};
    unsigned leaves = 0;
    if (!subtree(&parsed, &plan, &leaves, 0) || *plan)
    {
        return 0;
    }
    *output = parsed;
    return 1;
}
