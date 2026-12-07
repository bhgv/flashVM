/* FlashVM: C embedding API: extensions.
 * File: src/capi/extensions_c.cpp.
 */

#include "../core/property_lookup.hpp"
#include "../core/transfer_resource.hpp"
#include "../core/runtime.hpp"
#include "variable_refs.hpp"
#include "../core/filesystem_internal.h"
#include "channel_method_constants.h"
#include "channel_options.h"
#include "flashvm/extensions.h"
#include "flashvm/execution.h"
#include "flashvm/mutex.h"
#include "flashvm/capability.h"
#include "../core/capability_internal.hpp"
#include "../core/exception_internal.hpp"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "../standard/function_state.hpp"
#include "../standard/movieclip_state.hpp"
#include "../standard/primitive_state.hpp"
#include "flashvm/gc.h"
#include "flashvm/avm1.h"
#include "flashvm/worker.h"
#include "flashvm/transfer.h"
#include "flashvm/table.h"
#include "flashvm/metamethod.h"
#include "../../ports/thread_port.h"
#include <new>
#include <climits>
#include <cstring>


/* EN/RU: See channel_options.h. / См. channel_options.h. */
extern "C" int fvm_channel_as_flags(unsigned argc, const FVM_Value *args, unsigned required, unsigned allowed)
{
    if (argc == required)
    {
        return 0;
    }
    if (argc != required + 1 || args[required].type != FVM_VALUE_NUMBER ||
        !(args[required].number >= 0 && args[required].number <= allowed))
    {
        return -1;
    }
    const unsigned flags = static_cast<unsigned>(args[required].number);
    if (flags != args[required].number || (flags & ~allowed) ||
        (flags & FVM_CHANNEL_RECORD_MASK) == FVM_CHANNEL_RECORD_MASK)
    {
        return -1;
    }
    return static_cast<int>(flags);
}


/* EN/RU: See channel_options.h. / См. channel_options.h. */
extern "C" int fvm_channel_as_mode(unsigned argc, const FVM_Value *args, unsigned required)
{
    return fvm_channel_as_flags(argc, args, required, FVM_CHANNEL_NOWAIT);
}


namespace
{ /* Define anonymous enum and its representation. */


enum
{
    CHANNEL = FVM_RESOURCE_CHANNEL,
    WORKER = FVM_RESOURCE_WORKER,
    GC_NAMESPACE = FVM_RESOURCE_GC_NAMESPACE,
    THREAD_NAMESPACE = FVM_RESOURCE_THREAD_NAMESPACE,
    CHANNEL_NAMESPACE = FVM_RESOURCE_CHANNEL_NAMESPACE
};


/* Define ScriptTask struct and its representation. */
struct ScriptTask
{
    unsigned long identity;
    FVM_Worker *handle;
    FVM_ResourceBroker *broker;
    bool standard_library;
    FVM_AsyncWorkerSetup setup; /* Immutable hosted services copied from the caller. */
    fvm_detail::string name;
    fvm_detail::vector<FVM_SourceLocation> locations;
    fvm_detail::map<fvm_detail::string, FVM_ScriptFunction> functions;
    FVM_Channel *shared;       /* Optional channel supplied by the script. */
    FVM_WorkerRecord *input;  /* Published by the caller before the worker starts. */
    FVM_WorkerRecord *output; /* Published by the worker before it reports completion. */


    /* Initialize Script Task and its owned state. */
    ScriptTask()
        : identity(fvm_sync_next_identity()), handle(0), broker(0), standard_library(false), shared(0), input(0),
          output(0)
    {
    }
};


/* Release channel. */
static void release_channel(void *p)
{
    fvm_channel_release((FVM_Channel *)p);
}


/* Release worker. */
static void release_worker(void *p)
{
    ScriptTask *t = (ScriptTask *)p;
    if (t->handle)
    {
        fvm_worker_stop(t->handle);
        fvm_worker_join(t->handle, 0);
        fvm_worker_destroy(t->handle);
    }
    if (t->shared)
    {
        fvm_channel_release(t->shared);
    }
    fvm_worker_record_free(t->input);
    fvm_worker_record_free(t->output);
    if (t->broker)
    {
        fvm_broker_release(t->broker);
    }
    delete t;
}


/* Compute and return stopped. */
static bool stopped(FVM_Context *c)
{
    int value = 0;
    return c->worker && fvm_worker_stop_requested(c->worker, &value) == FVM_OK && value;
}


/* Compute and return integer arg. */
static bool integer_arg(const FVM_Value &v, unsigned long max, unsigned long *out)
{
    if (v.type != FVM_VALUE_NUMBER || !(v.number >= 0) || v.number >= (double)max)
    {
        return false;
    }
    *out = (unsigned long)v.number;
    return (double)*out == v.number;
}


/* Implement method for this subsystem. */
static void method(FVM_Object *o, const char *name, FVM_NativeFunction cb, int op, bool collector = false)
{
    FVM_NativeEntry e;

    /* Computation / Вычисление и обновление состояния. */
    e.callback = cb;
    e.userdata = 0;
    e.collector_entry = collector;
    (void)op;
    o->methods[name] = e;
}
/* Distinct wrappers below pass operation codes without pointer casts. */
/* Compute and return gc op. */


/* [GC:] Описываем или используем состояние сборщика и его активные корни. */
static FVM_Result gc_op(FVM_Context *c, unsigned int n, const FVM_Value *a, FVM_Value *out, int op)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    unsigned long count = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    int state = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Result r;
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (op == 0 || op == 1 || op == 3 || op == 4)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        if (n)
        { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
            return FVM_INVALID_ARGUMENT;
        }
        /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        if (op == 0)
        { /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
            r = fvm_gc_collect(c, &count);
        }
        /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        else if (op == 1)
        { /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
            r = fvm_gc_step(c, &count);
        }
        /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        else if (op == 3)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
            r = fvm_gc_state(c, &state);
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            count = (unsigned long)state;
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        else
        { /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
            r = fvm_gc_object_count(c, &count);
        }
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        fvm_value_number(out, op == 3 ? (double)state : (double)count);
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (n != 1 || a[0].type != FVM_VALUE_NUMBER || !(a[0].number >= -100) ||
        /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
        a[0].number > FVM_GC_FULL || a[0].number != (int)a[0].number)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Работаем с выбранным режимом планирования сборки. */
    r = fvm_gc_mode(c, (int)a[0].number);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_value_undefined(out);
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return r;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}
#define GC_WRAPPER(name, op) /* [GC:] GC operation wrapper. */                                                                                    \
    static FVM_Result name(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)                              \
    {                                                                                                                                             \
        return gc_op(c,                                                                                                                           \
                     n,                                                                                                                           \
                     a,                                                                                                                           \
                     out, /* [GC:] GC operation wrapper. */                                                                                       \
                     op); /* [GC:] Возвращаем результат операции сборщика или защиты корней. */ \
    }
/* Dispatch the requested collector operation through the shared GC bridge. */
/* [GC:] Описываем или используем состояние сборщика и его активные корни. */
GC_WRAPPER(gc_collect, 0)
/* Dispatch the requested collector operation through the shared GC bridge. */
/* [GC:] Описываем или используем состояние сборщика и его активные корни. */
GC_WRAPPER(gc_step, 1)
/* Dispatch the requested collector operation through the shared GC bridge. */
/* [GC:] Работаем с выбранным режимом планирования сборки. */
GC_WRAPPER(gc_mode, 2)
/* Dispatch the requested collector operation through the shared GC bridge. */
/* [GC:] Описываем или используем состояние сборщика и его активные корни. */
GC_WRAPPER(gc_state, 3)
/* Dispatch the requested collector operation through the shared GC bridge. */
/* [GC:] Описываем или используем состояние сборщика и его активные корни. */
GC_WRAPPER(gc_count, 4)


/* Define ChannelWaitScope struct and its representation. */
struct ChannelWaitScope
{
    void *wait;
    FVM_Channel *channel;
    int sending;


    /* Wait for Channel Scope. */
    ChannelWaitScope() : wait(0), channel(0), sending(0)
    {
    }


    /* Release the resources owned by this ChannelWaitScope instance. */
    ~ChannelWaitScope()
    {
        if (channel)
        {
            fvm_channel_poll_wait_end(channel, sending);
        }
        fvm_debug_channel_wait_end(wait);
    }


    /* Compute and return record. */
    bool record(FVM_Context *c, FVM_Channel *ch, int sending)
    {
        if (!wait)
        {
            wait = fvm_debug_channel_wait_begin(c, ch, sending);
            if (wait)
            {
                channel = ch;
                this->sending = sending;
                fvm_channel_poll_wait_begin(channel, sending);
            }
        }
        return wait != 0;
    }
};


/* Compute and return channel op. */
static FVM_Result
channel_op(FVM_Context *c, FVM_Object *self, unsigned int n, const FVM_Value *a, FVM_Value *out, int op)
{
    if (self->resource_kind != CHANNEL || !self->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Channel *ch = (FVM_Channel *)self->resource;
    ChannelWaitScope wait;
    FVM_Result r;
    unsigned long capacity;
    size_t pending;
    int ready;
    FVM_Value v;
    if (op == 0)
    {
        const int mode = fvm_channel_as_mode(n, a, 1);
        if (mode < 0)
        {
            return FVM_INVALID_ARGUMENT;
        }
        do
        {
            r = fvm_channel_send_value(c, ch, &a[0], 0);
            if (r == FVM_NOT_FOUND && !mode && !stopped(c))
            {
                if (!wait.record(c, ch, 1))
                {
                    return FVM_OUT_OF_MEMORY;
                }
                fvm_port_thread_sleep_us(1000);
            }
            else
            {
                break;
            }
        } while (true);
        if (r == FVM_NOT_FOUND && stopped(c))
        {
            fvm_resource_fault(c,
                               FVM_RESOURCE_CANCELLED,
                               fvm_channel_identity(ch),
                               "channel.send",
                               fvm_channel_remote_address(ch));
            return FVM_ERROR;
        }
        if (mode && r == FVM_NOT_FOUND)
        {
            fvm_value_boolean(out, 0);
            return FVM_OK;
        }
        fvm_value_boolean(out, r == FVM_OK);
        return r;
    }
    if (op == 2)
    {
        const int mode = fvm_channel_as_mode(n, a, 0);
        if (mode < 0)
        {
            return FVM_INVALID_ARGUMENT;
        }
        do
        {
            r = fvm_channel_recv_value(c, ch, &v, 0);
            int file = 0;
            fvm_channel_is_file(ch, &file);
            if (r == FVM_NOT_FOUND && !mode && file)
            {
                fvm_resource_fault(c, FVM_RESOURCE_IO, fvm_channel_identity(ch), "channel.recv", 0);
                return FVM_ERROR;
            }
            if (r == FVM_NOT_FOUND && !mode && !stopped(c))
            {
                if (!wait.record(c, ch, 0))
                {
                    return FVM_OUT_OF_MEMORY;
                }
                fvm_port_thread_sleep_us(1000);
            }
            else
            {
                break;
            }
        } while (true);
        if (r == FVM_NOT_FOUND && stopped(c))
        {
            fvm_resource_fault(c,
                               FVM_RESOURCE_CANCELLED,
                               fvm_channel_identity(ch),
                               "channel.recv",
                               fvm_channel_remote_address(ch));
            return FVM_ERROR;
        }
        if (r == FVM_NOT_FOUND && mode)
        {
            fvm_value_undefined(out);
            return FVM_OK;
        }
        if (r != FVM_OK)
        {
            return r;
        }
        *out = v;
        return FVM_OK;
    }
    if (op == 4)
    {
        if (n)
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_channel_close(ch);
        fvm_value_undefined(out);
        return FVM_OK;
    }
    if (op == 5)
    {
        if (n)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_channel_available(ch, &ready);
        fvm_value_boolean(out, ready);
        return r;
    }
    if (op == 6)
    {
        if (n)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_channel_pending(ch, &pending);
        fvm_value_number(out, (double)pending);
        return r;
    }
    if (op == FVM_CHANNEL_OP_WAIT_SENDERS || op == FVM_CHANNEL_OP_WAIT_RECVS ||
        op == FVM_CHANNEL_OP_WAIT_DIRECTIONS)
    {
        FVM_ChannelWaitState state;
        if (n)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_channel_wait_state(ch, &state);
        if (r != FVM_OK)
        {
            return r;
        }
        if (op == FVM_CHANNEL_OP_WAIT_SENDERS)
        {
            fvm_value_number(out, (double)state.waiting_senders);
        }
        else if (op == FVM_CHANNEL_OP_WAIT_RECVS)
        {
            fvm_value_number(out, (double)state.waiting_recvs);
        }
        else
        {
            fvm_value_number(out, (double)state.directions);
        }
        return FVM_OK;
    }
    if (n != 1 || !integer_arg(a[0], ULONG_MAX, &capacity) || (size_t)capacity != capacity)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    return fvm_channel_set_capacity(ch, (size_t)capacity);
}

#define CHANNEL_WRAPPER(name, op)                                                                                      \
    static FVM_Result name(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)  \
    {                                                                                                                  \
        return channel_op(c, s, n, a, out, op);                                                                        \
    }
/* Dispatch this channel method through the shared channel bridge. */
CHANNEL_WRAPPER(ch_send, 0)
/* Dispatch this channel method through the shared channel bridge. */
CHANNEL_WRAPPER(ch_recv, 2)
/* Dispatch this channel method through the shared channel bridge. */
CHANNEL_WRAPPER(ch_close, 4)
/* Dispatch this channel method through the shared channel bridge. */
CHANNEL_WRAPPER(ch_ready, 5)
/* Dispatch this channel method through the shared channel bridge. */
CHANNEL_WRAPPER(ch_pending, 6)
/* Dispatch this channel method through the shared channel bridge. */
CHANNEL_WRAPPER(ch_capacity, 7)
/* Observe send waiters without waiting for a peer or allocating an object. */
CHANNEL_WRAPPER(ch_wait_senders, FVM_CHANNEL_OP_WAIT_SENDERS)
/* Observe receive waiters, including cancellable ActionScript polling scopes. */
CHANNEL_WRAPPER(ch_wait_recvs, FVM_CHANNEL_OP_WAIT_RECVS)
/* Return SEND/RECEIVE bits; both may be present at the same time. */
CHANNEL_WRAPPER(ch_wait_directions, FVM_CHANNEL_OP_WAIT_DIRECTIONS)


/* Create channel. */
static FVM_Result
create_channel(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    unsigned long capacity = 0;
    FVM_Channel *ch = 0;
    FVM_Object *o = 0;
    FVM_Result r;
    if (c->channel_constructor && n <= 1)
    {
        return c->channel_constructor(c, 0, n, a, out, 0);
    }
    if (n == 2 && a[0].type == FVM_VALUE_STRING && a[0].string && fvm_value_string_size(a) == 3 &&
        !std::memcmp(a[0].string, "ref", 3))
    {
        return c->channel_constructor ? FVM_INVALID_ARGUMENT : fvm_create_ref_channel(c, a + 1, out);
    }
    if (n >= 1 && a[0].type == FVM_VALUE_STRING && a[0].string &&
        fvm_value_string_size(a) == sizeof("file") - 1 && !std::memcmp(a[0].string, "file", sizeof("file") - 1))
    {
        if ((n != 2 && n != 3) || a[1].type != FVM_VALUE_STRING || !a[1].string ||
            (n == 3 && (a[2].type != FVM_VALUE_STRING || !a[2].string)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t path_size = fvm_value_string_size(a + 1);
        const size_t mode_size = n == 3 ? fvm_value_string_size(a + 2) : 0;
        char mode[sizeof("rwo")];
        if (!path_size || std::memchr(a[1].string, 0, path_size) ||
            (n == 3 && (!mode_size || mode_size >= sizeof(mode) || std::memchr(a[2].string, 0, mode_size))))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (n == 3)
        {
            std::memcpy(mode, a[2].string, mode_size);
            mode[mode_size] = 0;
        }
        const fvm_detail::string path(a[1].string, path_size);
        r = fvm_channel_open_file_in(c, path.c_str(), n == 3 ? mode : 0, &ch);
    }
    else if (n == 2 && a[0].type == FVM_VALUE_STRING && a[1].type == FVM_VALUE_STRING && a[0].string && a[1].string &&
             !std::strcmp(a[0].string, "network"))
    {
        r = fvm_channel_open_network(c, a[1].string, &ch);
    }
    else
    {
        if (n > 1 || (n && (!integer_arg(a[0], ULONG_MAX, &capacity) || (size_t)capacity != capacity)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_channel_create(&ch);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    int file = 0;
    fvm_channel_is_file(ch, &file);
    if (!file)
    {
        fvm_channel_set_capacity(ch, (size_t)capacity);
    }
    r = fvm_extensions_wrap_channel(c, ch, &o);
    fvm_channel_release(ch);
    if (r == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = o;
    }
    return r;
}

/* Returning the attached value lets script assignment preserve primitive metadata. */


/* Compute and return meta attach. */
static FVM_Result meta_attach(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    if (n != 2 || (a[1].type != FVM_VALUE_OBJECT && a[1].type != FVM_VALUE_NULL && a[1].type != FVM_VALUE_UNDEFINED))
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Value value = a[0];
    FVM_Result result = fvm_value_set_metatable(c, &value, a[1].type == FVM_VALUE_OBJECT ? a[1].object : 0);
    if (result == FVM_OK)
    {
        *out = value;
    }
    return result;
}


/* Read meta. */
static FVM_Result meta_get(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    if (n != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *meta = 0;
    FVM_Result result = fvm_value_get_metatable(c, a, &meta);
    fvm_value_undefined(out);
    if (meta)
    {
        out->type = FVM_VALUE_OBJECT;
        out->object = meta;
    }
    return result;
}


/* Compute and return worker op. */
static FVM_Result worker_op(FVM_Context *c, FVM_Object *s, unsigned int n, FVM_Value *out, int op)
{
    if (n || s->resource_kind != WORKER || !s->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Worker *w = ((ScriptTask *)s->resource)->handle;
    FVM_Result r;
    FVM_Value v;
    FVM_WorkerState state;
    if (op == 0)
    {
        fvm_value_undefined(out);
        return fvm_worker_start(w);
    }
    if (op == 1)
    {
        fvm_value_undefined(out);
        return fvm_worker_stop(w);
    }
    if (op == 2)
    {
        r = fvm_worker_state(w, &state);
        fvm_value_number(out, (double)state);
        return r;
    }
    if (op == 3 && c->worker)
    {
        fvm_worker_start(w);
        while ((r = fvm_worker_result(w, &v)) == FVM_NOT_FOUND)
        {
            if (stopped(c))
            {
                fvm_worker_stop(w);
                return FVM_ERROR;
            }
            fvm_port_thread_sleep_us(1000);
        }
    }
    r = op == 3 ? fvm_worker_join(w, &v) : fvm_worker_result(w, &v);
    if (r == FVM_NOT_FOUND)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    if (r != FVM_OK)
    {
        return r;
    }
    if (s->resource_result_valid)
    {
        *out = s->resource_result;
        return FVM_OK;
    }
    ScriptTask *task = (ScriptTask *)s->resource;
    r = fvm_worker_record_read(c, task->output, &v);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    s->resource_result = v;
    s->resource_result_valid = true;
    fvm_worker_record_free(task->output);
    task->output = 0;
    *out = v;
    return FVM_OK;
}

#define WORKER_WRAPPER(name, op)                                                                                       \
    static FVM_Result name(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *, FVM_Value *out, void *)   \
    {                                                                                                                  \
        return worker_op(c, s, n, out, op);                                                                            \
    }
/* Dispatch this worker method through the shared worker bridge. */
WORKER_WRAPPER(w_start, 0)
/* Dispatch this worker method through the shared worker bridge. */
WORKER_WRAPPER(w_stop, 1)
/* Dispatch this worker method through the shared worker bridge. */
WORKER_WRAPPER(w_state, 2)
/* Dispatch this worker method through the shared worker bridge. */
WORKER_WRAPPER(w_join, 3)
/* Dispatch this worker method through the shared worker bridge. */
WORKER_WRAPPER(w_ret, 4)


/* Compute and return worker id. */
static FVM_Result worker_id(FVM_Context *, FVM_Object *self, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n || self->resource_kind != WORKER || !self->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_number(out, (double)((ScriptTask *)self->resource)->identity);
    return FVM_OK;
}


/* Compute and return thread id. */
static FVM_Result thread_id(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_number(out, (double)c->identity);
    return FVM_OK;
}


/* Compute and return script worker. */
static FVM_Result script_worker(FVM_Context *c, const FVM_Value *in, FVM_Value *out, void *ud)
{
    ScriptTask *t = (ScriptTask *)ud;

    /* Computation / Вычисление и обновление состояния. */
    c->identity = t->identity;
    c->worker = t->handle;
    FVM_Result binding = fvm_context_set_broker(c, t->broker);
    if (binding != FVM_OK)
    {
        return binding;
    }
    if (t->standard_library)
    {
        FVM_Result r = fvm_standard_install(c);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (t->setup.movie_version)
    {
        FVM_Result status = fvm_primitive_activate_loaded(c);
        if (status != FVM_OK)
        {
            return status;
        }
        c->swf_info.version = t->setup.movie_version;
        c->swf_loaded = true;
    }
    try
    {
        c->script_functions = t->functions;
        c->debug_locations = t->locations;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result r = fvm_extensions_install(c);
    if (r != FVM_OK)
    {
        return r;
    }
    if (t->setup.install)
    {
        fvm_async_worker_setup(c, &t->setup);
        r = fvm_execution_set_mode(c, t->setup.mode, 0);
        if (r == FVM_OK)
        {
            r = t->setup.install(c, t->setup.state);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (t->shared)
    {
        FVM_Object *ch = 0;
        FVM_Value v;
        r = fvm_extensions_wrap_channel(c, t->shared, &ch);
        if (r != FVM_OK)
        {
            return r;
        }
        fvm_value_undefined(&v);
        v.type = FVM_VALUE_OBJECT;
        v.object = ch;
        r = fvm_set_global(c, "sharedChannel", &v);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    (void)in;
    FVM_Value argument, result;
    r = fvm_worker_record_read(c, t->input, &argument);
    fvm_worker_record_free(t->input);
    t->input = 0;
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_avm1_call(c, t->name.c_str(), 0, 1, &argument, &result);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Output / Вывод и передача результата. */
    r = fvm_worker_record_write(c, &result, &t->output);
    fvm_value_undefined(out);
    return r;
}


/* [GC:] EN: Copy name's compiled entry if the frontend installed a function
 * value instead of an AVM1 named declaration. Borrow the owner's lookup roots.
 * RU: Скопировать код name, если компилятор установил значение функции вместо
 * именованной декларации AVM1. Заимствовать корни поиска владельца. */
static FVM_Result compiled_worker_entry(FVM_Context *context, const char *name, FVM_ScriptFunction &entry)
{
    FVM_Value candidate;
    FVM_Result status = fvm_get_global(context, name, &candidate);
    if (status == FVM_OK && candidate.type == FVM_VALUE_UNDEFINED)
    {
        FVM_Object *root = 0;
        if (context->avm1_base_clip)
        {
            /* EN: Resolve the active display root, including the desktop player's imported movie.
             * RU: Найти корень активной сцены, включая импортированный фильм плеера. */
            FVM_Value path;
            fvm_value_string(&path, "/");
            status = fvm_movieclip_resolve_path(context, context->avm1_base_clip, path, &root);
        }
        else
        {
            fvm_swf_root(context, &root);
        }
        if (status == FVM_OK && root)
        {
            status = fvm_object_get(context, root, name, &candidate);
        }
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (candidate.type != FVM_VALUE_OBJECT || candidate.object->resource_kind != FVM_RESOURCE_SCRIPT_FUNCTION)
    {
        return FVM_NOT_FOUND;
    }
    if (candidate.object->script_body.callback)
    {
        return FVM_UNSUPPORTED;
    }
    return fvm_function_snapshot(context, candidate.object, entry);
}


/* Run worker. */
static FVM_Result run_worker(FVM_Context *c, unsigned int n, const FVM_Value *a, FVM_Value *out, bool suspended)
{
    /* EN: An exclusive mount requires a host adapter for the worker namespace.
     * RU: Исключительное подключение требует адаптера пространства имён потока. */
    if (fvm_filesystem_exclusive(c) && !c->async_setup.install)
    {
        return FVM_UNSUPPORTED;
    }
    if (n < 1 || n > 3 || a[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (n == 3 && (a[2].type != FVM_VALUE_OBJECT || a[2].object->resource_kind != CHANNEL))
    {
        return FVM_INVALID_ARGUMENT;
    }
    ScriptTask *t = 0;
    try
    {
        t = new ScriptTask;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!t->identity)
    {
        delete t;
        return FVM_ERROR;
    }
    t->setup = c->async_setup;
    t->setup.mode = c->execution_mode.mode;
    t->setup.movie_version = c->swf_loaded ? c->swf_info.version : 0;
    try
    {
        t->name = a[0].string;
        t->locations = c->debug_locations;
        t->functions = c->script_functions;
        if (t->functions.find(t->name) == t->functions.end())
        {
            FVM_ScriptFunction entry;
            FVM_Result status = compiled_worker_entry(c, t->name.c_str(), entry);
            if (status != FVM_OK)
            {
                delete t;
                return status;
            }
            t->functions[t->name] = entry;
        }
    }
    catch (...)
    {
        delete t;
        return FVM_OUT_OF_MEMORY;
    }
    if (n == 3)
    {
        t->shared = (FVM_Channel *)a[2].object->resource;
        FVM_Result r = fvm_channel_retain(t->shared);
        if (r != FVM_OK)
        {
            delete t;
            return r;
        }
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Value in, argument;
    fvm_value_undefined(&in);
    argument = in;
    if (n >= 2)
    {
        argument = a[1];
    }
    FVM_Result r = fvm_worker_record_write(c, &argument, &t->input);
    if (r != FVM_OK)
    {
        release_worker(t);
        return r;
    }
    if (c->broker)
    {
        r = fvm_broker_retain(c->broker);
        if (r != FVM_OK)
        {
            release_worker(t);
            return r;
        }
        t->broker = c->broker;
    }
    r = fvm_worker_run_suspended(&c->runtime->config, script_worker, &in, t, &t->handle);
    if (r != FVM_OK)
    {
        release_worker(t);
        return r;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *o = 0;
    r = fvm_object_create(c, &o);
    if (r != FVM_OK)
    {
        release_worker(t);
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    t->standard_library = c->standard_library;
    o->resource = t;
    o->resource_kind = WORKER;
    o->release_resource = release_worker;
    try
    {
        method(o, "start", w_start, 0);
        method(o, "stop", w_stop, 1);
        method(o, "state", w_state, 2);
        method(o, "join", w_join, 3);
        method(o, "ret", w_ret, 4);
        r = fvm_object_define_accessor_rooted(c, o, "id", worker_id, 0, 0, 0);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!suspended)
    {
        fvm_worker_start(t->handle);
    }
    fvm_value_undefined(out);

    /* Computation / Вычисление и обновление состояния. */
    out->type = FVM_VALUE_OBJECT;
    out->object = o;
    return FVM_OK;
}


/* Run the current value. */
static FVM_Result run(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    return run_worker(c, n, a, out, false);
}


/* Run suspended. */
static FVM_Result
run_suspended(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    return run_worker(c, n, a, out, true);
}


/* Compute and return stop requested. */
static FVM_Result
stop_requested(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_boolean(out, stopped(c));
    return FVM_OK;
}


/* Sleep for op. */
static FVM_Result sleep_op(FVM_Context *c, unsigned int n, const FVM_Value *a, FVM_Value *out, unsigned long scale)
{
    if (n != 1 || a[0].type != FVM_VALUE_NUMBER || !(a[0].number >= 0) || a[0].number >= (double)(ULONG_MAX / scale))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long us = (unsigned long)(a[0].number * scale);
    while (us && !stopped(c))
    {
        unsigned long chunk = us > 1000UL ? 1000UL : us;
        fvm_port_thread_sleep_us(chunk);
        us -= chunk;
    }
    fvm_value_undefined(out);
    return stopped(c) ? FVM_ERROR : FVM_OK;
}


/* Sleep for the current value. */
static FVM_Result sleep(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    return sleep_op(c, n, a, out, 1000000UL);
}


/* Compute and return sleepms. */
static FVM_Result sleepms(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    return sleep_op(c, n, a, out, 1000UL);
}


/* Compute and return sleepus. */
static FVM_Result sleepus(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    return sleep_op(c, n, a, out, 1UL);
}


/* Join the current value. */
static FVM_Result join(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    if (!n)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < n; ++i)
    {
        if (a[i].type != FVM_VALUE_OBJECT || a[i].object->resource_kind != WORKER)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (unsigned int j = 0; j < i; ++j)
        {
            if (a[i].object == a[j].object)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    if (n == 1)
    {
        return worker_op(c, a[0].object, 0, out, 3);
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *results = 0;
    FVM_Result first = fvm_object_create(c, &results);
    if (first != FVM_OK)
    {
        return first;
    }
    for (unsigned int i = 0; i < n; ++i)
    {
        FVM_Value v;
        fvm_value_undefined(&v);
        FVM_Result r = worker_op(c, a[i].object, 0, &v, 3);
        if (first == FVM_OK && r != FVM_OK)
        {
            first = r;
        }
        r = fvm_table_set_index(c, results, i, &v);
        if (first == FVM_OK && r != FVM_OK)
        {
            first = r;
        }
    }
    fvm_value_undefined(out);

    /* Computation / Вычисление и обновление состояния. */
    out->type = FVM_VALUE_OBJECT;
    out->object = results;
    return first;
}
} // namespace


/* Compute and return extensions wrap channel. */
extern "C" FVM_Result fvm_extensions_wrap_channel(FVM_Context *c, FVM_Channel *ch, FVM_Object **out)
{
    if (!c || !ch || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    for (size_t i = 0; i < c->objects.size(); ++i)
    {
        if (c->objects[i]->resource_kind == CHANNEL && c->objects[i]->resource == ch)
        {
            *out = c->objects[i];
            return FVM_OK;
        }
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *o = 0;
    FVM_Result r = fvm_object_create(c, &o);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_channel_retain(ch);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    o->resource = ch;
    o->resource_origin = c->identity;
    const char *path = fvm_channel_file_path(ch);

    /* Computation / Вычисление и обновление состояния. */
    o->resource_kind = CHANNEL;
    o->release_resource = release_channel;
    try
    {
        if (path)
        {
            o->resource_path = path;
        }
        method(o, "send", ch_send, 0);
        method(o, "recv", ch_recv, 2);
        method(o, "close", ch_close, 4);
        method(o, "ready", ch_ready, 5);
        method(o, "pending", ch_pending, 6);
        method(o, "capacity", ch_capacity, 7);
        method(o, "waitingSenders", ch_wait_senders, FVM_CHANNEL_OP_WAIT_SENDERS);
        method(o, "waitingRecvs", ch_wait_recvs, FVM_CHANNEL_OP_WAIT_RECVS);
        method(o, "waitDirections", ch_wait_directions, FVM_CHANNEL_OP_WAIT_DIRECTIONS);
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    *out = o;
    return FVM_OK;
}

namespace
{


/* Release mutex. */
void release_mutex(void *p)
{
    fvm_mutex_release((FVM_Mutex *)p);
}


/* Compute and return mutex state. */
FVM_Result mutex_state(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n || s->resource_kind != FVM_RESOURCE_MUTEX || !s->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    int state = 0;
    FVM_Result r = fvm_mutex_touch_context(c, (FVM_Mutex *)s->resource, &state);
    fvm_value_number(out, state);
    if (r == FVM_ERROR)
    {
        fvm_resource_fault(c,
                           FVM_RESOURCE_CLOSED,
                           fvm_mutex_identity((FVM_Mutex *)s->resource),
                           "mutex.touch",
                           fvm_mutex_remote_address((FVM_Mutex *)s->resource));
    }
    if (r == FVM_ERROR)
    {
        fvm_debug_resource_error(c,
                                 fvm_mutex_identity((FVM_Mutex *)s->resource),
                                 "mutex.touch",
                                 fvm_mutex_remote_address((FVM_Mutex *)s->resource));
    }
    return r;
}


/* Compute and return mutex origin. */
FVM_Result mutex_origin(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n || s->resource_kind != FVM_RESOURCE_MUTEX || !s->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *address = fvm_mutex_remote_address((FVM_Mutex *)s->resource);
    if (address)
    {
        return fvm_value_string(out, address);
    }
    unsigned long origin = fvm_mutex_origin((FVM_Mutex *)s->resource);
    if (origin == c->identity)
    {
        return fvm_value_string(out, "this");
    }
    fvm_value_number(out, (double)origin);
    return FVM_OK;
}


/* Update mutex. */
FVM_Result mutex_set(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n || s->resource_kind != FVM_RESOURCE_MUTEX || !s->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Result r = fvm_mutex_set(c, (FVM_Mutex *)s->resource, 1);
    fvm_value_boolean(out, r == FVM_OK);
    return r;
}


/* Reset mutex. */
FVM_Result mutex_reset(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n || s->resource_kind != FVM_RESOURCE_MUTEX || !s->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Result r = fvm_mutex_reset(c, (FVM_Mutex *)s->resource);
    fvm_value_boolean(out, r == FVM_OK);
    return r;
}


/* Close mutex. */
FVM_Result mutex_close(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n || s->resource_kind != FVM_RESOURCE_MUTEX || !s->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result r = fvm_mutex_close((FVM_Mutex *)s->resource);
    if (r == FVM_ERROR)
    {
        fvm_debug_resource_error(c,
                                 fvm_mutex_identity((FVM_Mutex *)s->resource),
                                 "mutex.close",
                                 fvm_mutex_remote_address((FVM_Mutex *)s->resource));
    }
    fvm_value_undefined(out);
    return r;
}


/* Compute and return mutex touch. */
FVM_Result mutex_touch(FVM_Context *c, FVM_Object *s, unsigned int n, const FVM_Value *a, FVM_Value *out, void *u)
{
    FVM_Result r = mutex_state(c, s, n, a, out, u);
    if (r == FVM_OK)
    {
        fvm_value_boolean(out, out->number != 0);
    }
    return r;
}


/* Create mutex. */
FVM_Result mutex_new(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Mutex *m = 0;
    FVM_Object *o = 0;
    FVM_Result r = fvm_mutex_create(c, &m);
    if (r == FVM_OK)
    {
        r = fvm_extensions_wrap_mutex(c, m, &o);
    }
    fvm_mutex_release(m);
    if (r == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = o;
    }
    return r;
}


/* Compute and return mutex list. */
FVM_Result mutex_list(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *, FVM_Value *out, void *)
{
    if (n)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *list = 0;
    FVM_Result r = fvm_object_create(c, &list);
    if (r != FVM_OK)
    {
        return r;
    }
    try
    {
        unsigned long count = 0;
        for (size_t i = 0; i < c->objects.size(); ++i)
        {
            FVM_Object *o = c->objects[i];
            if (o->resource_kind == FVM_RESOURCE_MUTEX && o->resource)
            {
                FVM_Value v;
                fvm_value_undefined(&v);
                v.type = FVM_VALUE_OBJECT;
                v.object = o;
                list->indexed[count++] = v;
            }
        }
        FVM_Value length;
        fvm_value_number(&length, count);
        list->properties["length"] = length;
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = list;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
} // namespace


/* Compute and return extensions wrap mutex. */
extern "C" FVM_Result fvm_extensions_wrap_mutex(FVM_Context *c, FVM_Mutex *m, FVM_Object **out)
{
    if (!c || !m || !out || c->destroying)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    /* Repeated receipt in one interpreter preserves wrapper identity. */
    for (size_t i = 0; i < c->objects.size(); ++i)
    {
        if (c->objects[i]->resource_kind == FVM_RESOURCE_MUTEX && c->objects[i]->resource == m)
        {
            *out = c->objects[i];
            return FVM_OK;
        }
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *o = 0;
    FVM_Result r = fvm_object_create(c, &o);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_mutex_retain(m);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    o->resource_kind = FVM_RESOURCE_MUTEX;
    o->resource = m;
    o->release_resource = release_mutex;
    try
    {
        method(o, "set", mutex_set, 0);
        method(o, "reset", mutex_reset, 0);
        method(o, "touch", mutex_touch, 0);
        method(o, "close", mutex_close, 0);
        r = fvm_object_define_accessor_rooted(c, o, "state", mutex_state, 0, 0, 0);
        if (r == FVM_OK)
        {
            r = fvm_object_define_accessor_rooted(c, o, "origin", mutex_origin, 0, 0, 0);
        }
    }
    catch (...)
    {
        r = FVM_OUT_OF_MEMORY;
    }
    if (r == FVM_OK)
    {
        *out = o;
    }
    return r;
}


/* Compute and return extensions install. */
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
extern "C" FVM_Result fvm_extensions_install(FVM_Context *c)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!c || c->destroying)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    const char *names[5] = {"gc", "thread", "channel", "metatable", "mutex"};
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Object *objects[5];
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Value v;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    int existing = 0;
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (int i = 0; i < 5; ++i)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        if (c->global->properties.find(names[i]) != c->global->properties.end())
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            v = c->global->properties.find(names[i])->second;
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (v.type != FVM_VALUE_OBJECT ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                v.object->resource_kind != (i == 4 ? 9 : (i == 3 ? 7 : GC_NAMESPACE + i)))
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return FVM_INVALID_ARGUMENT;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            ++existing;
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (existing)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return existing == 5 ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    try
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
        for (int i = 0; i < 5; ++i)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Result r = fvm_object_create(c, &objects[i]);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (r != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return r;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            objects[i]->resource_kind = i == 4 ? 9 : (i == 3 ? 7 : GC_NAMESPACE + i);
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
        method(objects[0], "collect", gc_collect, 0, true);
        /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
        method(objects[0], "step", gc_step, 1, true);
        /* [GC:] Работаем с выбранным режимом планирования сборки. */
        method(objects[0], "mode", gc_mode, 2, true);
        /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
        method(objects[0], "state", gc_state, 3, true);
        /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
        method(objects[0], "count", gc_count, 4, true);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        method(objects[1], "id", thread_id, 0);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        method(objects[1], "run", run, 0);
        method(objects[1], "runSuspended", run_suspended, 1);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        method(objects[1], "join", join, 2);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        method(objects[1], "stopRequested", stop_requested, 3);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        method(objects[1], "sleep", sleep, 4);
        method(objects[1], "sleepMs", sleepms, 5);
        method(objects[1], "sleepUs", sleepus, 6);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        fvm_value_number(&v, FVM_CHANNEL_NOWAIT);
        objects[2]->properties["NOWAIT"] = v;
        fvm_value_number(&v, FVM_CHANNEL_COPY);
        objects[2]->properties["COPY"] = v;
        fvm_value_number(&v, FVM_CHANNEL_SRECORD);
        objects[2]->properties["SRECORD"] = v;
        fvm_value_number(&v, FVM_CHANNEL_SRECORD_DATA);
        objects[2]->properties["SRECORD_DATA"] = v;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        method(objects[3], "attach", meta_attach, 0);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        method(objects[3], "get", meta_get, 0);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        method(objects[4], "new", mutex_new, 0);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        method(objects[4], "list", mutex_list, 0);
        /* Build globals transactionally so allocation failures cannot leave partial installation.
         */
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        fvm_detail::map<fvm_detail::string, FVM_Value> globals = c->global->properties;
        /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
        for (int i = 0; i < 5; ++i)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            fvm_value_undefined(&v);
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            v.type = FVM_VALUE_OBJECT;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            v.object = objects[i];
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            globals[names[i]] = v;
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        if (fvm_property_find(c, globals, fvm_detail::string("Channel")) != globals.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *channel_class = 0;
        FVM_Result created = fvm_object_create(c, &channel_class);
        if (created != FVM_OK)
        {
            return created;
        }
        channel_class->constructable.callback = create_channel;
        fvm_value_undefined(&v);
        v.type = FVM_VALUE_OBJECT;
        v.object = channel_class;
        globals["Channel"] = v;
        c->global->properties.swap(globals);
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    catch (...)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return FVM_OK;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}
