/* Copyright (c) 2026 bhgv
 * EN: Checked arithmetic for native region work reservations.
 * RU: Проверяемая арифметика резервов работы машинных участков.
 */
#ifndef FLASHVM_AVM2_REGISTER_BUDGET_HPP
#define FLASHVM_AVM2_REGISTER_BUDGET_HPP

#include <cstddef>
#include <limits>

namespace fvm_avm2
{
/* EN: Add a work reservation only when the result fits the native work counter.
 * RU: Добавить резерв только если итог помещается в машинный счётчик работы. */
inline bool add_register_work(size_t &total, size_t extra)
{
    if (extra > std::numeric_limits<size_t>::max() - total)
    {
        return false;
    }
    total += extra;
    return true;
}

/* EN: Reserve work for a proven number of repeated paths.
 * RU: Зарезервировать работу на доказанное число повторов пути. */
inline bool repeat_register_work(size_t &total, size_t work, size_t repeats)
{
    return (!repeats || work <= std::numeric_limits<size_t>::max() / repeats) &&
        add_register_work(total, work * repeats);
}
}
#endif
