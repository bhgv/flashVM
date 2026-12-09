/* Copyright (c) 2026 bhgv
 * EN: Native replacement of a launch root, with optional Styx environment.
 * RU: Нативная замена корня запуска с необязательным окружением Styx.
 */
#ifndef DVM_DEBUG_MOUNTED_RELOAD_H
#define DVM_DEBUG_MOUNTED_RELOAD_H
#include <stddef.h>
#include <stdint.h>
struct DVM_LaunchHandoff;

#define DVM_DEBUG_RELOAD_BYTES (2U * 1024U * 1024U) /* Bound each uploaded image or symbol map. */

/* EN: Retain the live startup namespace and handler. Call before VM owners start.
 * RU: Удержать действующее стартовое пространство имён и привязку до запуска владельцев VM. */
int dvm_debug_mounted_prepare(const struct DVM_LaunchHandoff *launch);


/* EN: Dispose the retained startup template after the supervisor joins, or on startup failure.
 * RU: Освободить шаблон после join супервизора либо после отказа при запуске. */
void dvm_debug_mounted_dispose(void);


/* EN: Launch the checked image at entry and retire the old root's resident group.
 * RU: Остановить проверенный образ на входе и завершить группу задач прежнего корня. */
int dvm_debug_replace_root(const char *path, uint32_t fingerprint, int previous, const char *previous_path);

/* EN: Consume the owned image and symbols and replace the old root at entry.
 * RU: Принять во владение образ и символы, заменить прежний корень и остановить на входе. */
int dvm_debug_replace_bytes(const char *path, uint32_t fingerprint, int previous, const char *previous_path,
    unsigned char *image, size_t size, unsigned char *symbols, size_t symbols_size);
#endif
