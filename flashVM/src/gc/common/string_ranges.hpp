/* Copyright (c) 2026 bhgv
 * [GC:] EN: Detached string ownership metadata for the tracing worker.
 * RU: Отдельные сведения о владении строками для потока обхода.
 */
#ifndef FVM_GC_STRING_RANGES_HPP
#define FVM_GC_STRING_RANGES_HPP
#include "../../details/vector.hpp"


/* [GC:] EN: Unsigned distance from the first allocation in this snapshot.
 * No range can cross that origin because the buffers do not overlap.
 * RU: Беззнаковое смещение от первого буфера снимка. Непересекающиеся
 * диапазоны не могут пересечь начало отсчёта. */
struct FVM_StringGCRange
{
    size_t offset; /* [GC:] Relative start, without the owner's base address. */
    size_t length; /* [GC:] Payload bytes before the trailing NUL. */
    size_t index;  /* [GC:] Stable ordinal until owner compaction. */
};

typedef fvm_detail::vector<FVM_StringGCRange> FVM_StringGCRanges;


/* [GC:] EN: Sort only detached numeric records, without consulting the VM.
 * RU: Упорядочить только отдельные числовые записи без обращения к ВМ. */
void fvm_gc_sort_ranges(FVM_StringGCRanges &ranges);
#endif
