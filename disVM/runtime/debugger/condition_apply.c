/* Copyright (c) 2026 bhgv
 * [GC:] EN: Apply a validated debugger condition at the original Dis instruction boundary.
 * RU: Применять проверенное условие отладчика на границе исходной инструкции Dis.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "pool.h"
#include "heap_pool.h"
#include "internal.h"
#include "frames.h"
#include "managed_owner.h"
#include <stdlib.h>
#include <string.h>

extern Pool *heapmem; /* Heap used by the rooted owner and inspector. */

/* [GC:] EN/RU: Contract in watch_condition.inc. / Контракт в watch_condition.inc. */
int dvm_debug_watch_operand(const DebugFrame *frame, int pc, const char *path, int64_t *integer, double *real);


/* [GC:] EN: Borrow one validated scalar in an ordinary owning array while the frame reference is guarded.
 * RU: Заимствовать проверенный скаляр обычного массива под защитой ссылки в кадре. */
static const void *array_operand(Array *array, size_t index, size_t width, DVM_RangeAccess *access)
{
    if (!array || array == H || D2H(array)->t != &Tarray)
    {
        return NULL;
    }
    size_t extent = poolmsize(heapmem, D2H(array));
    if (extent < sizeof(Heap) + sizeof(Array) || dvm_range_access_extend(access, array, sizeof(Array)) != DVM_CELL_ACQUIRED)
    {
        return NULL;
    }
    Array copy;
    memcpy(&copy, array, sizeof(copy));
    if ((copy.root && copy.root != H) || !copy.t || copy.t == H || copy.t->np || copy.t->size != (int)width ||
        copy.data != (uchar *)array + sizeof(Array) || copy.len < 0 || index >= (size_t)copy.len ||
        (size_t)copy.len > (extent - sizeof(Heap) - sizeof(Array)) / width)
    {
        return NULL;
    }
    const void *element = copy.data + index * width;
    return dvm_range_access_extend(access, element, width) == DVM_CELL_ACQUIRED ? element : NULL;
}


/* EN: Apply the comparison to three mutually exclusive ordering results. An unordered real compares unequal.
 * RU: Применить сравнение к трём взаимоисключающим признакам порядка. Неупорядоченное вещественное не равно. */
static int compare(char op, int equal, int less, int greater)
{
    switch (op)
    {
        case 'e': return equal;
        case 'n': return !equal;
        case 'l': return less;
        case 'g': return greater;
        case 'L': return less || equal;
        case 'G': return greater || equal;
        default: return -1;
    }
}


/* [GC:] EN: Copy one exact frame or array scalar and release all guards before reporting the result.
 * RU: Скопировать один точный скаляр кадра или массива и освободить защиты перед возвратом результата. */
static int comparison(const DebugConditionNode *node, const uchar *frame, const Type *type)
{
    int indirect = node->index >= 0 || node->kind == 'p';
    size_t width = node->kind == 'b' ? sizeof(uchar) : node->kind == 'r' ? sizeof(double) : sizeof(WORD);
    size_t slot_width = indirect ? sizeof(void *) : width;
    size_t offset = (size_t)node->offset;
    if (offset < NREG * IBY2WD || offset % slot_width || offset > (size_t)type->size ||
        slot_width > (size_t)type->size - offset)
    {
        return -1;
    }
    size_t slot = offset / sizeof(void *);
    int reference = slot / 8 < (size_t)type->np && (type->map[slot / 8] & (0x80U >> (slot % 8)));
    if (reference != indirect)
    {
        return -1;
    }
    const void *data = frame + offset;
    DVM_RangeAccess access = {0};
    if (dvm_managed_ranges_begin(data, slot_width, NULL, 0, &access) != DVM_CELL_ACQUIRED)
    {
        return -1;
    }
    int result = -1;
    if (indirect)
    {
        void *value;
        memcpy(&value, data, sizeof(value));
        if (node->kind == 'p')
        {
            result = compare(node->comparison, !value || value == H, 0, 0);
            data = NULL;
        }
        else
        {
            data = array_operand(value, (size_t)node->index, width, &access);
        }
    }
    if (data && node->kind == 'r')
    {
        double value;
        memcpy(&value, data, sizeof(value));
        double expected = node->value.real;
        result = compare(node->comparison, value == expected, value < expected, value > expected);
    }
    else if (data)
    {
        WORD value;
        if (node->kind == 'b')
        {
            value = *(const uchar *)data;
        }
        else
        {
            memcpy(&value, data, sizeof(value));
        }
        int64_t expected = node->value.integer;
        result = compare(node->comparison, value == expected, value < expected, value > expected);
    }
    if (!dvm_range_access_end(&access))
    {
        abort();
    }
    return result;
}


/* EN: Compare one copied return or named field using its actual runtime kind.
 * RU: Сравнить копию результата или именованного поля с учётом фактического типа. */
static int named_comparison(const DebugConditionNode *node, const char *path, const DebugFrame *frame, int pc,
                            const DebugReturnValue *returned)
{
    int64_t integer = 0;
    double real = 0;
    int kind;
    if (returned && !strcmp(path, DVM_DEBUG_RETURN_PATH))
    {
        kind = returned->kind;
        integer = returned->number;
        real = returned->real;
    }
    else
    {
        kind = dvm_debug_watch_operand(frame, pc, path, &integer, &real);
    }
    if (!kind || (kind == 'p') != (node->kind == 'P'))
    {
        return -1;
    }
    if (kind == 'p')
    {
        return compare(node->comparison, integer != 0, 0, 0);
    }
    if (kind == 'f' || node->kind == 'R')
    {
        double actual = kind == 'f' ? real : (double)integer;
        double expected = node->kind == 'R' ? node->value.real : (double)node->value.integer;
        return compare(node->comparison, actual == expected, actual < expected, actual > expected);
    }
    int64_t expected = node->value.integer;
    return compare(node->comparison, integer == expected, integer < expected, integer > expected);
}


/* EN: Apply Boolean short-circuiting before touching a branch's VM operands.
 * RU: Применить сокращённое логическое вычисление до чтения операндов ветви. */
static int evaluate(const DebugCondition *condition, unsigned index, const DebugFrame *frame, int pc,
                    const DebugReturnValue *returned)
{
    const DebugConditionNode *node = condition->nodes + index;
    if (node->kind != '&' && node->kind != '|' && node->kind != '!')
    {
        if (strchr("WRP", node->kind))
        {
            return named_comparison(node, condition->paths + node->offset, frame, pc, returned);
        }
        return comparison(node, frame->data, frame->type);
    }
    int left = evaluate(condition, node->left, frame, pc, returned);
    if (left < 0 || (node->kind == '&' && !left) || (node->kind == '|' && left))
    {
        return left;
    }
    if (node->kind == '!')
    {
        return !left;
    }
    return evaluate(condition, node->right, frame, pc, returned);
}


/* EN/RU: See condition.h. / См. condition.h. */
int dvm_debug_match_condition(const DebugCondition *condition, const REG *registers, int instructions,
                              int pc, const DebugReturnValue *returned)
{
    if (!condition->count)
    {
        return 1;
    }
    Type *type = dvm_debug_frame_type(registers->FP);
    if (condition->instructions != instructions || !type)
    {
        return -1;
    }
    DebugFrame frame = {registers->FP, type, registers->M, registers->PC};
    return evaluate(condition, 0, &frame, pc, returned);
}
