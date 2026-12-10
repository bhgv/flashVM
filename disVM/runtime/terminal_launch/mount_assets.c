/* Copyright (c) 2026 bhgv
 * EN: Keep shipped imports and assets distinct from the caller's live workspace.
 * RU: Отделить поставляемые импорты и ресурсы от живого каталога вызывающего.
 */
#define _XOPEN_SOURCE 700 /* realpath for the installed bootstrap path. */
#include "mount_assets.h"
#include "../compiler_limbo.h"
#include "../vfs/boot.h"
#include "../vfs/export.h"
#include "../vfs/internal.h"
#include "../vfs/volume/volume.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PAIRED_ASSETS "/ide-assets" /* Ordinary read-only path in the shared VFS. */
#define ASSET_MOUNTS "help/mounts.tsv" /* Optional package-relative table of target and image. */
#define ASSET_ACCESS (FVM_ACCESS_READ | FVM_ACCESS_EXEC) /* File reads and directory traversal. */


/* EN: Allow read and traversal only within the separately confined package.
 * RU: Разрешить только чтение и проход внутри отдельно закреплённого пакета. */
static int allow_read(void *context, const char *path, unsigned access)
{
    (void)context;
    (void)path;
    return !(access & FVM_ACCESS_WRITE);
}


/* EN: Return a provider for a host-selected absolute directory, independent of cwd.
 * RU: Вернуть провайдер выбранного абсолютного каталога независимо от cwd. */
static DVM_Provider *assets_provider(const char *package)
{
    DVM_Namespace *host = dvm_namespace_create(package, "/", NULL);
    DVM_ResourcePlan root;
    DVM_Provider *native = NULL;
    if (host && dvm_namespace_pin(host) && dvm_resource_plan(host, "/", 0, &root))
    {
        native = dvm_export_native(&root, 1);
        dvm_resource_close(&root);
    }
    dvm_namespace_release(host);
    return native;
}


/* EN: Read an exact byte count from a borrowed opened file.
 * RU: Прочитать заданное число байтов из заимствованного открытого файла. */
static int read_asset(DVM_VfsHandle *file, unsigned char *bytes, size_t count)
{
    while (count)
    {
        size_t used;
        if (dvm_vfs_read(file, bytes, count, &used) != FVM_OK || !used)
        {
            return 0;
        }
        bytes += used;
        count -= used;
    }
    return 1;
}


/* EN: Consume the seekable image with its actual archive or SQLite volume driver.
 * RU: Передать seek-образ драйверу архива или SQLite по содержимому. */
static DVM_Provider *image_volume(DVM_VfsHandle *image, int local_code, const char **error)
{
    unsigned char magic[16];
    int64_t position;
    if (!read_asset(image, magic, sizeof(magic)) ||
        dvm_vfs_seek(image, 0, FVM_FILE_SEEK_START, &position) != FVM_OK)
    {
        *error = "cannot read a seekable volume image";
        dvm_vfs_close(image);
        return NULL;
    }
    return !memcmp(magic, "SQLite format 3", sizeof(magic)) ?
        dvm_volume_sqlite_image(image, error) : dvm_volume_archive_handle(image, local_code, error);
}


/* EN: Read a package's volume table and graft each opened image into the same view.
 * The view retains successful mounts. Report unavailable optional volumes individually.
 * RU: Прочитать таблицу томов пакета и привязать открытые образы к тому же дереву.
 * Дерево держит ссылки на тома. Недоступные дополнительные тома сообщаются по одному. */
static int map_package_volumes(DVM_View *view, DVM_Provider *package)
{
    FVM_FileInfo info;
    FVM_Result status = dvm_provider_info(package, "help", &info);
    if (status == FVM_NOT_FOUND || (status == FVM_OK && !info.directory))
    {
        return 1;
    }
    if (status != FVM_OK)
    {
        return 0;
    }
    status = dvm_provider_info(package, ASSET_MOUNTS, &info);
    if (status != FVM_OK)
    {
        return status == FVM_NOT_FOUND;
    }
    DVM_VfsHandle table = {0};
    if (dvm_provider_open(package, ASSET_MOUNTS, "r", &table) != FVM_OK)
    {
        return 0;
    }
    char *text = NULL;
    if (dvm_vfs_info(&table, &info) == FVM_OK && !info.directory && !info.length.high &&
        info.length.low <= 2U * 1024U * 1024U)
    {
        size_t length = (size_t)info.length.low;
        text = malloc(length + 1);
        if (text && (!read_asset(&table, (unsigned char *)text, length) || memchr(text, 0, length)))
        {
            free(text);
            text = NULL;
        }
        if (text)
        {
            text[length] = '\0';
        }
    }
    dvm_vfs_close(&table);
    if (!text)
    {
        return 0;
    }
    int valid = 1;
    char *row, *cursor = NULL;
    for (row = strtok_r(text, "\n", &cursor); row && valid; row = strtok_r(NULL, "\n", &cursor))
    {
        size_t length = strlen(row);
        if (row[length - 1] == '\r')
        {
            row[length - 1] = '\0';
        }
        char *source = strchr(row, '\t');
        if (source)
        {
            *source++ = '\0';
        }
        char canonical[DVM_NS_PATH_LIMIT];
        if (!source || !*source || strchr(source, '\t') || row[0] != '/' || !row[1] ||
            !dvm_namespace_normalize("/", row, canonical) || strcmp(canonical, row) ||
            !dvm_namespace_normalize("/", source, canonical) || strcmp(canonical + 1, source))
        {
            valid = 0;
            break;
        }
        DVM_VfsHandle image = {0};
        const char *error = "cannot open packaged file";
        DVM_Provider *volume = dvm_provider_open(package, source, "r", &image) == FVM_OK ?
            image_volume(&image, 0, &error) : NULL;
        if (volume)
        {
            valid = dvm_view_map(view, row, volume, ".", ASSET_ACCESS, DVM_VIEW_TREE);
            dvm_provider_release(volume);
        }
        else
        {
            fprintf(stderr, "disvm: cannot mount %s at " PAIRED_ASSETS "%s: %s\n", source, row, error);
        }
    }
    free(text);
    return valid;
}


/* EN: Compose one owned read-only tree from borrowed package assets and the SDK.
 * RU: Собрать собственное дерево для чтения из ресурсов пакета и SDK. */
static DVM_Provider *package_view(DVM_Provider *base)
{
    DVM_View *view = dvm_view_create(allow_read, NULL, NULL);
    DVM_Provider *sdk = view ? dvm_compiler_sdk_view() : NULL;
    int mapped = sdk && dvm_view_map(view, "/", base, ".", ASSET_ACCESS, DVM_VIEW_TREE) &&
        map_package_volumes(view, base) && dvm_view_map(view, "/limbo-sdk", sdk, ".", ASSET_ACCESS, DVM_VIEW_TREE);
    dvm_provider_release(sdk);
    if (!mapped)
    {
        dvm_view_discard(view);
        return NULL;
    }
    return dvm_view_freeze(view);
}


/* EN: Open a host-selected seekable file before mounting its contents.
 * RU: Открыть выбранный у хоста seek-файл перед монтированием содержимого. */
static DVM_Provider *file_assets(const char *package)
{
    const char *error = "cannot open package image";
    FVM_PortFile *file = NULL;
    DVM_VfsHandle image = {0};
    DVM_Provider *base = NULL;
    if (fvm_port_file_open(package, "r", &file) == FVM_OK && dvm_vfs_adopt(&image, file, NULL))
    {
        base = image_volume(&image, 1, &error);
    }
    else
    {
        fvm_port_file_close(file);
    }
    if (!base)
    {
        fprintf(stderr, "disvm: cannot open assets %s: %s\n", package, error);
    }
    return base;
}


/* EN/RU: See mount_assets.h. / См. mount_assets.h. */
int dvm_terminal_mount_assets(DVM_Namespace *group, const char *package)
{
    if (!package || *package != '/' || strlen(package) >= DVM_NS_PATH_LIMIT)
    {
        return 0;
    }
    FVM_FileInfo metadata;
    if (fvm_port_path_info(package, &metadata) != FVM_OK)
    {
        return 0;
    }
    DVM_Anchor *imports = NULL;
    DVM_Provider *base;
    if (metadata.directory)
    {
        DVM_Anchor *directory = dvm_anchor_open(NULL, package);
        imports = directory ? dvm_anchor_confine(directory) : NULL;
        dvm_anchor_release(directory);
        base = imports ? assets_provider(package) : NULL;
    }
    else
    {
        base = file_assets(package);
    }
    DVM_Provider *assets = base ? package_view(base) : NULL;
    dvm_provider_release(base);
    DVM_NamespacePlan target;
    if (!assets || !dvm_namespace_plan(group, PAIRED_ASSETS, &target) ||
        dvm_namespace_mount_provider(group, &target, assets, PAIRED_ASSETS) != 1)
    {
        dvm_anchor_release(imports);
        dvm_provider_release(assets);
        return 0;
    }
    /* EN: The group is private until its reverse server is started.
     * RU: Группа остаётся частной до запуска встречного сервера. */
    dvm_anchor_release(group->load_anchor);
    dvm_provider_release(group->load_provider);
    group->load_anchor = imports;
    group->load_provider = imports ? NULL : assets;
    group->load_component[0] = '\0';
    if (imports)
    {
        dvm_provider_release(assets);
    }
    strcpy(group->load_directory, PAIRED_ASSETS);
    strcpy(group->load_source, package);
    return dvm_namespace_shell(group);
}


/* EN/RU: See mount_assets.h. / См. mount_assets.h. */
int dvm_terminal_mount_companion_assets(DVM_Namespace *group, const char *entry)
{
    const char *leaf = strrchr(entry, '/');
    if (strcmp(leaf ? leaf + 1 : entry, "desktop-paired.dis"))
    {
        return 1;
    }
    char *program = realpath(entry, NULL);
    if (!program)
    {
        return 1; /* A mounted or uploaded entry can already have its own namespace. */
    }
    char *end = strrchr(program, '/');
    *end = '\0';
    const char *const names[] = {"ide-assets", "ide-assets.zip", "ide-assets.tar", "ide-assets.tar.gz",
        "ide-assets.iso", "ide-assets.sqlite", "ide-assets.sqlar"};
    char path[DVM_NS_PATH_LIMIT];
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        FVM_FileInfo info;
        int length = snprintf(path, sizeof(path), "%s/%s", program, names[i]);
        if (length < 0 || (size_t)length >= sizeof(path))
        {
            free(program);
            return 0;
        }
        if (fvm_port_path_info(path, &info) == FVM_OK)
        {
            int mounted = dvm_terminal_mount_assets(group, path);
            free(program);
            return mounted;
        }
    }
    int mounted = dvm_terminal_mount_assets(group, *program ? program : "/");
    free(program);
    return mounted;
}
