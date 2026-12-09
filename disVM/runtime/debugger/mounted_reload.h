/* Copyright (c) 2026 bhgv
 * EN: Native replacement of a launch root, with optional Styx environment.
 * RU: Нативная замена корня запуска с необязательным окружением Styx.
 */
#ifndef DVM_DEBUG_MOUNTED_RELOAD_H
#define DVM_DEBUG_MOUNTED_RELOAD_H
#include <stdint.h>
struct DVM_LaunchHandoff;


/* EN: Retain the live startup namespace and handler. Call before VM owners start.
 * RU: Удержать действующее стартовое пространство имён и привязку до запуска владельцев VM. */
int dvm_debug_mounted_prepare(const struct DVM_LaunchHandoff *launch);


/* EN: Dispose the retained startup template after the supervisor joins, or on startup failure.
 * RU: Освободить шаблон после join супервизора либо после отказа при запуске. */
void dvm_debug_mounted_dispose(void);


/* EN: Launch the checked image at entry and retire the old root's resident group.
 * RU: Остановить проверенный образ на входе и завершить группу задач прежнего корня. */
int dvm_debug_replace_root(const char *path, uint32_t fingerprint, int previous, const char *previous_path);
#endif
