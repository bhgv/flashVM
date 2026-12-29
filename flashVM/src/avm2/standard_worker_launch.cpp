/* Copyright (c) 2026 bhgv
 * [GC:] EN: Isolated SWF worker launch, cooperative owner-independent execution.
 * RU: Запуск изолированного SWF worker, кооперативное исполнение без кучи владельца.
 */
#include "movie_security.hpp"
#include "standard_worker_state.hpp"
#include "byte_array_shared.hpp"
#include "caller_api_level.hpp"
#include "library_values.hpp"
#include "host_bindings.hpp"
#include "../swf/decode.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "flashvm/timers.h"
#include "thread_port.h"
#include "monotonic_port.h"
#include <memory>

namespace fvm_avm2
{
/* EN: Native entry: the independent context runs its own initializers and ticks.
 * RU: Нативный вход: отдельный контекст исполняет свои инициализаторы и тики. */
static FVM_Result run_standard_worker(FVM_Context *context, const FVM_Value *, FVM_Value *out, void *data)
{
    StandardWorkerRecord &record = *static_cast<StandardWorkerRecord *>(data);
    FVM_Result result = FVM_OK;
    fvm_value_undefined(out);
    try
    {
        FVM_Worker *self = 0;
        int stopped = 0;
        result = fvm_worker_current(context, &self);
        if (result == FVM_OK)
        {
            result = fvm_worker_stop_requested(self, &stopped);
        }
        if (result == FVM_OK && !stopped)
        {
            context->standard_workers = new StandardWorkers(record.group, record.index);
            result = fvm_context_set_avm2_api_profile(context, record.profile);
            if (result == FVM_OK)
            {
                result = fvm_context_set_avm2_local_sandbox(context, record.sandbox);
            }
            if (result == FVM_OK)
            {
                result = fvm_execution_set_mode(context, record.execution, 0);
            }
            if (result == FVM_OK)
            {
                result = fvm_standard_install(context);
            }
            if (result == FVM_OK)
            {
                result = fvm_load_memory(context, record.image.begin(), record.image.size());
            }
            {
                StandardWorkerLock lock(*record.group);
                record.group->retained -= record.image.capacity();
                Bytes empty;
                empty.swap(record.image);
            }
            FVM_Object *root = 0;
            if (result == FVM_OK)
            {
                result = fvm_swf_root_ex(context, FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &root);
            }
            if (result == FVM_OK)
            {
                result = fvm_movieclip_advance(context, root, 1);
            }
            if (result == FVM_OK)
            {
                StandardWorkerLock lock(*record.group);
                record.phase = StandardRunning;
            }
            double previous = 0;
            fvm_port_monotonic_ms(&previous);
            while (result == FVM_OK && fvm_worker_stop_requested(self, &stopped) == FVM_OK && !stopped)
            {
                double now = previous;
                if (fvm_port_monotonic_ms(&now) && now > previous)
                {
                    const double elapsed = now - previous;
                    result = fvm_advance(context, elapsed > 50.0 ? 50.0 : elapsed);
                    previous = now;
                }
                unsigned int delivered = 0;
                if (result == FVM_OK)
                {
                    result = fvm_timers_poll(context, &delivered);
                }
                if (result == FVM_OK)
                {
                    fvm_port_thread_sleep_us(StandardWorkerIdleUs);
                }
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    FVM_ExecutionStats stats = {};
    stats.struct_size = sizeof(stats);
    const FVM_Result measured = fvm_execution_get_stats(context, &stats);
    {
        StandardWorkerLock lock(*record.group);
        if (measured == FVM_OK)
        {
            record.stats = stats;
        }
        record.phase = StandardTerminated;
        fvm_port_sync_signal_all(record.group->sync);
    }
    return result;
}

/* [GC:] EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
FVM_Result standard_worker_create(Script &script, StandardWorkers &session, const FVM_Value &image, FVM_Value &out)
{
    FVM_Context *context = script.context;
    const ByteArray *bytes = byte_array(context, image);
    if (!bytes)
    {
        return raise_error(context, NativeTypeError, "Worker SWF must be a ByteArray", 1034);
    }
    if (session.current)
    {
        return raise_error(context, NativeIllegalOperationError, "Nested Worker creation is not supported", 1511);
    }
    size_t id;
    {
        StandardWorkerLock lock(*session.group);
        id = session.group->count;
        if (id == StandardWorkerLimit)
        {
            fvm_value_undefined(&out);
            out.type = FVM_VALUE_NULL;
            return FVM_OK;
        }
    }
    Bytes input;
    FVM_Result status = snapshot_byte_array(*bytes, script.work, session.group->limit, input);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    FVM_AVM2Movie plan;
    plan.api_profile = caller_api_level(context);
    Bytes decoded;
    status = fvm_swf_decode(input.begin(), input.size(), session.group->limit, decoded, &info, &plan);
    if (status == FVM_OUT_OF_MEMORY)
    {
        return status;
    }
    if (status != FVM_OK || !plan.enabled)
    {
        return raise_error(context, NativeArgumentError, "Worker requires a valid AVM2 SWF", 2004);
    }
    status = charge_byte_array(script, decoded.size());
    if (status != FVM_OK)
    {
        return status;
    }
    std::auto_ptr<StandardWorkerRecord> record(new StandardWorkerRecord(session.group, id));
    record->config = context->runtime->config;
    record->config.userdata = 0;
    record->profile = caller_api_level(context);
    /* EN: Carry restrictions into the isolated context without granting host
     * trust to an arbitrary worker byte image or copying any host callbacks.
     * RU: Перенести ограничения в отдельный контекст без доверия произвольным
     * байтам worker и без копирования обратных вызовов хоста. */
    const MovieSandbox sandbox = movie_sandbox(context);
    if (sandbox != LegacyLocal && sandbox != LegacyRemote)
    {
        record->sandbox = sandbox == LocalFile ? FVM_AVM2_LOCAL_FILE : FVM_AVM2_LOCAL_NETWORK;
    }
    FVM_ExecutionOptions options;
    options.struct_size = sizeof(options);
    status = fvm_execution_get_options(context, &options);
    if (status != FVM_OK)
    {
        return status;
    }
    record->execution = options.mode;
    decoded.swap(record->image);
    status = new_library_value(context, NativeStandardWorker, out);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, out.object);
    status = fvm_gc_pin(context, out.object);
    if (status != FVM_OK)
    {
        return status;
    }
    {
        StandardWorkerLock lock(*session.group);
        if (record->image.capacity() <= session.group->limit - session.group->retained &&
            session.group->count == id)
        {
            session.group->retained += record->image.capacity();
            session.group->records[id] = record.release();
            ++session.group->count;
            session.facades[id] = out.object;
            session.reported[id] = StandardNew;
            return FVM_OK;
        }
    }
    fvm_gc_unpin(context, out.object);
    fvm_value_undefined(&out);
    return FVM_OUT_OF_MEMORY;
}

/* EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
FVM_Result standard_worker_start(StandardWorkerRecord &record)
{
    StandardWorkerLock lock(*record.group);
    if (!record.index || standard_worker_phase(record) != StandardNew || record.handle)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Worker *handle = 0;
    FVM_Value input;
    fvm_value_undefined(&input);
    FVM_Result result = fvm_worker_run_suspended(&record.config, run_standard_worker, &input, &record, &handle);
    if (result == FVM_OK)
    {
        record.handle = handle;
        result = fvm_worker_start(handle);
    }
    return result;
}

/* EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
FVM_Result standard_worker_stop(StandardWorkerRecord &record, bool &stopped)
{
    StandardWorkerLock lock(*record.group);
    stopped = false;
    if (!record.index || !record.handle || record.stop_requested || standard_worker_phase(record) == StandardTerminated)
    {
        return FVM_OK;
    }
    const FVM_Result result = fvm_worker_stop(record.handle);
    if (result == FVM_OK)
    {
        stopped = record.stop_requested = true;
        fvm_port_sync_signal_all(record.group->sync);
    }
    return result;
}
}
