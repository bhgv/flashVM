/* Copyright (c) 2026 bhgv
 * EN: Attach a Dis job's rooted local channels to the existing libstyxrpc session.
 * RU: Подключить удерживаемые локальные каналы задания Dis к существующей сессии libstyxrpc.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "runt.h"
#include "raise.h"
#include "kernel.h"
#include "disvm/unibus_binding.h"
#include "disvm/refcount.h"
#include "disvm/ui_frame.h"
#include "paired_ui.h"
#include "paired_exchange.h"
#include "paired_relay.h"
#include "shared_launch.h"
#include "styxrpc/unibus_terminal.h"
#include "migration/mounted.h"
#include "terminal/control.h"
#include "mount_grant.h"
#include "vfs/launch/runtime.h"
#include "managed_workers.h"
#include "root_registry.h"
#include "runqueue.h"
#include "runtime_gc.h"
#include "sys_capture.h"
#include <pthread.h>
#include <stdlib.h>

struct PairedUi
{
    struct StyxClient *client;                /* Borrowed through mount teardown. */
    UnibusBinding *binding;                   /* Registry and launch owners hold references. */
    DvmPairedRelay *relay;                    /* Source-only state retained through the moved job. */
    StyxBidirControl *forward;               /* Destination-only copied frame stream. */
    int destination_pid;                      /* New owner after activation, zero for mounted UI. */
    char *document;                           /* Owned startup path or NULL for a blank pane. */
    int fresh;                                /* Skip reading an existing file for --new. */
    pthread_mutex_t lock;                    /* Serializes builtin registration and controller I/O. */
    DvmPairedExchange exchange;              /* Mixed-message leases of the guest root. */
    StyxRpcTerminal terminal;                /* Native mailbox; no managed addresses in the transport. */
    Channel *input;                          /* [GC:] Explicitly held and registered. */
    Channel *output;                         /* [GC:] Explicitly held and registered. */
    unsigned char queued[STYXRPC_TERMINAL_MAX]; /* Exact copied outbound frame awaiting credit. */
    size_t queued_size;                      /* Pending outbound bytes. */
    int attached;                            /* Published to the controller with release ordering. */
    int stopping;                            /* Owner requested detach or its binding retired. */
};

static pthread_mutex_t registry = PTHREAD_MUTEX_INITIALIZER; /* Serializes publication and independent pins. */
static PairedUi *current_ui; /* One mounted or restored paired binding per runtime. */
extern int dvm_runtime_request_guest_cancel(int pid); /* Exact local cancellation route. */

#include "paired_frames.inc"


/* EN: Clunk outside managed admission when available, then clear the copied state.
 * RU: Закрыть fid вне допуска к куче, когда возможно, и очистить копии. */
static void drop_port(PairedUi *ui)
{
    int released = dvm_runtime_gc_native_try_leave();
    styxrpc_messages_close(ui->terminal.port);
    if (released >= 0)
    {
        dvm_runtime_gc_native_enter(released);
    }
    memset(&ui->terminal, 0, sizeof(ui->terminal));
    ui->queued_size = 0;
}


/* EN: Join both native relay workers before releasing the runtime wake target.
 * RU: Присоединить оба нативных потока канала до освобождения цели пробуждения. */
static void drop_forward(PairedUi *ui)
{
    if (ui->forward)
    {
        int released = dvm_runtime_gc_native_try_leave();
        styxbidircontrolfree(ui->forward);
        ui->forward = NULL;
        if (released >= 0)
        {
            dvm_runtime_gc_native_enter(released);
        }
    }
}


/* [GC:] EN: Release the adapter's local channel roots while admitted.
 * RU: Снять местные корни каналов адаптера под допуском к куче. */
static void release_ports(PairedUi *ui)
{
    release_channel(ui->input);
    release_channel(ui->output);
    ui->input = ui->output = NULL;
}


/* [GC:] EN: Consume the channel pins and exact port while the caller holds the adapter lock.
 * RU: Освободить корни каналов и точный порт с удержанием мьютекса адаптера. */
static void detach_locked(PairedUi *ui)
{
    __atomic_store_n(&ui->attached, 0, __ATOMIC_RELEASE);
    release_ports(ui);
    if (ui->terminal.port)
    {
        drop_port(ui);
    }
    drop_forward(ui);
    if (ui->relay)
    {
        dvm_paired_relay_stop(ui->relay);
        dvm_paired_relay_release(ui->relay);
        ui->relay = NULL;
    }
}

/* EN: Wake the Limbo dispatcher for native transport progress.
 * RU: Разбудить диспетчер Limbo при готовности нативного транспорта. */
static void notify_controller(void *state)
{
    (void)state;
    dvm_paired_ui_wake();
}

/* [GC:] EN: Root both ports before leaving the heap to open the terminal on the existing mount.
 * RU: Удержать оба канала до выхода из кучи для открытия терминала существующего маунта. */
static int attach(PairedUi *ui, Channel *input, Channel *output)
{
    int result = -1;
    if (!ui->client || input == output || pthread_mutex_trylock(&ui->lock))
    {
        return result;
    }
    if (!ui->terminal.port && !__atomic_load_n(&ui->stopping, __ATOMIC_ACQUIRE) && retain_channel(input))
    {
        if (retain_channel(output))
        {
            StyxRpcMessageType types[2];
            StyxRpcMessageSpec spec = {0};
            styxrpc_terminal_types(&ui->terminal, types);
            spec.types = types;
            spec.count = 2;
            int released = dvm_runtime_gc_native_try_leave();
            StyxRpcStatus opened = released < 0 ? STYXRPC_INVALID :
                styxrpc_messages_open_at(ui->client, NULL, &spec, &ui->terminal.port);
            if (opened == STYXRPC_OK &&
                (styxrpc_terminal_allow(&ui->terminal) != STYXRPC_OK ||
                 styxrpc_messages_evented(ui->terminal.port, notify_controller, NULL) != STYXRPC_OK))
            {
                styxrpc_messages_close(ui->terminal.port);
                memset(&ui->terminal, 0, sizeof(ui->terminal));
                opened = STYXRPC_INVALID;
            }
            if (released >= 0)
            {
                dvm_runtime_gc_native_enter(released);
            }
            if (opened == STYXRPC_OK)
            {
                ui->input = input;
                ui->output = output;
                __atomic_store_n(&ui->attached, 1, __ATOMIC_RELEASE);
                result = 0;
            }
            else
            {
                release_channel(output);
            }
        }
        if (result)
        {
            release_channel(input);
        }
    }
    pthread_mutex_unlock(&ui->lock);
    if (!result)
    {
        /* EN: A resident may attach just after the controller enters its idle wait.
         * RU: Резидент может подключиться уже после перехода контроллера в ожидание. */
        dvm_paired_ui_wake();
    }
    return result;
}


/* EN: Set an atomic stop request without entering the VM or waiting for a transfer.
 * RU: Запросить остановку атомарно, без входа в VM и ожидания передачи. */
static void retire(void *state)
{
    PairedUi *ui = state;
    __atomic_store_n(&ui->stopping, 1, __ATOMIC_RELEASE);
    dvm_paired_ui_wake();
}


/* EN: Expose only implemented launch configuration and ordinary channel operations.
 * RU: Обслужить доступную конфигурацию запуска и операции обычных каналов. */
static int invoke(void *state, int pid, unsigned method, void *frame)
{
    PairedUi *ui = state;
    (void)pid;
    switch (method)
    {
    case UNIBUS_ATTACH:
    {
        F_Unibus_attach call;
        WORD result;
        dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Unibus_attach, ret), sizeof(*call.ret));
        result = attach(ui, call.input, call.output);
        dvm_sys_scalar_result(&result, call.ret, sizeof(result));
        return 1;
    }
    case UNIBUS_DETACH:
        if (!ui->client || __atomic_load_n(&ui->attached, __ATOMIC_ACQUIRE))
        {
            retire(ui);
        }
        return 1;
    case UNIBUS_PATH:
    {
        F_Unibus_path call;
        dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Unibus_path, ret), sizeof(*call.ret));
        retstr(ui->document ? ui->document : "", call.ret);
        return 1;
    }
    case UNIBUS_FRESH:
    {
        F_Unibus_fresh call;
        WORD value = ui->fresh;
        dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Unibus_fresh, ret), sizeof(*call.ret));
        dvm_sys_scalar_result(&value, call.ret, sizeof(value));
        return 1;
    }
    case UNIBUS_LINES:
    {
        F_Unibus_linenumbers call;
        WORD value = 0;
        dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Unibus_linenumbers, ret), sizeof(*call.ret));
        dvm_sys_scalar_result(&value, call.ret, sizeof(value));
        return 1;
    }
    default:
        return dvm_paired_exchange_invoke(&ui->exchange, ui->client, method, frame);
    }
}


/* EN: Release native-only storage after the runtime has retired all roots and port state.
 * RU: Освободить нативное хранилище после удаления корней и состояния порта. */
static void dispose(void *state)
{
    PairedUi *ui = state;
    drop_forward(ui);
    dvm_paired_exchange_finish(&ui->exchange);
    pthread_mutex_destroy(&ui->lock);
    free(ui->document);
    free(ui);
}


/* EN: Construct a native binding with borrowed primary client or a destination context.
 * RU: Создать нативную привязку с заимствованным основным клиентом либо контекстом получателя. */
static PairedUi *make_ui(struct StyxClient *client, const char *document, int fresh)
{
    static const UnibusOps ops = {invoke, retire, dispose};
    PairedUi *ui = calloc(1, sizeof(*ui));
    if (!ui)
    {
        return NULL;
    }
    if (pthread_mutex_init(&ui->lock, NULL))
    {
        free(ui);
        return NULL;
    }
    ui->client = client;
    if (document && !(ui->document = strdup(document)))
    {
        dispose(ui);
        return NULL;
    }
    ui->fresh = fresh;
    ui->binding = unibusbinding(&ops, ui, UNIBUS_INHERIT | UNIBUS_OWNER_PORTS | UNIBUS_CLOSE_WITH_OWNER);
    if (!ui->binding)
    {
        dispose(ui);
        return NULL;
    }
    return ui;
}


/* EN: Register ui with a reference held independently of the caller.
 * RU: Зарегистрировать ui с отдельной от вызывающего ссылкой. */
static int register_ui(PairedUi *ui)
{
    pthread_mutex_lock(&registry);
    int installed = !current_ui && unibusretain(ui->binding);
    if (installed)
    {
        current_ui = ui;
    }
    pthread_mutex_unlock(&registry);
    return installed;
}


/* EN: Borrow the registered object through an owned binding reference, or return NULL.
 * RU: Удержать опубликованный объект отдельной ссылкой привязки либо вернуть NULL. */
static PairedUi *pin_current(void)
{
    pthread_mutex_lock(&registry);
    PairedUi *ui = current_ui && unibusretain(current_ui->binding) ? current_ui : NULL;
    pthread_mutex_unlock(&registry);
    return ui;
}


/* EN: Drop the registry's reference only if ui still owns its slot.
 * RU: Снять ссылку реестра, если ui всё ещё занимает своё место. */
static void unregister_ui(PairedUi *ui)
{
    pthread_mutex_lock(&registry);
    int registered = current_ui == ui;
    if (registered)
    {
        current_ui = NULL;
    }
    pthread_mutex_unlock(&registry);
    if (registered)
    {
        unibusrelease(ui->binding);
    }
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
UnibusBinding *dvm_paired_ui_begin(struct StyxClient *client, const char *document, int fresh)
{
    PairedUi *ui = client ? make_ui(client, document, fresh) : NULL;
    if (!ui)
    {
        return NULL;
    }
    if (!register_ui(ui))
    {
        unibusrelease(ui->binding);
        return NULL;
    }
    return ui->binding;
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
void dvm_paired_ui_end(UnibusBinding *binding)
{
    if (binding)
    {
        PairedUi *ui = pin_current();
        if (ui)
        {
            if (ui->binding == binding)
            {
                unregister_ui(ui);
            }
            unibusrelease(ui->binding);
        }
        unibusrelease(binding);
    }
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
int dvm_paired_ui_active(void)
{
    pthread_mutex_lock(&registry);
    int attached = current_ui && __atomic_load_n(&current_ui->attached, __ATOMIC_ACQUIRE);
    pthread_mutex_unlock(&registry);
    return attached;
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
void dvm_paired_ui_wake(void)
{
    pthread_mutex_lock(&registry);
    if (current_ui && __atomic_load_n(&current_ui->attached, __ATOMIC_ACQUIRE))
    {
        dvm_managed_workers_wake();
        dvm_terminal_wake_shared_launch();
    }
    pthread_mutex_unlock(&registry);
}


#include "paired_migration.inc"


/* EN: Pump the original port under its lock, updating progress and retaining unsent bytes.
 * RU: Обслужить исходный порт под мьютексом, сообщая прогресс и удерживая неотправленные байты. */
static int move_direct(PairedUi *ui, int *progress)
{
    StyxRpcStatus incoming = styxrpc_messages_pump(ui->terminal.port);
    *progress = incoming == STYXRPC_OK;
    if (incoming == STYXRPC_INVALID ||
        !(ui->relay ? move_relay(ui, progress) : move_local(ui, progress)) ||
        styxrpc_terminal_allow(&ui->terminal) == STYXRPC_INVALID)
    {
        return 0;
    }
    if (ui->queued_size)
    {
        StyxRpcStatus status = styxrpc_terminal_send(&ui->terminal, ui->queued, ui->queued_size);
        if (status == STYXRPC_INVALID)
        {
            return 0;
        }
        if (status == STYXRPC_OK)
        {
            ui->queued_size = 0;
        }
    }
    return styxrpc_messages_flush(ui->terminal.port) != STYXRPC_INVALID;
}


/* [ASINC] EN/RU: See paired_ui.h. / См. paired_ui.h. */
int dvm_paired_ui_dispatch(void)
{
    PairedUi *ui = pin_current();
    if (!ui)
    {
        return 0;
    }
    if (!__atomic_load_n(&ui->attached, __ATOMIC_ACQUIRE) || pthread_mutex_trylock(&ui->lock))
    {
        unibusrelease(ui->binding);
        return 0;
    }
    if (ui->relay && dvm_paired_relay_closed(ui->relay))
    {
        dvm_paired_relay_release(ui->relay);
        ui->relay = NULL;
    }
    if (ui->relay && ui->input && __atomic_load_n(&ui->stopping, __ATOMIC_ACQUIRE))
    {
        release_ports(ui);
    }
    int forwarding = !ui->client;
    int stopped = !__atomic_load_n(&ui->attached, __ATOMIC_ACQUIRE) ||
        (!ui->relay && __atomic_exchange_n(&ui->stopping, 0, __ATOMIC_ACQ_REL));
    int progress = stopped;
    int good = stopped || (forwarding ? move_forward(ui, &progress) : move_direct(ui, &progress));
    if (stopped || !good)
    {
        detach_locked(ui);
    }
    int pid = ui->destination_pid;
    pthread_mutex_unlock(&ui->lock);
    if (forwarding && (stopped || !good))
    {
        unregister_ui(ui);
        if (!good && pid > 0)
        {
            dvm_runtime_request_guest_cancel(pid);
        }
        good = progress = 1;
    }
    unibusrelease(ui->binding);
    return good ? progress : -1;
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
void dvm_paired_ui_finish(void)
{
    PairedUi *ui = pin_current();
    if (ui)
    {
        pthread_mutex_lock(&ui->lock);
        __atomic_store_n(&ui->stopping, 1, __ATOMIC_RELEASE);
        detach_locked(ui);
        pthread_mutex_unlock(&ui->lock);
        unregister_ui(ui);
        unibusrelease(ui->binding);
    }
}
