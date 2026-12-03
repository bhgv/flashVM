/* Copyright (c) 2026 bhgv
 * EN: Parse host volume options and apply them before the first guest.
 * RU: Разобрать параметры томов хоста и применить их до запуска гостя.
 */
#ifndef DVM_VOLUME_OPTIONS_H
#define DVM_VOLUME_OPTIONS_H
#include "vfs/namespace.h"
#include <stddef.h>

typedef struct DVM_VolumeSpec DVM_VolumeSpec; /* Private mount request. */
typedef struct DVM_VolumeOptions
{
    DVM_VolumeSpec *specs; /* Owned array, strings borrowed from argv. */
    size_t count; /* Valid requests in CLI order. */
} DVM_VolumeOptions;

int dvm_volume_option(DVM_VolumeOptions *options, int argc, char **argv);
int dvm_volume_apply(const DVM_VolumeOptions *options, DVM_Namespace *group);
void dvm_volume_options_free(DVM_VolumeOptions *options);

#endif
