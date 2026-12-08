/* Copyright (c) 2026 bhgv
 * EN: Immutable views of a staged Flash project and its replacement assets.
 * RU: Неизменяемые представления подготовленного проекта Flash и его ресурсов.
 */
#ifndef FVM_STYXRPC_PLAYBACK_PROJECT_H
#define FVM_STYXRPC_PLAYBACK_PROJECT_H
#include "flashvm/flashvm.h"

#define FVM_PLAYBACK_PROJECT_ASSETS 8U /* Independent SWF paths per replacement. */


/* EN: Borrow a validated uncompressed SWF and its sidecar from one upload.
 * RU: Заимствовать проверенный несжатый SWF и его файл символов из загрузки. */
typedef struct FVM_PlaybackImage
{
    const unsigned char *swf; /* Borrowed start of the SWF and SWD pair. */
    size_t swf_size;           /* Offset of the SWD from swf. */
    size_t swd_size;           /* Size of the sidecar in bytes. */
    const char *path;          /* Borrowed canonical target path, NULL for the root. */
} FVM_PlaybackImage;


/* EN: All views borrow the same upload until the old context is retired.
 * RU: Представления заимствуют одну загрузку до завершения контекста. */
typedef struct FVM_PlaybackProject
{
    FVM_PlaybackImage root;                                /* Main timeline image. */
    FVM_PlaybackImage assets[FVM_PLAYBACK_PROJECT_ASSETS]; /* Substitutions by exact VFS path. */
    size_t count;                                          /* Populated assets. */
} FVM_PlaybackProject;


/* EN: Decode legacy or framed bytes of length size into project, clearing it on failure.
 * RU: Разобрать старый либо составной формат длины size, очищая project при ошибке. */
int fvm_playback_project_decode(FVM_PlaybackProject *project, const unsigned char *data, size_t size);


/* EN: Attach all project sidecars to context with the root image already loaded.
 * RU: Подключить символы проекта к context с уже загруженным корневым образом. */
FVM_Result fvm_playback_project_symbols(const FVM_PlaybackProject *project, FVM_Context *context);


/* EN: Borrow the matching image from project, or return NULL for an ordinary VFS load.
 * RU: Заимствовать образ с путём path из project либо вернуть NULL для загрузки из VFS. */
const FVM_PlaybackImage *fvm_playback_project_asset(const FVM_PlaybackProject *project, const char *path);

#endif
