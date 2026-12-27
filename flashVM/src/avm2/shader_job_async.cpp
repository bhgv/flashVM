/* Copyright (c) 2026 bhgv
 * [GC:] EN: Slice queued ShaderJob runs on their owner thread only. Pin the
 * receiver and original target; release them on every terminal path.
 * RU: Исполнять ShaderJob порциями только в потоке владельца. Удерживать
 * получателя и исходную цель; освобождать их на каждом конечном пути.
 */
#include "shader_job_async.hpp"
#include "abc_ids.h"
#include "library_values.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "shader_job_run.hpp"
#include "service_events.hpp"
#include "bitmap.hpp"
#include "byte_array.hpp"
#include "loader_state.hpp"
#include "core_members.hpp"
#include "flashvm/gc.h"
#include <memory>


/* EN: Owner-private record, never transferred to a worker.
 * RU: Частная запись владельца, никогда не передаётся другому потоку. */
struct FVM_AsyncShaderJob
{
    FVM_AsyncShaderJob *next;      /* EN: FIFO successor; RU: следующий в FIFO. */
    FVM_Object &job;              /* EN: Receiver; RU: получатель. */
    fvm_avm2::ShaderJobRun run;   /* EN: Private execution; RU: частное исполнение. */
    bool job_pinned;              /* EN: Own receiver pin; RU: удержание получателя. */
    bool target_pinned;           /* EN: Own target pin; RU: удержание цели. */


    /* EN: Borrow receiver until explicitly pinned.
     * RU: Заимствовать получателя до явного удержания. */
    explicit FVM_AsyncShaderJob(FVM_Object &receiver) :
        next(0), job(receiver), job_pinned(false), target_pinned(false)
    {
    }


    /* EN: Drop acquired pins, even after incomplete preparation.
     * RU: Снять полученные удержания даже после незавершённой подготовки. */
    ~FVM_AsyncShaderJob()
    {
        if (target_pinned)
        {
            fvm_gc_unpin(job.owner, run.target().object);
        }
        if (job_pinned)
        {
            fvm_gc_unpin(job.owner, &job);
        }
    }
};


namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Append a detached record; ownership transfers to the queue.
 * RU: Добавить отдельную запись; владение переходит очереди. */
void append(FVM_Context *context, FVM_AsyncShaderJob *entry)
{
    entry->next = 0;
    if (context->shader_jobs_tail)
    {
        context->shader_jobs_tail->next = entry;
    }
    else
    {
        context->shader_jobs = entry;
    }
    context->shader_jobs_tail = entry;
}


/* EN: Unlink one record, return ownership to caller.
 * RU: Извлечь одну запись, передав владение вызывающему. */
FVM_AsyncShaderJob *unlink(FVM_Context *context, FVM_AsyncShaderJob *previous)
{
    FVM_AsyncShaderJob *entry = previous ? previous->next : context->shader_jobs;
    if (previous)
    {
        previous->next = entry->next;
    }
    else
    {
        context->shader_jobs = entry->next;
    }
    if (context->shader_jobs_tail == entry)
    {
        context->shader_jobs_tail = previous;
    }
    entry->next = 0;
    return entry;
}


/* EN: Prevent nested owner polls during completion callbacks.
 * RU: Предотвратить повторный вход опроса при обработке завершения. */
class PollScope
{
    FVM_Context *context_; /* EN: Owner during poll; RU: владелец при опросе. */

  public:

    /* EN: Enter the polling scope. / RU: Войти в область опроса. */
    explicit PollScope(FVM_Context *context) : context_(context)
    {
        context_->shader_jobs_polling = true;
    }


    /* EN: Restore polling flag even on errors.
     * RU: Восстановить флаг опроса даже при ошибках. */
    ~PollScope()
    {
        context_->shader_jobs_polling = false;
    }
};


/* [GC:] EN: Deliver exactly one typed completion event for the pinned target.
 * RU: Доставить одно типизированное событие завершения удержанной цели. */
FVM_Result complete(FVM_AsyncShaderJob &entry)
{
    const FVM_Value &target = entry.run.target();
    FVM_Context *context = entry.job.owner;
    const FVM_Value empty = object(0);
    const bool bitmap = bitmap_value_type(context, target) == BitmapDataType;
    const bool bytes = byte_array(context, target) != 0;
    return service_event(entry.job, NativeShaderEvent, "complete",
        bitmap ? &target : &empty, bytes ? &target : &empty, 0,
        !bitmap && !bytes ? &target : &empty);
}

}


/* EN/RU: See shader_job_async.hpp. / См. shader_job_async.hpp. */
bool shader_job_pending(const FVM_Object &job)
{
    for (const FVM_AsyncShaderJob *entry = job.owner->shader_jobs; entry; entry = entry->next)
    {
        if (&entry->job == &job)
        {
            return true;
        }
    }
    return false;
}


/* EN/RU: See shader_job_async.hpp. / См. shader_job_async.hpp. */
FVM_Result start_shader_job_async(FVM_Object &job)
{
    FVM_Context *context = job.owner;
    FVM_ObjectRootScope retained(context, &job);
    FVM_ExecutionWorkScope work(context);
    const size_t limit = byte_array_limit(context);
    size_t reserved = 0;
    for (const FVM_AsyncShaderJob *queued = context->shader_jobs; queued; queued = queued->next)
    {
        if (&queued->job == &job)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (queued->run.reservation() > limit - reserved)
        {
            return FVM_OUT_OF_MEMORY;
        }
        reserved += queued->run.reservation();
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
    }
    std::auto_ptr<FVM_AsyncShaderJob> entry(new FVM_AsyncShaderJob(job));
    FVM_Result status = entry->run.prepare(job, work, reserved);
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_gc_pin(context, &job);
    if (status != FVM_OK)
    {
        return status;
    }
    entry->job_pinned = true;
    status = fvm_gc_pin(context, entry->run.target().object);
    if (status != FVM_OK)
    {
        return status;
    }
    entry->target_pinned = true;
    append(context, entry.release());
    job.indexed[LibraryFifth] = number(0);
    return FVM_OK;
}


/* EN/RU: See shader_job_async.hpp. / См. shader_job_async.hpp. */
void cancel_shader_job_async(FVM_Object &job)
{
    FVM_Context *context = job.owner;
    FVM_AsyncShaderJob *previous = 0;
    for (FVM_AsyncShaderJob *entry = context->shader_jobs; entry; entry = entry->next)
    {
        if (&entry->job == &job)
        {
            delete unlink(context, previous);
            return;
        }
        previous = entry;
    }
}


/* EN/RU: See shader_job_async.hpp. / См. shader_job_async.hpp. */
FVM_Result poll_shader_jobs(FVM_Context *context, FVM_ExecutionWorkScope &work)
{
    if (!context || !context->shader_jobs || context->shader_jobs_polling || context->player9_system_paused)
    {
        return FVM_OK;
    }
    PollScope scope(context);
    std::auto_ptr<FVM_AsyncShaderJob> entry(unlink(context, 0));
    FVM_Result status = entry->run.advance(work, 64);
    if (status != FVM_OK)
    {
        return status;
    }
    if (entry->run.remaining())
    {
        entry->job.indexed[LibraryFifth] = number(entry->run.progress());
        append(context, entry.release());
        return FVM_OK;
    }
    status = entry->run.publish(context, work);
    if (status != FVM_OK)
    {
        return status;
    }
    entry->job.indexed[LibraryFifth] = number(1);
    /* EN: Already unlinked; completion code may start the same receiver again.
     * RU: Запись уже извлечена; обработчик может снова запустить получателя. */
    return complete(*entry);
}


/* EN/RU: See shader_job_async.hpp. / См. shader_job_async.hpp. */
void clear_shader_jobs(FVM_Context *context)
{
    while (context->shader_jobs)
    {
        delete unlink(context, 0);
    }
}
}
