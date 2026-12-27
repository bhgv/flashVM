/* Copyright (c) 2026 bhgv
 * EN: Shared arithmetic of finite and periodic START tab stops.
 * RU: Общая арифметика конечных и периодических позиций табуляции START.
 */
#ifndef FVM_TEXT_LAYOUT_TAB_GRID_HPP
#define FVM_TEXT_LAYOUT_TAB_GRID_HPP
#include "text_layout_constants.h"
#include <cmath>
#include <cstddef>


/* EN: Select the first explicit stop strictly after pen. When a table is
 * exhausted and period is positive, continue from its last stop (or zero).
 * Stops are validated, sorted and borrowed; target unchanged on miss.
 * RU: Найти первую явную позицию строго после pen. Если таблица закончилась
 * и period положителен, продолжать от последней позиции (или нуля).
 * Таблица проверена, отсортирована и заимствована; при промахе target неизменен. */
inline bool fvm_text_next_tab(double pen, const double *stops, size_t count,
    double period, double &target)
{
    size_t i = 0;
    while (i < count && stops[i] <= pen)
    {
        ++i;
    }
    if (i < count)
    {
        target = stops[i];
        return true;
    }
    if (!(period > 0))
    {
        return false;
    }
    const double origin = count ? stops[count - 1] : 0;
    double ordinal = std::floor((pen - origin) / period) + 1;
    if (ordinal < 1)
    {
        ordinal = 1;
    }
    const double next = origin + ordinal * period;
    if (!(next > pen && next <= FVM_TEXT_LAYOUT_MAX_EXTENT))
    {
        return false;
    }
    target = next;
    return true;
}
#endif
