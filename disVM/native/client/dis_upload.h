/* Copyright (c) 2026 bhgv
 * EN: Stream an image into a reserved DisVM upload slot.
 * RU: Передать образ в зарезервированный слот DisVM.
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

#ifdef __cplusplus
}
#endif
#endif
