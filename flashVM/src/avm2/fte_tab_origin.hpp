/* Copyright (c) 2026 bhgv
 * EN: Convert FTE tab-grid origin to line-local START positions.
 * RU: Преобразовать начало сетки FTE в локальные позиции START строки.
 */
#ifndef FVM_AVM2_FTE_TAB_ORIGIN_HPP
#define FVM_AVM2_FTE_TAB_ORIGIN_HPP
#include "flashvm/text_layout.h"
#include "../capi/text_layout_tab_alignment.h"
#include "../capi/text_layout_constants.h"
#include <cmath>

namespace fvm_avm2
{


/* EN: Normalize count validated strictly sorted global START positions to
 * local line coordinates (line origin = grid origin + offset). Discard stops
 * at or behind origin; if none remain, synthesize the first repeating stop.
 * A normalized stop beyond the admitted extent cannot be represented and is
 * rejected. Borrow input for the call, write up to FVM_TEXT_LAYOUT_MAX_TAB_STOPS
 * to local and set local_count only on success. If supplied, alignments and local_alignments
 * are parallel input/output arrays; newly synthesized stops are START.
 * No allocation or guest calls.
 * RU: Преобразовать count проверенных строго возрастающих глобальных позиций
 * START в координаты строки (начало строки = начало сетки + offset).
 * Убрать позиции в начале или за ним; если не осталось, создать первую
 * периодическую. Позиция за допустимым пределом отклоняется. Заимствовать
 * input на вызов, записать до FVM_TEXT_LAYOUT_MAX_TAB_STOPS в local,
 * local_count — только при успехе. alignments и local_alignments, если заданы,
 * параллельные вход/выход; созданные позиции — START. Без выделений и гостевых вызовов. */
inline FVM_Result fte_local_tab_grid(const double *input, size_t count,
    double offset, double period, double *local, size_t &local_count,
    const FVM_TextTabAlignment *alignments = 0, FVM_TextTabAlignment *local_alignments = 0)
{
    size_t written = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const double position = input[i] - offset;
        if (position <= 0)
        {
            continue;
        }
        if (!(position <= FVM_TEXT_LAYOUT_MAX_EXTENT))
        {
            return FVM_UNSUPPORTED;
        }
        if (local_alignments)
        {
            local_alignments[written] = alignments[i];
        }
        local[written++] = position;
    }
    if (!written)
    {
        const double origin = count ? input[count - 1] : 0;
        double ordinal = std::floor((offset - origin) / period) + 1;
        if (ordinal < 1)
        {
            ordinal = 1;
        }
        const double first = origin + ordinal * period - offset;
        if (!(first > 0 && first <= FVM_TEXT_LAYOUT_MAX_EXTENT))
        {
            return FVM_UNSUPPORTED;
        }
        if (local_alignments)
        {
            const FVM_TextTabAlignment implicit = {FVM_TEXT_TAB_START, 0, 0};
            local_alignments[written] = implicit;
        }
        local[written++] = first;
    }
    local_count = written;
    return FVM_OK;
}
}
#endif
