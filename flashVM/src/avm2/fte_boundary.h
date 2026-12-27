/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-thread TextBlock navigation over valid line snapshots.
 * RU: Навигация TextBlock по действительным снимкам строк в потоке владельца.
 */
#ifndef FVM_AVM2_FTE_BOUNDARY_H
#define FVM_AVM2_FTE_BOUNDARY_H
#include "flashvm/value.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Strict directional boundary search. RU: Строгий направленный поиск. */
typedef enum FVM_FTEBoundaryKind
{
    FVM_FTE_NEXT_ATOM,      /* Next shaped atom edge / Следующий край атома. */
    FVM_FTE_PREVIOUS_ATOM,  /* Previous shaped atom edge / Предыдущий край атома. */
    FVM_FTE_NEXT_WORD,      /* Next Unicode word boundary / Следующая граница слова. */
    FVM_FTE_PREVIOUS_WORD   /* Previous Unicode word boundary / Предыдущая граница слова. */
} FVM_FTEBoundaryKind;


/* [GC:] EN: Borrow local rooted TextBlock in its owner thread. index is a UTF-16
 * position from 0 through content length. Strictly search a contiguous valid
 * composed prefix, including line edges for hard separators. Word searches
 * classify the entire leaf or homogeneous group, not individual wrapped lines. FVM_OK writes the
 * nearest boundary or -1 at the exhausted endpoint. INVALID_ARGUMENT rejects
 * range/receiver/kind; NOT_FOUND means missing/invalid layout coverage.
 * UNSUPPORTED rejects other profiles; failures leave out unchanged.
 * RU: Заимствовать локальный удерживаемый TextBlock в потоке владельца.
 * index — позиция UTF-16 от нуля до длины текста. Искать строго в непрерывном
 * действительном префиксе, включая края строк для разделителей. Границы слов
 * классифицируются по всему листу/однородной группе, а не по перенесённым строкам.
 * FVM_OK записывает ближайшую границу или -1 на исчерпанном конце.
 * INVALID_ARGUMENT — неверный диапазон/объект/вид; NOT_FOUND — нет действительной
 * раскладки. UNSUPPORTED — иной профиль; out неизменен при ошибке. */
FVM_Result fvm_fte_block_boundary(FVM_Context *context, FVM_Object *block,
    long index, FVM_FTEBoundaryKind kind, long *out);

#ifdef __cplusplus
}
#endif
#endif
