/* Copyright (c) 2026 bhgv
 * EN: Owner-local game controller snapshots, independent of OS window and input SDKs.
 * RU: Снимки игровых контроллеров контекста, независимо от оконных и input SDK.
 */
#ifndef FLASHVM_GAME_INPUT_H
#define FLASHVM_GAME_INPUT_H /* Public C89 ABI guard / Защита ABI C89. */
#include "flashvm.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GAME_INPUT_MAX_DEVICES 16U /* Concurrent devices / Одновременные устройства. */
#define FVM_GAME_INPUT_MAX_CONTROLS 64U /* Controls per device / Контролы устройства. */
#define FVM_GAME_INPUT_ID_BYTES 64U /* UTF-8 bytes incl. NUL / Байты UTF-8 с NUL. */
#define FVM_GAME_INPUT_NAME_BYTES 128U /* UTF-8 bytes incl. NUL / Байты UTF-8 с NUL. */
#define FVM_GAME_INPUT_MAX_CACHE_BYTES 32000U /* Per-device cached sample bytes / Байты кэша устройства. */
#define FVM_GAME_INPUT_MAX_INTERVAL_MS 0x7fffffffUL /* AS3 int milliseconds / int мс AS3. */
#define FVM_GAME_INPUT_MAX_HANDLE 0x7fffffffUL /* Never recycled in one context / Без повторного использования. */

typedef unsigned long FVM_GameInputHandle; /* Context-local connection token, nonzero / Маркер подключения. */


/* EN: Copied device metadata; enumeration indices may move on detach.
 * RU: Копия метаданных; индексы перечисления могут меняться при отключении. */
typedef struct FVM_GameInputDeviceInfo
{
    size_t struct_size; /* Caller sets sizeof / Вызывающий задаёт sizeof. */
    FVM_GameInputHandle handle; /* Stable for this connection / Стабилен для подключения. */
    char id[FVM_GAME_INPUT_ID_BYTES]; /* Nonempty unique live ID / Уникальное непустое ID. */
    char name[FVM_GAME_INPUT_NAME_BYTES]; /* Display name, may be empty / Имя, может быть пустым. */
    unsigned int control_count; /* Number of controls / Число контролов. */
} FVM_GameInputDeviceInfo;


/* EN: One copied control descriptor and last accepted sample value.
 * RU: Копия описания контрола и его последнего принятого значения. */
typedef struct FVM_GameInputControlInfo
{
    size_t struct_size; /* Caller sets sizeof / Вызывающий задаёт sizeof. */
    char id[FVM_GAME_INPUT_ID_BYTES]; /* Unique nonempty UTF-8 within device / Уникальное ID. */
    double minimum; /* Inclusive finite lower bound / Конечный нижний предел. */
    double maximum; /* Inclusive finite upper bound / Конечный верхний предел. */
    double value; /* Finite value within bounds / Конечное значение в пределах. */
} FVM_GameInputControlInfo;


/* EN: Declare host support (0/1). Initially false; setting false detaches all
 * devices without invoking script. Handles remain retired; enabling may allocate.
 * RU: Объявить возможности хоста (0/1). Изначально false; false отключает все
 * устройства без вызова скрипта. Маркеры не переиспользуются; true может выделять память. */
FVM_API FVM_Result fvm_game_input_set_available(FVM_Context *context, int available);


/* EN: Copy current support and connected count, even when unsupported.
 * RU: Скопировать доступность и число подключений, даже при отсутствии поддержки. */
FVM_API FVM_Result fvm_game_input_status(FVM_Context *context, int *available, unsigned int *count);


/* EN: Copy NUL-terminated UTF-8 id/name and count control records; no pointers
 * retained. Duplicate ID, control IDs, malformed/range errors are rejected.
 * Unsupported host returns UNSUPPORTED; full registry returns OUT_OF_MEMORY.
 * Output handle is written only on success. A zero-control device is permitted.
 * RU: Копировать строки id/name UTF-8 и count контролов; указатели не сохраняются.
 * Повтор ID, неверные записи и значения отклоняются. Нет хоста — UNSUPPORTED,
 * заполненный реестр — OUT_OF_MEMORY. Маркер только при успехе. Допустимо 0 контролов. */
FVM_API FVM_Result fvm_game_input_attach(FVM_Context *context, const char *id, const char *name,
    unsigned int count, const FVM_GameInputControlInfo *controls, FVM_GameInputHandle *handle);


/* EN: Remove exactly this connection; unknown/retired handle is NOT_FOUND.
 * RU: Удалить именно это подключение; неизвестный/устаревший маркер — NOT_FOUND. */
FVM_API FVM_Result fvm_game_input_detach(FVM_Context *context, FVM_GameInputHandle handle);


/* EN: Mark one connected device usable/unusable (1/0), without detaching it.
 * The initial state is usable; a change cancels pending control events.
 * Unusable devices reject publication but keep metadata and last sample.
 * RU: Отметить подключённое устройство доступным/недоступным (1/0) без
 * отключения. Изначально доступно; переход отменяет ожидающие события
 * контролов. Недоступные устройства отклоняют публикацию, хранят описания. */
FVM_API FVM_Result fvm_game_input_set_usable(FVM_Context *context, FVM_GameInputHandle handle, int usable);


/* EN: Read current usability (1/0) for a live token; errors preserve output.
 * RU: Прочитать доступность (1/0) живого маркера; ошибки не меняют выход. */
FVM_API FVM_Result fvm_game_input_get_usable(FVM_Context *context, FVM_GameInputHandle handle, int *out);


/* EN: Copy device by zero-based current enumeration index. Caller sets struct_size.
 * Invalid arguments or missing index preserve output.
 * RU: Копировать устройство по текущему индексу с нуля. Задать struct_size.
 * При ошибке или отсутствии индекса выход не меняется. */
FVM_API FVM_Result fvm_game_input_device_at(FVM_Context *context, unsigned int index, FVM_GameInputDeviceInfo *out);


/* EN: Copy device by connection token, independent of index rearrangement.
 * RU: Копировать устройство по маркеру подключения, независимо от сдвига индексов. */
FVM_API FVM_Result fvm_game_input_device_info(FVM_Context *context, FVM_GameInputHandle handle, FVM_GameInputDeviceInfo *out);


/* EN: Copy metadata and last value for one control, zero-based within connection.
 * RU: Копировать метаданные и последнее значение контрола по индексу с нуля. */
FVM_API FVM_Result fvm_game_input_control_at(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int index, FVM_GameInputControlInfo *out);


/* EN: Publish a complete snapshot in descriptor order. All values are checked
 * before writing any; count must match, even for zero controls. Unusable devices
 * return UNSUPPORTED. This is an already sampled publication (not rate limited).
 * Use offer for VM-scheduled raw values. No script runs.
 * RU: Опубликовать полный снимок в порядке описаний. Все значения проверяются
 * до записи; count должен совпасть, включая ноль. Недоступное устройство —
 * UNSUPPORTED. Это готовая выборка (без ограничения частоты). Для сырого
 * значения с расписанием VM использовать offer. Скрипт не выполняется. */
FVM_API FVM_Result fvm_game_input_publish(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int count, const double *values);

/* EN: Read effective guest enabled (1/0) and requested interval in ms.
 * Zero means frame sampling. A disconnected token is NOT_FOUND.
 * Outputs are required and unchanged on error.
 * RU: Прочитать действующий enabled гостя (1/0) и интервал в мс.
 * Ноль — выборка по кадру. Отключённый маркер — NOT_FOUND.
 * Оба выхода обязательны и не меняются при ошибке. */
FVM_API FVM_Result fvm_game_input_get_sampling(FVM_Context *context, FVM_GameInputHandle handle,
    int *enabled, unsigned long *interval);


/* EN: Offer one complete raw snapshot at a nondecreasing monotonic host time
 * (milliseconds). Requires effective enabled. Interval zero retains the latest
 * offer until the next real frame; positive intervals accept the first offer
 * and at most one every interval ms. No callbacks; no synthetic catch-up samples.
 * RU: Предложить полный сырой снимок с неубывающим монотонным временем хоста
 * (мс). Требует действующего enabled. При нуле хранится последнее предложение
 * до реального кадра; положительный интервал принимает первое предложение
 * и не чаще одного за интервал мс. Без callback и вымышленных выборок. */
FVM_API FVM_Result fvm_game_input_offer(FVM_Context *context, FVM_GameInputHandle handle,
    double milliseconds, unsigned int count, const double *values);


/* EN: All calls are owner-thread only, outside collector/teardown; this API
 * opens no OS devices. Host is responsible for input permission and sampling.
 * RU: Все вызовы только в потоке владельца вне GC/удаления; OS устройства
 * не открываются. Хост отвечает за разрешения и выборку. */
#ifdef __cplusplus
}
#endif
#endif
