/* Copyright (c) 2026 bhgv
 * EN: Opt-in, native-only snapshots of StyxRPC service and named-channel activity.
 * RU: Включаемые нативные снимки работы StyxRPC и именованных каналов.
 */
#ifndef STYXRPC_DIAGNOSTICS_H
#define STYXRPC_DIAGNOSTICS_H

#include "styxrpc/named_channel.h"
#include "styxrpc/serve.h"

#define STYXRPC_DIAGNOSTICS_ENV "STYXRPC_DIAGNOSTICS" /* Host setting to enable native reports. */
#define STYXRPC_NAMED_STATS 16U /* Snapshot an enabled registry on a fresh control fid. */


#ifdef __cplusplus
extern "C" {
#endif


/* EN: Enable caller-side elapsed reports to stderr for subsequently invoked RPCs.
 * Copy a 1..15 byte lowercase ASCII label with digits, underscore or hyphen.
 * Call before starting any client threads. Return 1 or preserve state on refusal.
 * RU: Включить вывод длительности последующих RPC в stderr на стороне клиента.
 * Скопировать метку из 1..15 строчных ASCII, цифр, подчёркиваний или дефисов.
 * Вызвать до запуска потоков клиента. Вернуть 1 либо сохранить состояние при отказе. */
int styxrpc_call_diagnostics_enable(const char *label);


/* EN: Measured intervals in monotonic nanoseconds. Counters saturate.
 * RU: Измеренные интервалы в монотонных наносекундах. Счётчики насыщаются. */
typedef struct StyxRpcDuration
{
    uint64_t samples;  /* Number of intervals with two valid clock readings. */
    uint64_t total_ns; /* Sum of the measured durations. */
    uint64_t max_ns;   /* Longest measured duration. */
} StyxRpcDuration;


/* EN: Detached snapshot of one registry and its completed transfers.
 * RU: Независимый снимок реестра и завершённых передач. */
typedef struct StyxRpcNamedDiagnostics
{
    size_t names;             /* Live registered channel names. */
    size_t participants;      /* Fids enrolled in those names. */
    size_t queued_frames;     /* Frames in buffered channels. */
    size_t waiting_senders;   /* Send operations waiting for room or a reader. */
    size_t waiting_receivers; /* Recv operations waiting for a writer. */
    size_t cells;             /* Live shared cells. */
    size_t cell_holds;        /* Cell fid leases and transfer pins, combined. */
    size_t carrier_tickets;   /* Unconsumed carrier tickets. */
    uint64_t requests;        /* Fully staged requests submitted to the registry. */
    uint64_t rejected;        /* Fully staged requests rejected by the registry. */
    uint64_t sends;           /* Sends accepted by a reader or FIFO. */
    uint64_t receives;        /* Frames made available to readers. */
    uint64_t sent_bytes;      /* Frame bytes accepted from senders. */
    uint64_t received_bytes;  /* Frame bytes made available to readers. */
    uint64_t abandoned;       /* Waiting operations ended by closing the fid. */
    StyxRpcDuration send_wait; /* Time successful sends spent waiting in the registry. */
    StyxRpcDuration recv_wait; /* Time successful recvs spent waiting in the registry. */
} StyxRpcNamedDiagnostics;


/* EN: Detached snapshot of one hosted server and its native dispatch timings.
 * RU: Независимый снимок хостового сервера и времени его нативной диспетчеризации. */
typedef struct StyxRpcServerDiagnostics
{
    StyxRpcServerState state; /* Current client and transport queue gauges. */
    uint64_t turns;           /* Entered server steps, including timeout and terminal steps. */
    StyxRpcDuration waiting;  /* Time inside the transport's wait call. */
    StyxRpcDuration dispatch; /* Time inside the transport's process call. */
    StyxRpcDuration owner_io; /* Time dispatching staged owner I/O and finishing responses. */
} StyxRpcServerDiagnostics;


/* EN: Enable accumulation on registry before any endpoint starts using it.
 * Call while no registry work is active. Return 1 on success, 0 for NULL.
 * RU: Включить накопление для registry до первого обращения участников.
 * Вызывать без активной работы реестра. Единица при успехе, ноль для NULL. */
int styxrpc_named_diagnostics_enable(StyxRpcNamedRegistry *registry);


/* EN: Copy the enabled registry's counters and live gauges into out.
 * The registry must remain alive. Return 0 and leave out unchanged when
 * disabled or on invalid input. May briefly wait for the registry locks.
 * RU: Скопировать включённые счётчики и текущие показатели в out.
 * Реестр должен существовать. Ноль без изменения out при отключении или
 * неверных аргументах. Возможна краткая блокировка на замках реестра. */
int styxrpc_named_diagnostics_read(StyxRpcNamedRegistry *registry, StyxRpcNamedDiagnostics *out);


/* EN: Enable accumulation on server before its first step. Call on the owner.
 * Return 1 on success, 0 for NULL or an already started server.
 * RU: Включить накопление для server до его первого такта у владельца.
 * Единица при успехе, ноль для NULL или уже начавшего работу сервера. */
int styxrpc_server_diagnostics_enable(StyxRpcServer *server);


/* EN: Copy the enabled server's counters and live gauges into out on the owner.
 * Return 0 and leave out unchanged when disabled or on invalid input.
 * RU: Скопировать включённые счётчики и текущие показатели в out у владельца.
 * Ноль без изменения out при отключении или неверных аргументах. */
int styxrpc_server_diagnostics_read(StyxRpcServer *server, StyxRpcServerDiagnostics *out);

/* EN: Read a detached UTF-8 diagnostic report from a live named service.
 * Return an owned counted buffer through bytes and its size through size on
 * success; free the buffer. Disabled services refuse the operation.
 * RU: Прочитать независимый отчёт UTF-8 из работающей службы имён.
 * При успехе bytes и size получают выделенный буфер для free и его размер.
 * Служба с отключёнными замерами отклоняет запрос. */
StyxRpcIoOutcome styxrpc_named_diagnostics_fetch(struct StyxClient *session,
    unsigned char **bytes, size_t *size);

#ifdef __cplusplus
}
#endif
#endif
