/* Copyright (c) 2026 bhgv
 * EN: Translate explicit host CLI options into native DisVM namespace mounts.
 * RU: Преобразовать явные параметры хоста в монтирование в пространстве имён DisVM.
 */
#include "options.h"
#include "volume.h"
#include "vfs/resource.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum VolumeKind
{
    VolumeArchive,
    VolumeGit,
    VolumeSqlite,
    VolumeSqliteReadOnly
} VolumeKind;

struct DVM_VolumeSpec
{
    VolumeKind kind; /* Backend selected in argv. */
    const char *source; /* Host path, borrowed through the startup call. */
    const char *revision; /* Optional Git tree selector, borrowed. */
    const char *target; /* Absolute virtual destination, borrowed. */
};


/* EN: Consume one mount option, return zero for another option or -1 on invalid input.
 * RU: Принять один параметр тома, вернуть ноль для другого параметра или -1 при ошибке. */
int dvm_volume_option(DVM_VolumeOptions *options, int argc, char **argv)
{
    static const char *const names[] = {"--mount-archive", "--mount-git", "--mount-sqlite", "--mount-sqlite-ro"};
    size_t kind = 0;
    while (kind < sizeof(names) / sizeof(*names) && strcmp(argv[0], names[kind]))
    {
        kind++;
    }
    if (kind == sizeof(names) / sizeof(*names))
    {
        return 0;
    }
    int git = kind == VolumeGit;
    int words = 3 + git;
    if (argc < words || !*argv[1] || (git && !*argv[2]) || argv[words - 1][0] != '/')
    {
        fprintf(stderr, "disvm: %s requires %s /MOUNTPOINT\n", argv[0], git ? "REPOSITORY REVISION" : "FILE");
        return -1;
    }
    if (options->count >= SIZE_MAX / sizeof(*options->specs))
    {
        fprintf(stderr, "disvm: volume option count overflow\n");
        return -1;
    }
    DVM_VolumeSpec *specs = realloc(options->specs, (options->count + 1) * sizeof(*specs));
    if (!specs)
    {
        fprintf(stderr, "disvm: cannot allocate volume options\n");
        return -1;
    }
    options->specs = specs;
    specs[options->count++] = (DVM_VolumeSpec){(VolumeKind)kind, argv[1], git ? argv[2] : NULL, argv[words - 1]};
    return words;
}


/* EN: Construct one owned backend for a borrowed parsed request.
 * RU: Создать принадлежащий вызывающему backend из заимствованного запроса. */
static DVM_Provider *make_volume(const DVM_VolumeSpec *spec, const char **error)
{
    switch (spec->kind)
    {
        case VolumeArchive:
            return dvm_volume_archive(spec->source, error);
        case VolumeGit:
            return dvm_volume_git(spec->source, spec->revision, error);
        case VolumeSqlite:
        case VolumeSqliteReadOnly:
            return dvm_volume_sqlite(spec->source, spec->kind == VolumeSqlite, error);
    }
    return NULL;
}


/* EN: Install requested providers in order in the borrowed initial namespace.
 * RU: Установить запрошенные провайдеры по порядку в заимствованном начальном пространстве имён. */
int dvm_volume_apply(const DVM_VolumeOptions *options, DVM_Namespace *group)
{
    for (size_t i = 0; i < options->count; i++)
    {
        const DVM_VolumeSpec *spec = &options->specs[i];
        DVM_NamespacePlan target;
        const char *error = "invalid virtual mountpoint";
        DVM_Provider *provider = NULL;
        int mounted = 0;
        if (dvm_namespace_plan(group, spec->target, &target))
        {
            provider = make_volume(spec, &error);
        }
        if (provider)
        {
            error = "cannot install filesystem in startup namespace";
            mounted = spec->kind == VolumeSqlite ?
                dvm_namespace_mount_provider_create(group, &target, provider, target.path) :
                dvm_namespace_mount_provider(group, &target, provider, target.path);
            dvm_provider_release(provider);
        }
        if (mounted != 1)
        {
            fprintf(stderr, "disvm: cannot mount %s at %s: %s\n", spec->source, spec->target, error);
            return 0;
        }
    }
    return 1;
}


/* EN: Retire parsed requests and preserve ownership of all borrowed argv strings.
 * RU: Освободить разобранные запросы с сохранением владения строками argv. */
void dvm_volume_options_free(DVM_VolumeOptions *options)
{
    free(options->specs);
    *options = (DVM_VolumeOptions){0};
}
