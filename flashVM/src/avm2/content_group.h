/* Copyright (c) 2026 bhgv
 * [GC:] EN: Common owner-thread C90 interface for native FTE group operations.
 * RU: Общий интерфейс C90 операций групп FTE в потоке владельца.
 */
#ifndef FVM_AVM2_CONTENT_GROUP_H
#define FVM_AVM2_CONTENT_GROUP_H
#include "flashvm/value.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* [GC:] EN: Borrow a rooted group; concatenate leaves in UTF-16 order. visible
 * 0 retains markers, 1 removes them. Publish only on success. No guest calls.
 * RU: Заимствовать удерживаемую группу; соединить листья в порядке UTF-16.
 * visible 0 сохраняет маркеры, 1 удаляет. Публиковать только при успехе.
 * Без вызовов гостевого кода. */
FVM_Result fvm_fte_group_text(FVM_Context *context, FVM_Object *group, int visible, FVM_Value *out);


/* [GC:] EN: Replace [begin,end) with a snapshot of a rooted Vector.<ContentElement>
 * or null. Retain the removed elements in an independent returned Vector.
 * Caller roots group/inserted; owner thread only. INVALID_ARGUMENT for invalid
 * ownership, duplicate, cycle, type or rotation; bounds are checked separately
 * by the native member adapter. No graph changes on failure.
 * RU: Заменить [begin,end) снимком удерживаемого Vector.<ContentElement>
 * или null. Вернуть удалённые элементы в независимом Vector. Вызывающий
 * удерживает group/inserted; только поток владельца. INVALID_ARGUMENT при
 * неверном владении, повторе, цикле, типе или повороте; границы отдельно
 * проверяет адаптер метода. При ошибке дерево не меняется. */
FVM_Result fvm_fte_group_replace(FVM_Context *context, FVM_Object *group, long begin,
    long end, const FVM_Value *inserted, FVM_Value *out);


/* [GC:] EN: Resolve immediate child at counted raw UTF-16 position, including
 * markers. A bad position or receiver returns INVALID_ARGUMENT.
 * RU: Найти непосредственного ребёнка по позиции в исходном UTF-16, включая
 * маркеры. Неверная позиция или получатель дают INVALID_ARGUMENT. */
FVM_Result fvm_fte_group_at_char(FVM_Context *context, FVM_Object *group, long index, FVM_Value *out);



/* EN: Structural edit codes; split uses second as UTF-16 position.
 * RU: Коды изменения структуры; split использует second как позицию UTF-16. */
typedef enum FVM_FTEGroupEdit
{
    FVM_FTE_GROUP_NEST,    /* Group interval / Сгруппировать диапазон. */
    FVM_FTE_GROUP_UNNEST,  /* Ungroup first / Разгруппировать first. */
    FVM_FTE_GROUP_MERGE,   /* Merge interval / Слить диапазон. */
    FVM_FTE_GROUP_SPLIT    /* Split text at second / Разделить текст в second. */
} FVM_FTEGroupEdit;


/* [GC:] EN: Edit rooted group in the owner thread. NEST and MERGE take
 * [first,second), UNNEST takes first, SPLIT takes element and UTF-16 indices.
 * NOT_FOUND means a bad index/range, INVALID_ARGUMENT a bad element type.
 * Return new group, retained first text, new split text or undefined.
 * No changes on failure. No guest calls.
 * RU: Изменить удерживаемую группу в потоке владельца. NEST и MERGE принимают
 * [first,second), UNNEST принимает first, SPLIT — индексы элемента и UTF-16.
 * NOT_FOUND означает неверные границы, INVALID_ARGUMENT — неверный тип.
 * Вернуть новую группу, первый текст, новый текст или undefined.
 * При ошибке изменений нет. Без гостевых вызовов. */
FVM_Result fvm_fte_group_edit(FVM_Context *context, FVM_Object *group,
    FVM_FTEGroupEdit operation, long first, long second, FVM_Value *out);

#ifdef __cplusplus
}
#endif
#endif
