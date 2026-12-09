/* Copyright (c) 2026 bhgv
 * EN: Native operands for applying a controller-compiled breakpoint condition.
 * RU: Нативные операнды для применения условия точки, собранного контроллером.
 */
#ifndef DVM_DEBUG_CONDITION_H
#define DVM_DEBUG_CONDITION_H
#include <stdint.h>

#define DVM_DEBUG_CONDITION_NODES 24 /* Bounded tree, at most eight comparisons. */
#define DVM_DEBUG_CONDITION_PATH_BYTES 640 /* Aggregate hex path arena for typed operands. */
#define DVM_DEBUG_RETURN_PATH "2472657475726e" /* Symbolic $return operand. */


/* EN: Copied scalar produced by a verified return store of the current function.
 * RU: Скопированный скаляр проверенной записи результата текущей функции. */
typedef struct DebugReturnValue
{
    int kind;       /* SBL scalar kind, or zero when unavailable. */
    int64_t number; /* Signed integer or unsigned byte. */
    double real;    /* Real result when kind is 'f'. */
} DebugReturnValue;


/* EN: Each node is either a Boolean branch or a checked comparison at a frame slot.
 * RU: Узел задаёт логическую ветвь либо проверяемое сравнение поля кадра. */
typedef struct DebugConditionNode
{
    char kind;        /* &, |, !, word, real, byte, or mapped reference. */
    char comparison;  /* e/n/l/g/L/G encode ==, !=, <, >, <=, >=. */
    uint8_t left;     /* Index of first child on a Boolean node. */
    uint8_t right;    /* Index of second child on a binary Boolean node. */
    int offset;       /* Frame offset, or index in the path arena for a typed operand. */
    int index;        /* Nonnegative array index, or -1 for a local slot. */
    union
    {
        int64_t integer; /* Scalar integer constant. */
        double real;     /* Scalar real constant. */
    } value;             /* Nil comparisons use neither field. */
} DebugConditionNode;


/* EN: Retain a validated immutable condition inline with its point.
 * RU: Хранить проверенное неизменяемое условие вместе с точкой. */
typedef struct DebugCondition
{
    unsigned count; /* Nodes from index zero, or zero for an ordinary point. */
    int instructions; /* Module instruction extent expected by the compiled plan. */
    unsigned path_bytes; /* Used prefix of the path arena. */
    int on_return; /* Evaluate at the completed value's return instruction in this source statement. */
    char paths[DVM_DEBUG_CONDITION_PATH_BYTES]; /* NUL-terminated validated Watch paths. */
    DebugConditionNode nodes[DVM_DEBUG_CONDITION_NODES]; /* Native-only values. */
} DebugCondition;

struct REG;


/* EN: Decode the complete native operand plan. Return zero on malformed or oversized input.
 * RU: Разобрать полный план нативных операндов. Вернуть ноль при ошибке формата или предела. */
int dvm_debug_decode_condition(DebugCondition *output, const char *plan);


/* [GC:] EN: Apply an admitted plan on the ACTIVE owner. Return one for a match, zero for
 * false, -1 if a required operand is unavailable. Frame and object references never escape.
 * RU: Применить план в ACTIVE-задаче. Вернуть один при совпадении, ноль для ложного значения,
 * -1 при недоступном операнде. Ссылки кадра и объектов не выходят наружу. */
int dvm_debug_match_condition(const DebugCondition *condition, const struct REG *registers, int instructions,
                              int pc, const DebugReturnValue *value);
#endif
