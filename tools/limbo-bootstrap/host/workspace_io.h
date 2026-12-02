/* Copyright (c) 2026 bhgv
 * EN: Private blocking source exchange between DisVM and its compiler tool.
 * RU: Закрытый блокирующий обмен исходниками между DisVM и компилятором.
 */
#ifndef LIMBO_WORKSPACE_IO_H
#define LIMBO_WORKSPACE_IO_H
#include <stddef.h>
#include <stdint.h>

#define LIMBO_WORKSPACE_FLAG "--workspace-input" /* Private driver argument. */
#define LIMBO_WORKSPACE_SDK "/include/limbo"     /* Virtual standard include directory. */
#define LIMBO_WORKSPACE_DIAGNOSTIC "diagnostic"  /* Private file holding the first located error. */
#define LIMBO_WORKSPACE_PATH 4096U                /* Maximum path bytes including NUL. */
#define LIMBO_WORKSPACE_FILE (2U * 1024U * 1024U) /* Maximum bytes in one input/output. */
#define LIMBO_WORKSPACE_ABSENT UINT32_MAX          /* Reply: input was not found. */
#define LIMBO_WORKSPACE_ERROR (UINT32_MAX - 1U)    /* Reply: input could not be read. */
#define LIMBO_WORKSPACE_LIMIT (UINT32_MAX - 2U)    /* Reply: input exceeded its budget. */


/* EN: Move exactly size bytes over borrowed socket; receive=1 reads into bytes.
 * Return 1 on completion, 0 on EOF before a read, -1 on short frame or error.
 * RU: Передать ровно size байт через сокет; receive=1 читает в bytes.
 * Вернуть 1 при успехе, 0 при EOF до чтения, -1 при обрыве кадра или ошибке. */
int limbo_workspace_transfer(int fd, void *bytes, size_t size, int receive);


/* EN: Transfer one unsigned length/status in big-endian order; same results.
 * RU: Передать длину/статус в порядке от старшего байта; те же результаты. */
int limbo_workspace_number(int fd, uint32_t *value, int receive);
#endif
