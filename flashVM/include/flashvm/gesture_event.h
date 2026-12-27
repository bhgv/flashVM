/* Copyright (c) 2026 bhgv
 * EN: Explicit host-created AVM2 gesture input, separate from the legacy mouse mapper.
 * RU: Явные жесты AVM2 от хоста, отдельно от старого преобразователя мыши.
 */
#ifndef FLASHVM_GESTURE_EVENT_H
#define FLASHVM_GESTURE_EVENT_H
#include "flashvm.h"
#ifdef __cplusplus
extern "C" {
#endif

/* EN: Each kind is also an independent capability bit.
 * RU: Каждый вид является отдельным битом возможностей. */
typedef enum FVM_GestureEventKind
{
    FVM_GESTURE_EVENT_PAN = 1,
    FVM_GESTURE_EVENT_ROTATE = 2,
    FVM_GESTURE_EVENT_ZOOM = 4,
    FVM_GESTURE_EVENT_SWIPE = 8,
    FVM_GESTURE_EVENT_TWO_FINGER_TAP = 16,
    FVM_GESTURE_EVENT_PRESS_AND_TAP = 32
} FVM_GestureEventKind;

#define FVM_GESTURE_EVENT_MASK_ALL 63UL /* EN: Six known bits. RU: Шесть известных битов. */

typedef enum FVM_GestureEventPhase
{
    FVM_GESTURE_EVENT_PHASE_ALL = 0,
    FVM_GESTURE_EVENT_PHASE_BEGIN = 1,
    FVM_GESTURE_EVENT_PHASE_UPDATE = 2,
    FVM_GESTURE_EVENT_PHASE_END = 3
} FVM_GestureEventPhase;


/* EN: Initialize the entire record and set struct_size before sending.
 * RU: Инициализировать всю запись и установить struct_size перед отправкой. */
typedef struct FVM_GestureEventSample
{
    unsigned long struct_size;       /* EN: sizeof sample. RU: Размер записи. */
    FVM_GestureEventKind kind; /* EN: One kind, not a bitmask. RU: Один вид, не маска. */
    FVM_GestureEventPhase phase; /* EN: Host-recognized phase. RU: Фаза от хоста. */
    double stage_x, stage_y;  /* EN: Gesture anchor in stage pixels. RU: Точка в пикселях сцены. */
    double scale_x, scale_y;  /* EN: Zoom factors only. RU: Только масштаб zoom. */
    double rotation;         /* EN: Rotate degrees only. RU: Только угол rotate. */
    double offset_x, offset_y; /* EN: Pan translation or swipe direction. RU: Сдвиг pan или направление swipe. */
    double tap_stage_x, tap_stage_y; /* EN: Press-and-tap second point. RU: Вторая точка press-and-tap. */
} FVM_GestureEventSample;


/* EN: Dispatch one already-recognized sample in the owner thread. Requires
 * active FP10.1/SWF10+ AVM2. No pointer changes or implicit mouse events.
 * Coordinates are hit-tested; the pan and swipe offset fields are the normalized
 * AS3 event values supplied by the backend (swipe uses -1/0/1 on each axis).
 * Only the fields relevant to kind are used. The current keyboard state is taken
 * at delivery; unknown platform-specific modifiers stay false.
 * RU: Доставить распознанный отсчёт в потоке владельца. Требуется активный
 * AVM2 FP10.1/SWF10+. Не менять мышь и не синтезировать события мыши.
 * По координатам выбирается цель; поля pan/swipe — нормализованные значения
 * события AS3 от backend (swipe использует -1/0/1 по каждой оси).
 * Используются только поля соответствующего вида. Клавиатурные модификаторы
 * берутся при доставке; неизвестные платформенные модификаторы остаются false. */
FVM_API FVM_Result fvm_input_dispatch_gesture_event(FVM_Context *context,
                                                    const FVM_GestureEventSample *sample);


/* EN: Report only the capabilities declared by the host; default mask is zero.
 * Declarations affect Multitouch.supportedGestures, not explicit injection.
 * RU: Сообщать только заявленные хостом возможности; начальная маска ноль.
 * Декларация влияет на Multitouch.supportedGestures, не на явную доставку. */
FVM_API FVM_Result fvm_input_set_gesture_event_mask(FVM_Context *context, unsigned long mask);
FVM_API FVM_Result fvm_input_get_gesture_event_mask(FVM_Context *context, unsigned long *mask);

#ifdef __cplusplus
}
#endif
#endif
