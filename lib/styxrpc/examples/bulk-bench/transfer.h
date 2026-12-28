/* Copyright (c) 2026 bhgv
 * EN: Shared state of the benchmark owner and its independent data workers.
 * RU: Состояние владельца стенда и его независимых работников данных.
 */
#ifndef STYXRPC_BULK_BENCH_TRANSFER_H
#define STYXRPC_BULK_BENCH_TRANSFER_H
#include "styxrpc/bulk_tcp.h"
#include "styxrpc/messages.h"
#include "server.h"

typedef struct BulkRun BulkRun; /* Owner state borrowed through worker join. / Состояние владельца до join. */

typedef struct BulkLane
{
    BulkRun *run;          /* Stable owner notification target. / Цель уведомлений владельца. */
    StyxRpcBulkTcp *end;   /* Owned local transport. / Свой конец транспорта. */
    uint64_t id;           /* Nonzero control ID. / Ненулевой ID управления. */
    uint64_t length;       /* Exact bytes assigned to this lane. / Точное число байтов. */
    uint64_t offset;       /* Worker cursor, read by owner after join. / Позиция, читаемая после join. */
    int confirmed;         /* Owner observed protocol completion. / Подтверждение завершения. */
} BulkLane;

struct BulkRun
{
    BulkLane *lanes;          /* Owned array, fixed after preparation. / Собственный массив концов. */
    size_t count;            /* Number of independent streams. / Число независимых потоков. */
    StyxRpcMessagePort *port; /* Borrowed control port. / Заимствованный порт управления. */
    StyxPhyWake *server_wake; /* Retained receiving owner signal. / Закреплённый сигнал приёмника. */
    int client_wake;          /* Sender eventfd or -1. / Eventfd отправителя или -1. */
    int idle_ms;              /* Transport inactivity timeout. / Тайм-аут простоя транспорта. */
};


/* EN: Notify whichever owner signal is configured on run. Safe on transport workers.
 * RU: Уведомить владельца run через настроенный сигнал. Можно вызывать из работников. */
void bulk_bench_wake(void *context);


/* EN: Create count transport endpoints, distributing total bytes exactly. Reads one
 * key per endpoint from key_fd without changing its offset. Cleaner owns partial state.
 * RU: Создать count концов с точным распределением total байтов. Прочитать ключ
 * каждого конца из key_fd со своей позиции. Очистка владеет частичным состоянием. */
int bulk_bench_prepare(BulkRun *run, size_t count, uint64_t total, size_t buffer,
    int key_fd, const char *address, int sender);


/* EN: Drop endpoints and join their workers. Return whether all byte counts and
 * protocol confirmations match. Owner must retire port callbacks first.
 * RU: Освободить концы и дождаться работников. Проверить число байтов и подтверждения.
 * Владелец сначала снимает колбэки порта. */
int bulk_bench_retire(BulkRun *run);


/* EN: Decode the control payload and deliver it to the authorized endpoint in context.
 * RU: Разобрать запись управления и передать разрешённому концу в context. */
int bulk_bench_recv(StyxRpcMessagePort *port, void *context, const void *payload, size_t bytes);


/* EN: Drive each unfinished stream once through run's port. Return OK when all
 * have completed, MORE while pending, INVALID on a failure.
 * RU: Обслужить незавершённые потоки через порт run. OK при завершении всех,
 * MORE при ожидании, INVALID при сбое. */
StyxRpcStatus bulk_bench_step(BulkRun *run);
#endif
