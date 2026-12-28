/* Copyright (c) 2026 bhgv
 * EN: Host-owned adaptive UniBus exchange for a mounted DisVM guest.
 * RU: Хостовый адаптивный обмен UniBus для DisVM со смонтированным портом.
 */
#ifndef DISVM_PAIRED_LANES_H
#define DISVM_PAIRED_LANES_H
#include "styxrpc/exchange.h"

#define DVM_PAIRED_LANES_PORT ".rpc-lanes" /* Explicit mounted exchange name. / Имя порта. */

typedef struct DvmPairedLanes DvmPairedLanes; /* Private native controller and queues. / Контроллер и очереди. */


/* EN: Open the named port on client and start its native owner. Call outside guest admission.
 * Return an owned exchange or NULL. The client must outlive the exchange.
 * RU: Открыть порт client и запустить нативного владельца вне допуска к куче.
 * Вернуть свой обмен либо NULL. Клиент должен жить дольше обмена. */
DvmPairedLanes *dvm_paired_lanes_open(struct StyxClient *client);


/* EN: Validate and copy one mixed value. OK means queued, MORE means retry, INVALID means failure.
 * RU: Проверить и скопировать значение. OK — в очереди, MORE — повтор, INVALID — сбой. */
StyxRpcStatus dvm_paired_lanes_send(DvmPairedLanes *, StyxRpcExchangeKind, const void *, size_t);


/* EN: Copy the next typed value to out; MORE indicates no value can be copied yet.
 * RU: Скопировать следующее значение в out. MORE означает ожидание. */
StyxRpcStatus dvm_paired_lanes_recv(DvmPairedLanes *, StyxRpcExchangeKind *, void *, size_t, size_t *);


/* EN: Consume the exchange, waking and joining its native owner. NULL is harmless.
 * RU: Освободить обмен после пробуждения и выхода владельца. NULL допустим. */
void dvm_paired_lanes_close(DvmPairedLanes *);

#endif
