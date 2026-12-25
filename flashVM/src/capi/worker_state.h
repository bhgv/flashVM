/* Copyright (c) 2026 bhgv
 * EN: Private worker lifetime, synchronization and callback state.
 * RU: Приватное состояние жизненного цикла, синхронизации и колбэков worker.
 */
#ifndef FVM_CAPI_WORKER_STATE_H
#define FVM_CAPI_WORKER_STATE_H
#include "../core/worker_context.h"
#include "../../ports/thread_port.h"
#include "../../ports/channel_sync.h"
#include "../../ports/stop_flag.h"


/* EN: Worker owner and thread share one record until join/destroy.
 * Mutable lifecycle fields are protected by sync except stop_requested.
 * RU: Владелец и поток используют запись до join/destroy.
 * Изменяемые поля жизненного цикла защищены sync, кроме stop_requested. */
struct FVM_Worker
{
    FVM_PortThread *thread;          /* Owned native thread handle. */
    FVM_Config config;               /* Configuration copied before starting. */
    FVM_WorkerFunction callback;     /* Entry point borrowed through join. */
    void *userdata;                  /* Host state borrowed through join. */
    FVM_Value input;                /* Worker-owned copied input. */
    FVM_Value output;               /* Worker-owned copied output. */
    FVM_Result result;              /* Status published at completion. */
    int joined;                     /* Native join has completed. */
    int joining;                    /* One owner is joining the native thread. */
    FVM_PortSync *sync;             /* Owned lifecycle mutex and condition. */
    int started;                    /* Entry gate opened. */
    int finished;                   /* Entry and context cleanup complete. */
    FVM_PortStopFlag stop_requested; /* Atomic flag, read also under a channel lock. */
    FVM_Channel *waiting_channel;   /* Borrowed by the synchronous worker wait, under sync. */
    void (*notify)(void *);          /* Native nonblocking wake, protected by sync. */
    void *notify_state;             /* Borrowed until worker join. */
    FVM_WorkerCheckpoint checkpoint; /* Worker-local host control hook, if installed. */
    void *checkpoint_state;          /* Borrowed by that worker through VM lifetime. */
    int avm2_import;                 /* Plans restored from a nested result on this worker thread. */
};
#endif
