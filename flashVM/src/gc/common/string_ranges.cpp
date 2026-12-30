/* Copyright (c) 2026 bhgv
 * [GC:] EN: Sort and search detached string ranges without reading string bytes.
 * RU: Сортировать и искать отдельные диапазоны без чтения байтов строк.
 */
#include "string_ranges.hpp"
#include <cstdlib>


/* [GC:] Compare flat allocation addresses without subtraction overflow or pointer ordering UB. */
static int compare_string_ranges(const void *left, const void *right)
{ /* [GC:] Read only copied allocation metadata; no callbacks or string bytes are accessed. */
    size_t a = ((const FVM_StringGCRange *)left)->offset;
    size_t b = ((const FVM_StringGCRange *)right)->offset;
    return a < b ? -1 : a > b ? 1 : 0;
}


/* [GC:] EN/RU: See string_ranges.hpp. / См. string_ranges.hpp. */
void fvm_gc_sort_ranges(FVM_StringGCRanges &ranges)
{
    if (ranges.size() > 1)
    {
        std::qsort(ranges.begin(), ranges.size(), sizeof(FVM_StringGCRange), compare_string_ranges);
    }
}


/* [GC:] EN/RU: See string_ranges.hpp. / См. string_ranges.hpp. */
bool fvm_gc_mark_string_range(const FVM_StringGCRanges &ranges, size_t offset, fvm_detail::vector<unsigned char> &live)
{
    size_t low = 0, high = ranges.size();
    while (low < high)
    {
        const size_t middle = low + (high - low) / 2;
        if (ranges[middle].offset <= offset)
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }
    if (low && offset - ranges[low - 1].offset <= ranges[low - 1].length)
    {
        live[ranges[low - 1].index] = 1;
        return true;
    }
    return false;
}
