/* Copyright (c) 2026 bhgv
 * EN: Shared, side-effect-free validation for immediate and queued contacts.
 * RU: Общая проверка немедленных и отложенных контактов без побочных эффектов.
 */
#ifndef FVM_CORE_TOUCH_VALIDATION_HPP
#define FVM_CORE_TOUCH_VALIDATION_HPP
#include "mouse_state.hpp"
#include "flashvm/touch.h"

/* EN: NaN denotes an unavailable sensor; infinity and negative values fail.
 * RU: NaN означает отсутствие данных датчика; бесконечность и минус недопустимы. */
inline bool fvm_touch_sensor_valid(double value, double maximum)
{
    return value != value || (value >= 0 && value <= maximum);
}


/* EN: Read only a complete known-size sample, without executing guest code.
 * RU: Прочитать полный отсчёт известного размера без запуска скрипта. */
inline bool fvm_touch_sample_valid(FVM_TouchPhase phase, const FVM_TouchSample *sample)
{
    return sample && sample->struct_size == sizeof(*sample) &&
           phase >= FVM_TOUCH_EVENT_BEGIN && phase <= FVM_TOUCH_EVENT_TAP &&
           sample->point_id >= -2147483647L - 1L && sample->point_id <= 2147483647L &&
           (sample->primary == 0 || sample->primary == 1) &&
           fvm_mouse_event_valid(FVM_MOUSE_EVENT_MOVE, sample->stage_x, sample->stage_y) &&
           fvm_touch_sensor_valid(sample->size_x, DBL_MAX) &&
           fvm_touch_sensor_valid(sample->size_y, DBL_MAX) &&
           fvm_touch_sensor_valid(sample->pressure, 1);
}
#endif
