/* Copyright (c) 2026 bhgv
 * EN: Expose fixed local crash report slots to the paired desktop.
 * RU: Предоставлять парной IDE фиксированные локальные файлы отчётов.
 */
#ifndef FVM_PLAYER_CRASH_REPORTS_H
#define FVM_PLAYER_CRASH_REPORTS_H /* Private player UI interface. */
#include "flashvm/flashvm.h"


/* EN: Install report access on host input in context when launcher storage
 * is configured. host is rooted by the caller. Return a VM status.
 * RU: Установить доступ к отчётам на host ввода в context при настроенном
 * хранилище. host удерживает вызывающий. Вернуть код VM. */
FVM_Result fvm_player_crash_reports_install(FVM_Context *context, FVM_Object *host);


/* EN: Read a fixed state slot into bytes with limit bytes available.
 * RU: Прочитать фиксированный файл отчёта в bytes ёмкостью limit байт. */
size_t fvm_player_read_report_slot(const char *slot, char *bytes, size_t limit);


/* EN: Save a source-resolved copy after the launcher reaps engine with pid.
 * image is the executable selected by that launcher. Return CLI status.
 * RU: Сохранить отчёт с исходниками после выхода engine с pid. image — его
 * исполняемый файл от лаунчера. Вернуть код завершения программы. */
int fvm_player_symbolize_crash(const char *engine, const char *pid, const char *image);

#endif
