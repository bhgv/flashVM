/* Copyright (c) 2026 bhgv
 * EN: One native frame relay behind a migration's scoped VFS grant.
 * RU: Нативный канал кадров за контекстной выдачей VFS переноса.
 */
#ifndef DVM_PAIRED_RELAY_H
#define DVM_PAIRED_RELAY_H
#include <stddef.h>

struct DVM_Provider;
typedef struct DvmPairedRelay DvmPairedRelay; /* Native-only reference, shared by the old controller and VFS. */

#define DVM_PAIRED_RELAY_TAG 1UL /* Private frame tag inside the existing S-record stream. */
#define DVM_PAIRED_RELAY_NODE ".ui" /* Exact subdirectory of the cut's capability projection. */


/* EN: Create an unopened relay. Own the returned provider and the relay in *out.
 * RU: Создать неоткрытый канал. Вернуть свой провайдер и канал с отдельной ссылкой в *out. */
struct DVM_Provider *dvm_paired_relay_create(DvmPairedRelay **out);


/* EN: Drop an owned native reference. NULL is harmless.
 * RU: Освободить нативную ссылку. NULL допустим. */
void dvm_paired_relay_release(DvmPairedRelay *);


/* EN: Check both endpoints are pinned, or atomically begin forwarding after fencing.
 * RU: Проверить удержание обоих концов или открыть пересылку после завершения источника. */
int dvm_paired_relay_admit(DvmPairedRelay *, int activate);


/* EN: Interrupt both directions and wake the old controller. The owner retains relay.
 * RU: Прервать обе стороны и разбудить прежний контроллер. Ссылка остаётся у владельца. */
void dvm_paired_relay_stop(DvmPairedRelay *);
int dvm_paired_relay_closed(DvmPairedRelay *);


/* EN: Copy one complete frame to or from the relay without waiting. Return one for
 * a transfer, zero when inactive or busy, minus one on invalid input. Caller pins relay.
 * RU: Скопировать целый кадр без ожидания. Вернуть 1 при обмене, 0 при ожидании
 * или занятости, -1 при неверных данных. Вызывающий удерживает канал. */
int dvm_paired_relay_send(DvmPairedRelay *, const void *bytes, size_t size);
int dvm_paired_relay_recv(DvmPairedRelay *, void *bytes, size_t capacity, size_t *size);
#endif
