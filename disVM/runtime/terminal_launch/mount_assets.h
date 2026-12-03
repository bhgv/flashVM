/* Copyright (c) 2026 bhgv
 * EN: Install an independent read-only import base in a new mounted namespace.
 * RU: Установить независимую базу импорта только для чтения в новой VFS.
 */
#ifndef DVM_TERMINAL_MOUNT_ASSETS_H
#define DVM_TERMINAL_MOUNT_ASSETS_H
#include "../vfs/namespace.h"

/* EN: Pin an absolute package directory or archive at /ide-assets before group publication.
 * RU: Закрепить абсолютный каталог пакета или архив в /ide-assets до публикации группы. */
int dvm_terminal_mount_assets(DVM_Namespace *group, const char *package);
#endif
