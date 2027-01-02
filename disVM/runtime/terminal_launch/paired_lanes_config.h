/* Copyright (c) 2026 bhgv
 * EN: Private launcher input for one adaptive connection.
 * RU: Закрытые настройки запуска для одного адаптивного соединения.
 */
#ifndef DISVM_PAIRED_LANES_CONFIG_H
#define DISVM_PAIRED_LANES_CONFIG_H
#include "styxrpc/message_lanes.h"

#define DVM_LANES_DEFAULT_TAG UINT32_C(1)     /* Ordered stream for unlisted values. / Общий порядок. */
#define DVM_LANES_HIGH_AGE_MS 20              /* Queued record age trigger, not a polling tick. / Порог возраста записи. */
#define DVM_LANES_COPY_BYTES (2U * STYXRPC_MESSAGE_PAYLOAD_MAX) /* Native outbound memory budget. / Бюджет. */

typedef struct DvmPairedLanesConfig
{
    const char *local;                     /* Borrowed numeric bind address. / Локальный IP. */
    const char *peer;                      /* Borrowed numeric destination. / Удалённый IP. */
    unsigned char key[STYXRPC_BULK_TCP_KEY_BYTES]; /* Cleared once the SDK copies it. / Ключ. */
    uint32_t *tags;                        /* Allocated allowed tags. / Разрешённые теги. */
    size_t count;                         /* Entries including the default tag. / Число тегов. */
    uint32_t lanes;                       /* Configured lane budget per direction. / Число каналов. */
    int base_only;                        /* Suppress local TCP invitations. / Только базовая отправка. */
} DvmPairedLanesConfig;


/* EN: Read trusted launcher options and consume one regular key descriptor. Return 1 on success.
 * Call outside managed admission. The caller owns config.tags and clears config.key.
 * RU: Прочитать настройки запуска и забрать один дескриптор ключа. Вернуть 1 при успехе.
 * Вызывать вне допуска к куче. Вызывающий владеет tags и очищает key. */
int dvm_paired_lanes_config(DvmPairedLanesConfig *config);

#endif
