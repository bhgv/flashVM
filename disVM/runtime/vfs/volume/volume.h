/* Copyright (c) 2026 bhgv
 * EN: Host-selected filesystem volumes in the DisVM namespace.
 * RU: Файловые тома хоста в пространстве имён DisVM.
 */
#ifndef DVM_VFS_VOLUME_H
#define DVM_VFS_VOLUME_H
#include "vfs/provider.h"

DVM_Provider *dvm_volume_archive(const char *file, const char **error);
DVM_Provider *dvm_volume_git(const char *repository, const char *revision, const char **error);
DVM_Provider *dvm_volume_sqlite(const char *file, int writable, const char **error);

#endif
