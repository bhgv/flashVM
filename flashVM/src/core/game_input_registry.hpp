/* Copyright (c) 2026 bhgv
 * EN: Private cleanup boundary for the context's native input registry.
 * RU: Внутренняя граница очистки нативного реестра ввода контекста.
 */
#ifndef FVM_CORE_GAME_INPUT_REGISTRY_HPP
#define FVM_CORE_GAME_INPUT_REGISTRY_HPP /* Internal declaration guard / Защита объявления. */
#include "flashvm/game_input.h"


/* EN: Release the copied registry at context teardown; no guest edges or callbacks.
 * RU: Освободить копии при удалении контекста; без гостевых ссылок и callbacks. */
void fvm_game_input_cleanup(FVM_Context *context);


/* EN: Mirror guest enable request in native timing state, reset only on transition.
 * RU: Отразить запрос enabled в состоянии времени, сброс только при переходе. */
void fvm_game_input_set_enabled(FVM_Context *context, FVM_GameInputHandle handle, bool enabled);


/* EN: Set a nonnegative guest int interval on a live effectively enabled token.
 * Reset the offer clock anchor, not accepted values or captured events.
 * RU: Задать неотрицательный int-интервал живого включённого маркера.
 * Сбросить начало расписания, но не принятые значения и события. */
FVM_Result fvm_game_input_set_interval(FVM_Context *context, FVM_GameInputHandle handle, unsigned long milliseconds);


/* EN: Discard both queued and captured control changes on an enable transition.
 * RU: Сбросить ожидающие и снятые изменения при переходе enabled. */
void fvm_game_input_clear_changes(FVM_Context *context, FVM_GameInputHandle handle);


/* EN: Move host changes into a bounded frame snapshot, returning its tokens in
 * connection order. Unattempted changes from an interrupted frame survive.
 * RU: Перенести изменения в снимок кадра, вернуть маркеры по порядку.
 * Недоставленные изменения прерванного кадра сохраняются. */
unsigned int fvm_game_input_frame_changes(FVM_Context *context, FVM_GameInputHandle *handles);


/* EN: Consume one captured change before a callback; never consume new samples.
 * RU: Учесть одно снятое изменение до callback; не трогать новые выборки. */
bool fvm_game_input_take_change(FVM_Context *context, FVM_GameInputHandle handle, unsigned int index);


/* EN: Borrow native cached full rows, oldest first modulo capacity. Owner only;
 * no calls which mutate the registry before finishing/clearing this view.
 * RU: Заимствовать полные строки кэша, от старейшей по модулю ёмкости.
 * Только владелец, без мутаций реестра до завершения/очистки. */
struct FVM_GameInputCacheView
{
    const double *values; /* Borrowed full rows / Заимствованные полные строки. */
    unsigned int width; /* Selected controls per row / Выбранные контролы в строке. */
    unsigned int capacity; /* Number of allocated rows / Ёмкость в строках. */
    unsigned int count; /* Rows presently stored / Число хранимых строк. */
    unsigned int oldest; /* Physical index of oldest row / Индекс старейшей строки. */
};


/* EN: Configure a bounded ring; copy selected descriptor indices. Existing
 * cache remains unchanged if validation or allocation fails.
 * RU: Настроить ограниченное кольцо; копировать индексы описаний.
 * Старый кэш остаётся неизменным при ошибке. */
FVM_Result fvm_game_input_cache_start(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int samples, unsigned int width, const unsigned int *indices);


/* EN: Stop storing new samples, retaining unread rows for retrieval.
 * RU: Остановить заполнение, сохранив непрочитанные строки. */
FVM_Result fvm_game_input_cache_stop(FVM_Context *context, FVM_GameInputHandle handle);


/* EN: Snapshot the native ring coordinates without allocating or clearing.
 * Empty cache succeeds with zero rows; unavailable device is UNSUPPORTED.
 * RU: Снять координаты кольца без выделения/очистки. Пустой кэш — 0 строк;
 * недоступное устройство — UNSUPPORTED. */
FVM_Result fvm_game_input_cache_view(FVM_Context *context, FVM_GameInputHandle handle, FVM_GameInputCacheView &out);


/* EN: Consume the ring after successful ByteArray publication; free if stopped.
 * RU: Очистить кольцо после успешной публикации ByteArray; освободить если остановлено. */
void fvm_game_input_cache_clear(FVM_Context *context, FVM_GameInputHandle handle);
#endif
