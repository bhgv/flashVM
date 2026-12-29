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
#endif
