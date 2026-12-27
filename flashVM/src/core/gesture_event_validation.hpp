/* Copyright (c) 2026 bhgv
 * EN: Validate a copied host gesture uniformly on synchronous and queued entry.
 * RU: Единая проверка жеста хоста на синхронном и отложенном входах.
 */
#ifndef FVM_CORE_GESTURE_EVENT_VALIDATION_HPP
#define FVM_CORE_GESTURE_EVENT_VALIDATION_HPP
#include "flashvm/gesture_event.h"
#include <cfloat>


/* EN: Reject infinities and NaNs without platform-specific helpers.
 * RU: Отклонить бесконечность и NaN без платформенных функций. */
inline bool fvm_gesture_event_finite(double n)
{
    return n >= -DBL_MAX && n <= DBL_MAX;
}


/* EN: Validate only the meaningful sensor values and the exact record version.
 * RU: Проверить только значимые поля датчиков и точную версию записи. */
inline bool fvm_gesture_event_valid(const FVM_GestureEventSample *sample)
{
    if (!sample || sample->struct_size != sizeof(*sample) ||
        sample->phase < FVM_GESTURE_EVENT_PHASE_ALL || sample->phase > FVM_GESTURE_EVENT_PHASE_END ||
        !fvm_gesture_event_finite(sample->stage_x) || !fvm_gesture_event_finite(sample->stage_y))
    {
        return false;
    }
    switch (sample->kind)
    {
    case FVM_GESTURE_EVENT_PAN:
        return fvm_gesture_event_finite(sample->offset_x) && fvm_gesture_event_finite(sample->offset_y);
    case FVM_GESTURE_EVENT_ROTATE:
        return fvm_gesture_event_finite(sample->rotation);
    case FVM_GESTURE_EVENT_ZOOM:
        return fvm_gesture_event_finite(sample->scale_x) && sample->scale_x >= 0 &&
            fvm_gesture_event_finite(sample->scale_y) && sample->scale_y >= 0;
    case FVM_GESTURE_EVENT_SWIPE:
        return sample->phase == FVM_GESTURE_EVENT_PHASE_ALL &&
            (sample->offset_x == -1 || sample->offset_x == 0 || sample->offset_x == 1) &&
            (sample->offset_y == -1 || sample->offset_y == 0 || sample->offset_y == 1) &&
            (sample->offset_x != 0 || sample->offset_y != 0);
    case FVM_GESTURE_EVENT_TWO_FINGER_TAP:
        return sample->phase == FVM_GESTURE_EVENT_PHASE_ALL;
    case FVM_GESTURE_EVENT_PRESS_AND_TAP:
        return fvm_gesture_event_finite(sample->tap_stage_x) && fvm_gesture_event_finite(sample->tap_stage_y);
    }
    return false;
}
#endif
