/* Copyright (c) 2026 bhgv
 * [GC:] EN: Internal C90 entry points for FTE root ownership and logical indices.
 * RU: Внутренние входы C90 для владения корнем FTE и логических индексов.
 */
#ifndef FVM_AVM2_FTE_BLOCK_H
#define FVM_AVM2_FTE_BLOCK_H
#include "flashvm/value.h"

#ifdef __cplusplus
extern "C" {
#endif

/* [GC:] EN: On the owner thread, borrow rooted block and candidate content.
 * Reject foreign/occupied nodes without changing either graph. Null detaches.
 * RU: В потоке владельца заимствовать удерживаемый блок и новое содержимое.
 * Отклонить чужие/занятые узлы без изменения деревьев. Null отсоединяет. */
FVM_Result fvm_fte_block_content(FVM_Context *context, FVM_Object *block,
    const FVM_Value *content);

/* [GC:] EN: Borrow rooted node, return owning block and counted UTF-16 start
 * including inline markers. Detached means null/-1; outputs unchanged on error.
 * RU: Заимствовать удерживаемый узел, вернуть блок и начало в единицах UTF-16
 * с маркерами графики. Для свободного узла null/-1; при ошибке выходы неизменны. */
FVM_Result fvm_fte_content_location(FVM_Context *context, FVM_Object *node,
    FVM_Value *block, long *index);

#ifdef __cplusplus
}
#endif
#endif
