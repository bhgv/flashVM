/* Copyright (c) 2026 bhgv
 * EN: Stream an image into a reserved DisVM slot or a file into its RAM VFS.
 * RU: Передать образ в зарезервированный слот DisVM или файл в её VFS в памяти.
 */
#ifndef DVM_STYX_DIS_UPLOAD_H
#define DVM_STYX_DIS_UPLOAD_H
#include "client.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define STYX_LAUNCH_NAME_LIMIT 31U /* Maximum published basename length. */
#define STYX_LAUNCH_PROGRAMS "programs" /* Directory holding the named images. */
#define STYX_LAUNCH_UPLOAD_PREFIX ".upload." /* Write-only sibling of an image. */
#define STYX_RAM_FILES "files" /* Public directory backed by the receiver's RAM VFS. */
#define STYX_RAM_UPLOAD ".upload" /* Write-only ingress inside the RAM directory. */
#define STYX_RAM_NAME_LIMIT 255U /* Maximum UTF-8 bytes in one RAM file basename. */
#define STYX_RAM_HEADER 10U /* Eight size bytes and two basename-length bytes. */

/* EN: Fill borrowed storage with a source prefix, returning zero for EOF or failure.
 * RU: Заполнить буфер префиксом источника, вернуть ноль при EOF или ошибке. */
typedef size_t (*StyxDisUploadRead)(void *state, void *bytes, size_t capacity);

/* EN: Validate a public .dis basename without directory components.
 * RU: Проверить открытое имя .dis без компонентов каталога. */
int styxdisuploadname(const char *name);

/* EN: Borrow the attached client, source and basename. Return 1 on confirmed
 * completion, 0 on refusal/incomplete input, -1 if a write outcome is uncertain.
 * RU: Заимствовать клиент, источник и имя. Результат 1 при подтверждении,
 * 0 при отказе или неполном вводе, -1 при неизвестном исходе записи. */
int styxdisupload(StyxClient *client, const char *name, uint64_t size,
    StyxDisUploadRead read, void *state);

/* EN: Check the borrowed file basename's length, reserved names and separators.
 * RU: Проверить длину, зарезервированные имена и разделители имени файла. */
int styxfileuploadname(const char *name);

/* EN: Upload a new RAM file on the borrowed attached client. Byte size may be
 * zero; read may be NULL only then. Returns 1 confirmed, 0 refused or short
 * source, -1 uncertain. Uses an independent fid and never retries unknown writes.
 * RU: Загрузить новый файл в RAM через заимствованный клиент. Размер может
 * быть нулём; тогда read можно не задавать. 1 подтверждено, 0 отказ или
 * неполный источник, -1 неопределённость. Отдельный fid, без повтора такой записи. */
int styxfileupload(StyxClient *client, const char *name, uint64_t size,
    StyxDisUploadRead read, void *state);

#ifdef __cplusplus
}
#endif
#endif
