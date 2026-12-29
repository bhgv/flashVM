/* Copyright (c) 2026 bhgv
 * EN: Private cleanup boundary for the context's native input registry.
 * RU: Внутренняя граница очистки нативного реестра ввода контекста.
 */
#ifndef FVM_CORE_GAME_INPUT_REGISTRY_HPP
#define FVM_CORE_GAME_INPUT_REGISTRY_HPP /* Internal declaration guard / Защита объявления. */
#include "flashvm/flashvm.h"


/* EN: Release the copied registry at context teardown; no guest edges or callbacks.
 * RU: Освободить копии при удалении контекста; без гостевых ссылок и callbacks. */
void fvm_game_input_cleanup(FVM_Context *context);
#endif
