/* Copyright (c) 2026 bhgv
 * EN: Private SQLite state for the trusted DesktopIDE host.
 * RU: Закрытое состояние SQLite хоста DesktopIDE. */
#ifndef FVM_PLAYER_HELP_HISTORY_H
#define FVM_PLAYER_HELP_HISTORY_H

#include "flashvm/value.h"

typedef struct FVM_HelpHistory
{
    struct sqlite3 *database; /* Owner-thread SQLite handle, NULL before the first search. */
    int attempted;           /* Suppresses repeated opens after an unavailable store. */
} FVM_HelpHistory;


/* EN: Attach narrow history commands to input. The view owns store until teardown.
 * RU: Подключить команды истории к input. Представление владеет store до завершения. */
FVM_Result fvm_help_history_install(FVM_Context *context, FVM_Object *input, FVM_HelpHistory *store);


/* EN: Close the optional database after movie callbacks have retired.
 * RU: Закрыть базу после завершения обратных вызовов ролика. */
void fvm_help_history_close(FVM_HelpHistory *store);

#endif
