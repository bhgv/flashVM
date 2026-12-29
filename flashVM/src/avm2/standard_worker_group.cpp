/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rooted local facades, bounded registry, native lifecycle and owner teardown.
 * RU: Удерживаемые локальные представления, реестр, цикл жизни и завершение владельца.
 */
#include "standard_message_channel.hpp"
#include "standard_sync.hpp"
#include "byte_array_shared.hpp"
#include "activation.hpp"
#include "library_values.hpp"
#include "service_events.hpp"
#include "vector_value.hpp"
#include "host_bindings.hpp"
#include "flashvm/gc.h"
#include "flashvm/swf.h"
#include "../core/object_root_scope.hpp"
#include <memory>

namespace fvm_avm2
{


/* EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
StandardWorkerRecord::StandardWorkerRecord(StandardWorkerGroup *owner, size_t id)
    : group(owner), index(id), phase(id ? StandardNew : StandardRunning), stop_requested(false),
      handle(0), config(), sandbox(FVM_AVM2_LOCAL_AUTO), profile(FVM_AVM2_API_AUTO), execution(FVM_EXECUTION_MANUAL), stats()
{
    stats.struct_size = sizeof(stats);
}


/* EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
StandardWorkerGroup::StandardWorkerGroup(size_t bound)
    : sync(fvm_port_sync_create()), shared_bytes(0), sync_count(0), channel_count(0), count(0), retained(0), limit(bound)
{
    for (size_t i = 0; i < StandardWorkerLimit; ++i)
    {
        records[i] = 0;
    }
    for (size_t i = 0; i < StandardChannelLimit; ++i)
    {
        channels[i] = 0;
    }
}


/* EN: Destroy only after all started records have joined.
 * RU: Уничтожать только после join всех запущенных записей. */
StandardWorkerGroup::~StandardWorkerGroup()
{
    for (size_t i = 0; i < count; ++i)
    {
        delete records[i];
    }
    for (size_t i = 0; i < channel_count; ++i)
    {
        delete channels[i];
    }
    for (size_t i = 0; i < sync_count; ++i)
    {
        delete sync_records[i];
    }
    if (shared_bytes)
    {
        shared_bytes->release();
    }
    if (sync)
    {
        fvm_port_sync_destroy(sync);
    }
}


/* EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
StandardWorkers::StandardWorkers(StandardWorkerGroup *owner, size_t id)
    : group(owner), current(id), domain(0)
{
    for (size_t i = 0; i < StandardWorkerLimit; ++i)
    {
        facades[i] = 0;
        reported[i] = StandardNew;
    }
    for (size_t i = 0; i < StandardSyncLimit; ++i)
    {
        sync_facades[i] = 0;
    }
    for (size_t i = 0; i < StandardChannelLimit; ++i)
    {
        channel_facades[i] = 0;
        channel_reported[i] = StandardChannelOpen;
    }
}


/* [GC:] EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
FVM_Result standard_worker_session(FVM_Context *context, StandardWorkers *&out)
{
    out = context->standard_workers;
    if (out)
    {
        return FVM_OK;
    }
    /* EN: A FlashVM extension task is not a standard primordial Worker.
     * RU: Задача расширения FlashVM не является стандартным первичным Worker. */
    if (context->worker)
    {
        return FVM_UNSUPPORTED;
    }
    std::auto_ptr<StandardWorkerGroup> group(new StandardWorkerGroup(byte_array_limit(context)));
    if (!group->sync)
    {
        return FVM_OUT_OF_MEMORY;
    }
    group->shared_bytes = new SharedByteArena(group->limit);
    if (!group->shared_bytes->ready())
    {
        return FVM_OUT_OF_MEMORY;
    }
    group->records[0] = new StandardWorkerRecord(group.get(), 0);
    group->count = 1;
    std::auto_ptr<StandardWorkers> session(new StandardWorkers(group.get(), 0));
    group.release();
    context->standard_workers = out = session.release();
    return FVM_OK;
}


/* [GC:] EN: Allocate an exact library value and pin it before publishing to a session slot.
 * RU: Создать точное библиотечное значение и удержать перед публикацией в сессии. */
FVM_Result standard_worker_local_facade(FVM_Context *context, GlobalNative id, FVM_Object *&slot, FVM_Value &out)
{
    if (!slot)
    {
        FVM_Value candidate;
        FVM_Result result = new_library_value(context, id, candidate);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope root(context, candidate.object);
        result = fvm_gc_pin(context, candidate.object);
        if (result != FVM_OK)
        {
            return result;
        }
        slot = candidate.object;
    }
    fvm_value_undefined(&out);
    out.type = FVM_VALUE_OBJECT;
    out.object = slot;
    return FVM_OK;
}


/* [GC:] EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
FVM_Result standard_worker_facade(FVM_Context *context, StandardWorkers &session, size_t index, FVM_Value &out)
{
    if (index >= StandardWorkerLimit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!session.facades[index])
    {
        StandardWorkerLock lock(*session.group);
        if (index >= session.group->count)
        {
            return FVM_NOT_FOUND;
        }
        session.reported[index] = standard_worker_phase(*session.group->records[index]);
    }
    return standard_worker_local_facade(context, NativeStandardWorker, session.facades[index], out);
}


/* [GC:] EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
FVM_Result standard_worker_domain(FVM_Context *context, StandardWorkers &session, FVM_Value &out)
{
    return standard_worker_local_facade(context, NativeStandardWorkerDomain, session.domain, out);
}


/* EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
StandardWorkerRecord *standard_worker_record(StandardWorkers &session, FVM_Object *object)
{
    StandardWorkerLock lock(*session.group);
    for (size_t i = 0; i < session.group->count; ++i)
    {
        if (session.facades[i] == object && object)
        {
            return session.group->records[i];
        }
    }
    return 0;
}


/* EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
StandardWorkerPhase standard_worker_phase(StandardWorkerRecord &record)
{
    if (record.handle && record.phase != StandardTerminated)
    {
        FVM_WorkerState native_state;
        if (fvm_worker_state(record.handle, &native_state) == FVM_OK &&
            (native_state == FVM_WORKER_FINISHED || native_state == FVM_WORKER_JOINED))
        {
            record.phase = StandardTerminated;
        }
    }
    return record.phase;
}


/* [GC:] EN/RU: See standard_workers.hpp. / См. standard_workers.hpp. */
FVM_Result poll_standard_workers(FVM_Context *context, int &pending)
{
    StandardWorkers *session = context->standard_workers;
    if (!session || context->player9_system_paused)
    {
        return FVM_OK;
    }
    for (size_t i = 1; i < StandardWorkerLimit; ++i)
    {
        FVM_Worker *finished = 0;
        StandardWorkerPhase phase;
        {
            StandardWorkerLock lock(*session->group);
            if (i >= session->group->count)
            {
                break;
            }
            StandardWorkerRecord &record = *session->group->records[i];
            phase = standard_worker_phase(record);
            if (record.handle)
            {
                FVM_WorkerState state;
                if (!session->current && fvm_worker_state(record.handle,&state) == FVM_OK &&
                    (state == FVM_WORKER_FINISHED || state == FVM_WORKER_JOINED))
                {
                    finished = record.handle;
                    record.handle = 0;
                    session->group->retained -= record.image.capacity();
                    Bytes empty;
                    empty.swap(record.image);
                }
                else
                {
                    pending = 1;
                }
            }
        }
        if (finished)
        {
            FVM_Value ignored;
            fvm_worker_join(finished, &ignored);
            fvm_worker_destroy(finished);
        }
        if (session->facades[i] && phase != session->reported[i])
        {
            session->reported[i] = phase;
            const FVM_Result status = service_event(*session->facades[i], NativeEvent, "workerState");
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    return poll_standard_channels(context, *session, pending);
}


/* [GC:] EN/RU: See standard_workers.hpp. / См. standard_workers.hpp. */
void close_standard_workers(FVM_Context *context)
{
    StandardWorkers *session = context->standard_workers;
    if (!session)
    {
        return;
    }
    context->standard_workers = 0;
    StandardWorkerGroup *group = session->group;
    if (!session->current)
    {
        FVM_Worker *handles[StandardWorkerLimit] = {0};
        {
            StandardWorkerLock lock(*group);
            for (size_t i = 1; i < group->count; ++i)
            {
                handles[i] = group->records[i]->handle;
                group->records[i]->handle = 0;
                group->records[i]->stop_requested = true;
                if (handles[i])
                {
                    fvm_worker_stop(handles[i]);
                }
            }
            fvm_port_sync_signal_all(group->sync);
        }
        /* EN: The callback may require the group lock to finish; never hold it through join.
         * RU: Callback может требовать lock для завершения; не удерживать его во время join. */
        for (size_t i = 1; i < group->count; ++i)
        {
            FVM_Worker *handle = handles[i];
            if (handle)
            {
                FVM_Value ignored;
                fvm_worker_join(handle, &ignored);
                fvm_worker_destroy(handle);
            }
        }
    }
    if (session->domain)
    {
        fvm_gc_unpin(context, session->domain);
    }
    for (size_t i = 0; i < StandardWorkerLimit; ++i)
    {
        if (session->facades[i])
        {
            fvm_gc_unpin(context, session->facades[i]);
        }
    }
    for (size_t i = 0; i < StandardChannelLimit; ++i)
    {
        if (session->channel_facades[i])
        {
            fvm_gc_unpin(context, session->channel_facades[i]);
        }
    }
    for (size_t i = 0; i < StandardSyncLimit; ++i)
    {
        if (session->sync_facades[i])
        {
            fvm_gc_unpin(context, session->sync_facades[i]);
        }
    }
    if (!session->current)
    {
        delete group;
    }
    delete session;
}


/* [GC:] EN/RU: See standard_workers.hpp. / См. standard_workers.hpp. */
void reset_standard_workers(FVM_Context *context)
{
    if (context->standard_workers && !context->standard_workers->current)
    {
        close_standard_workers(context);
    }
}
}
