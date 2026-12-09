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

#endif
