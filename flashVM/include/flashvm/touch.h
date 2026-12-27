/* Copyright (c) 2026 bhgv
 * EN: Explicit host contact samples, independent of primary mouse emulation.
 * RU: Явные отсчёты контактов хоста отдельно от эмуляции основной мыши.
 */
#ifndef FLASHVM_TOUCH_H
#define FLASHVM_TOUCH_H
#include "flashvm.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum FVM_TouchPhase
{
    FVM_TOUCH_EVENT_BEGIN = 1,
    FVM_TOUCH_EVENT_MOVE = 2,
    FVM_TOUCH_EVENT_END = 3,
    FVM_TOUCH_EVENT_TAP = 4
} FVM_TouchPhase;

/* EN: One host sample. Coordinates are finite stage pixels. Contact size is
 * nonnegative and pressure is in [0,1]; NaN denotes an unavailable sensor.
 * The signed ID is limited to the AS3 int range. primary is exactly 0 or 1.
 * RU: Один отсчёт хоста. Координаты — конечные пиксели сцены. Размер контакта
 * неотрицательный, давление в [0,1]; NaN — датчик недоступен. Знаковый ID
 * ограничен диапазоном int AS3. primary равен 0 или 1. */
typedef struct FVM_TouchSample
{
    unsigned long struct_size;
    long point_id;
    int primary;
    double stage_x, stage_y;
    double size_x, size_y;
    double pressure;
} FVM_TouchSample;

/* EN: Synchronously hit-test and dispatch one TouchEvent on the owning thread.
 * Requires an active AVM2 SWF 10 stage with API profile 10.1 selected.
 * The host supplies contact IDs and their phase sequence; this API does not
 * synthesize mouse events, maintain a device contact table, infer a tap or
 * change primary pointer position/focus. The sample is borrowed for this call.
 * Invalid samples/recursive delivery fail before executing any guest code.
 * RU: Синхронно выбрать цель и доставить TouchEvent в потоке владельца.
 * Требуется активная сцена AVM2 SWF 10 с выбранным профилем API 10.1.
 * ID контактов и последовательность фаз задаёт хост. API не создаёт мышиных
 * событий, таблицы контактов устройства или автоматических tap и не меняет
 * позицию основной мыши/фокус. Отсчёт заимствуется на время вызова.
 * Некорректный отсчёт/рекурсивный вызов отклоняется до исполнения скрипта. */
FVM_API FVM_Result fvm_input_dispatch_touch(FVM_Context *context, FVM_TouchPhase phase,
                                           const FVM_TouchSample *sample);

/* EN: Requested script input policy. The backend decides how to map device
 * input; explicit fvm_input_dispatch_touch remains a low-level injection API.
 * RU: Запрошенная скриптом политика. Преобразование событий устройства
 * выполняет backend; fvm_input_dispatch_touch остаётся явным низкоуровневым API. */
typedef enum FVM_MultitouchMode
{
    FVM_MULTITOUCH_MODE_NONE = 0,        /* EN: No requested multitouch delivery. RU: Не запрашивать касания. */
    FVM_MULTITOUCH_MODE_GESTURE = 1,     /* EN: Recognized gestures. RU: Распознанные жесты. */
    FVM_MULTITOUCH_MODE_TOUCH_POINT = 2  /* EN: Individual contacts. RU: Отдельные контакты. */
} FVM_MultitouchMode;

/* EN: Set/read the maximum concurrent contacts reported by this host.
 * Zero means no declared touch hardware. Range: 0..2147483647.
 * This is a capability declaration, not a sensor query or contact-table limit.
 * RU: Задать/прочитать число одновременных контактов по данным хоста.
 * Ноль — оборудование не заявлено. Диапазон: 0..2147483647.
 * Это декларация возможностей, не опрос датчика или предел таблицы контактов. */
FVM_API FVM_Result fvm_input_set_max_touch_points(FVM_Context *context, unsigned long count);
FVM_API FVM_Result fvm_input_get_max_touch_points(FVM_Context *context, unsigned long *count);

/* EN: Set/read the per-context request shared with AS3 Multitouch.inputMode.
 * Initial mode is GESTURE. Invalid requests preserve the previous setting.
 * Owner thread only; no automatic device changes, events or mouse synthesis.
 * RU: Задать/прочитать запрос контекста, общий с AS3 Multitouch.inputMode.
 * Начальный режим GESTURE. Ошибочный запрос сохраняет прежний выбор.
 * Поток владельца; без автоматической настройки устройства или синтеза событий. */
FVM_API FVM_Result fvm_input_set_multitouch_mode(FVM_Context *context, FVM_MultitouchMode mode);
FVM_API FVM_Result fvm_input_get_multitouch_mode(FVM_Context *context, FVM_MultitouchMode *mode);
#ifdef __cplusplus
}
#endif
#endif
