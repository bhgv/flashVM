/* Copyright (c) 2026 bhgv
 * EN: Private detached table construction, independent of the scene and GC.
 * RU: Внутреннее построение независимой таблицы, без сцены и GC.
 */
#ifndef FVM_AVM2_FTE_ATOMS_SNAPSHOT_HPP
#define FVM_AVM2_FTE_ATOMS_SNAPSHOT_HPP
#include "fte_atoms.h"
#include "flashvm/text_layout.h"
#include "../details/vector.hpp"

class FVM_ExecutionWorkScope;

struct FVM_FTEAtomTable
{
    fvm_detail::vector<FVM_FTEAtom> values; /* Owned immutable rows / Собственные неизменяемые строки. */
};


/* EN: Group actual shaped clusters in logical order, map byte positions to UTF-16 in full
 * source (offset selects the shaped suffix), and use full paragraph breaks.
 * No table is published until the line and outline have also succeeded.
 * RU: Объединить реальные кластеры в логическом порядке, сопоставить байты
 * с UTF-16 полного текста (offset — начало сформированного остатка), применить
 * границы полного абзаца. Публикация таблицы только вместе с успешным контуром. */
FVM_Result fvm_fte_snapshot_atoms(const FVM_TextLayout *layout, const FVM_TextLayoutLine &first,
    const FVM_Value &text, size_t offset, const char *language, double ascent, double descent,
    FVM_ExecutionWorkScope &work, FVM_FTEAtomTable &table, bool bidi);
#endif
