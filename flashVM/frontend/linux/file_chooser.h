/* Copyright (c) 2026 bhgv
 * EN: Owner-loop integration for the optional native Linux FileReference chooser.
 * RU: Подключение нативного диалога FileReference Linux к циклу владельца.
 */
#ifndef FVM_LINUX_FILE_CHOOSER_H
#define FVM_LINUX_FILE_CHOOSER_H /* Private Linux playback adapter. */
#include "../common/window.h"
#include "../common/http_data.h"

typedef struct FVM_DesktopFiles FVM_DesktopFiles; /* One optional chooser owned by the active player context. */


/* EN: Attach the runtime chooser if enabled and available. On success out may be null.
 * RU: Подключить диалог при наличии и включении. Успешный результат out может быть нулевым. */
FVM_Result fvm_desktop_files_install(FVM_Context *, FVM_DesktopWindow *, FVM_DesktopTransferFetch,
                                    const FVM_DesktopHTTPPolicy *, FVM_DesktopFiles **);


/* [GC:] EN: Pump native events and deliver completed work on the VM owner, after input callbacks return.
 * RU: Обработать нативные события и доставить результат владельцу VM после обработчиков ввода. */
FVM_Result fvm_desktop_files_poll(FVM_DesktopFiles *);


/* [GC:] EN: Cancel and release the owned chooser before its window and context are destroyed.
 * RU: Отменить и освободить диалог до уничтожения окна и контекста. */
void fvm_desktop_files_close(FVM_DesktopFiles *);
#endif
