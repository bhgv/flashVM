/* Copyright (c) 2026 bhgv
 * EN: Expose fixed local crash report slots to the paired desktop.
 * RU: Предоставлять парной IDE фиксированные локальные файлы отчётов.
 */
#ifndef FVM_PLAYER_CRASH_REPORTS_H
#define FVM_PLAYER_CRASH_REPORTS_H /* Private player UI interface. */
#include "flashvm/flashvm.h"


/* EN: Install report access on rooted host input when storage is configured.
 * A nonzero terminal flag also installs the AS3 endpoint without storage,
 * where readCrashReport returns null. Return the VM status.
 * RU: Установить доступ на удерживаемом объекте host при настроенном хранилище.
 * При ненулевом terminal установить функции AS3 и без хранилища. Тогда
 * readCrashReport вернёт null. Вернуть код VM. */
FVM_Result fvm_player_crash_reports_install(FVM_Context *context, FVM_Object *host, int terminal);


/* EN: Watch report publication until stop. A negative revision means OS watch unavailable.
 * RU: Следить за публикацией отчётов до stop. Отрицательная ревизия — нет наблюдателя ОС. */
void fvm_player_crash_watch_start(void (*notify)(void *), void *state);
void fvm_player_crash_watch_stop(void);
double fvm_player_crash_watch_revision(void);


/* EN: Read a fixed state slot into bytes with limit bytes available.
 * RU: Прочитать фиксированный файл отчёта в bytes ёмкостью limit байт. */
size_t fvm_player_read_report_slot(const char *slot, char *bytes, size_t limit);


/* EN: Save a source-resolved copy after the launcher reaps engine with pid.
 * image is the executable selected by that launcher. Return CLI status.
 * RU: Сохранить отчёт с исходниками после выхода engine с pid. image — его
 * исполняемый файл от лаунчера. Вернуть код завершения программы. */
int fvm_player_symbolize_crash(const char *engine, const char *pid, const char *image);

#endif
