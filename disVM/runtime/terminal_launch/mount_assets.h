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

/* EN: Mount the stock desktop entry's sibling package or image. Other entries
 * return success unchanged. Borrow group and entry throughout startup I/O.
 * RU: Смонтировать пакет или образ рядом со штатным входом IDE. Для других
 * входов вернуть успех. Аргументы заимствованы на время ввода-вывода запуска. */
int dvm_terminal_mount_companion_assets(DVM_Namespace *group, const char *entry);
#endif
