/* Copyright (c) 2026 bhgv
 * EN: Project an attached Styx tree into ordinary FlashVM files.
 * RU: Подключение дерева Styx к обычным файлам FlashVM.
 */
#ifndef FLASHVM_STYXRPC_FILESYSTEM_H
#define FLASHVM_STYXRPC_FILESYSTEM_H
#include "filesystem.h"

#ifdef __cplusplus
extern "C" {
#endif

struct StyxClient; /* Already attached Styx client selected by the host. */


/* EN: Mount session as ordinary files under path. Use / for exclusive paired mode in a fresh context.
 * Borrow session until unmount or context teardown.
 * Open fids independently retain its transport. The host can disconnect it explicitly.
 * RU: Смонтировать session как обычные файлы под path. Для парного режима укажите / в новом контексте.
 * Заимствовать session до снятия монтирования
 * или освобождения контекста. Открытые fid удерживают транспорт независимо. Хост может отключить его. */
FVM_Result fvm_styxrpc_filesystem_mount(FVM_Context *context, const char *path, struct StyxClient *session);


#ifdef __cplusplus
}
#endif
#endif
