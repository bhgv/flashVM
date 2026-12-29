/* Copyright (c) 2026 bhgv
 * [GC:] EN: Run deferred AS3 loads from VFS or memory and publish their lifecycle.
 * RU: Исполнять отложенные загрузки AS3 из VFS или памяти и доставлять их события.
 */
#include "movie_security.hpp"
#include "loader.hpp"
#include "loader_security.hpp"
#include "loader_info.hpp"
#include "url_request.hpp"
#include "loader_content.hpp"
#include "loader_job.hpp"
#include "loader_scope.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "activation.hpp"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include <new>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
typedef fvm_detail::vector<FVM_Object *> LoadQueue; /* Rooted by the context or current batch. */


/* EN: Prevent a nested pump from advancing other Loader jobs during first-frame execution.
 * RU: Запретить вложенному циклу обрабатывать другие запросы во время первого кадра. */
class LoaderPump
{
    FVM_Context *context_; /* Owner running deferred VFS work. */

  public:


    /* EN: Mark context active for the whole batch. RU: Отметить context активным на всю порцию. */
    explicit LoaderPump(FVM_Context *context) : context_(context)
    {
        context_->avm2_loading = true;
    }


    /* EN: Clear the flag after the batch. RU: Снять признак после порции. */
    ~LoaderPump()
    {
        context_->avm2_loading = false;
    }
};


/* EN: Remove stale entries while keeping submission order for the remaining operations.
 * RU: Удалить устаревшие записи с сохранением порядка оставшихся операций. */
void prune(LoadQueue &queue)
{
    bool live[FVM_AVM2_LOADER_QUEUE_LIMIT];
    for (size_t i = 0; i < queue.size(); ++i)
    {
        live[i] = current_load_job(queue[i]);
    }
    size_t kept = 0;
    for (size_t i = 0; i < queue.size(); ++i)
    {
        if (live[i])
        {
            queue[kept++] = queue[i];
        }
        else
        {
            release_load_job(queue[i]);
        }
    }
    queue.resize(kept);
}


}


/* [GC:] EN/RU: See loader_job.hpp. / См. loader_job.hpp. */
FVM_Result enqueue_load(Script &script, FVM_Object *info, const FVM_Value &input, FVM_Object *target,
                       LoadKind kind)
{
    /* EN: A byte snapshot or unload does not open a file. Check URL jobs
     * before changing the queue, detaching content or invoking a provider.
     * RU: Снимок байтов и выгрузка не открывают файл. Проверить URL до
     * изменения очереди, отсоединения содержимого и вызова провайдера. */
    if (input.type == FVM_VALUE_STRING)
    {
        const FVM_Result access = check_movie_access(script.context, true);
        if (access != FVM_OK)
        {
            return access;
        }
    }
    LoadQueue &queue = script.context->avm2_loads;
    prune(queue);
    if (!loader_scope_active(script.movie.resource))
    {
        return FVM_ERROR;
    }
    const unsigned long slot = load_job_slot(kind);
    FVM_Object *previous = load_object(info, slot);
    size_t position = 0;
    while (position < queue.size() && queue[position] != previous)
    {
        ++position;
    }
    if (queue.size() >= FVM_AVM2_LOADER_QUEUE_LIMIT && position == queue.size())
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *job = 0;
    const FVM_Result result = fvm_object_create(script.context, &job);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope keep_job(script.context, job);
    job->indexed[JobKind] = number(kind);
    fvm_value_boolean(&job->indexed[JobOpened], false);
    job->indexed[JobDomain] = object(script.movie.resource);
    job->indexed[JobInfo] = object(info);
    job->indexed[JobInput] = input;
    job->indexed[JobTarget] = object(target);
    fvm_value_boolean(&job->indexed[JobActive], false);
    FVM_ObjectRootScope keep_previous(script.context, previous);
    if (position == queue.size())
    {
        queue.push_back(job);
    }
    else
    {
        for (size_t i = position + 1; i < queue.size(); ++i)
        {
            queue[i - 1] = queue[i];
        }
        queue.back() = job;
    }
    info->indexed[slot] = object(job);
    if (previous)
    {
        release_load_job(previous);
    }
    return FVM_OK;
}

namespace
{


/* [GC:] EN: Queue a URL replacement in target, then clear the previous content.
 * Deliver removal and unload within the active script's shared budget and depth.
 * RU: Поставить замену по URL в домене target и сбросить прежнее содержимое.
 * Доставить удаление и выгрузку с бюджетом и глубиной активного скрипта. */
FVM_Result load_url(Script &script, FVM_Object *info, const FVM_Value &url, FVM_Object *target,
                    size_t available, unsigned int depth)
{
    FVM_Result result = enqueue_load(script, info, url, target);
    if (result != FVM_OK || load_slot(info, InfoRemoving).boolean)
    {
        return result;
    }
    FVM_Object *job = load_object(info, InfoJob);
    if (!job)
    {
        return FVM_OK;
    }
    FVM_ObjectRootScope retained(script.context, job);
    const bool had_content = load_object(info, InfoContent) != 0;
    result = detach_load_content(info, &script.work, available, depth);
    if (result == FVM_OK && had_content)
    {
        result = loader_dispatch(info, LoadUnload, 0, 0, script.work, available, depth);
    }
    if (result != FVM_OK)
    {
        release_load_job(job);
    }
    return result;
}


/* [GC:] EN: Queue a snapshot of the entire ByteArray with the caller's work limit.
 * RU: Поставить в очередь снимок всего ByteArray с учётом бюджета работы. */
FVM_Result enqueue_bytes(Script &script, FVM_Object *info, const FVM_Value &input, FVM_Object *target)
{
    const ByteArray *bytes = byte_array(script.context, input);
    if (!bytes)
    {
        return raise_error(script.context, NativeArgumentError, "Loader.loadBytes requires a nonempty ByteArray", 0);
    }
    const unsigned int encoding = bytes->encoding;
    Bytes detached;
    FVM_Result result = snapshot_byte_array(*bytes, script.work, byte_array_limit(script), detached);
    if (result != FVM_OK)
    {
        return result;
    }
    if (detached.empty())
    {
        return raise_error(script.context, NativeArgumentError, "Loader.loadBytes requires a nonempty ByteArray", 0);
    }
    result = check_loader_bytes_policy(script.context, detached.begin(), detached.size());
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value snapshot;
    result = new_byte_array(script.context, encoding, snapshot);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(script.context, snapshot.object);
    local_byte_array(script.context, snapshot)->data.swap(detached);
    return enqueue_load(script, info, snapshot, target);
}


}


/* EN: Select the application domain from the optional context in args[1].
 * For from_bytes only that domain applies. URL loading rejects unsupported
 * policy-file and security-domain options before queueing work.
 * RU: Выбрать домен приложения из необязательного контекста args[1].
 * Для from_bytes применяется только этот домен. При загрузке URL отклонить
 * неподдерживаемые параметры policy-файла и домена безопасности до постановки в очередь. */
static bool load_context(FVM_Context *context, size_t count, const FVM_Value *args,
                         bool from_bytes, FVM_Object *&target)
{
    target = 0;
    if (count < 2 || args[1].type == FVM_VALUE_NULL || args[1].type == FVM_VALUE_UNDEFINED)
    {
        return true;
    }
    if (library_value_id(context, args[1]) != NativeLoaderContext)
    {
        return false;
    }
    FVM_Object *scope = args[1].object;
    if (!from_bytes && (load_slot(scope, LibraryFirst).boolean || load_object(scope, LibraryThird)))
    {
        return false;
    }
    target = load_object(scope, LibrarySecond);
    return true;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
FVM_Result call_loader(Script &script, const FVM_Value &receiver, const FVM_Value &name, size_t count,
                       const FVM_Value *args, FVM_Value &out, size_t available, unsigned int depth)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != script.context)
    {
        return FVM_NOT_FOUND;
    }
    if (builtin_class_id(script.context, receiver) == NativeLoaderInfo && load_name(name, "getLoaderInfoByDefinition"))
    {
        return count == 1 ? loader_info_for_definition(script.context, args[0], out) :
            raise_error(script.context, NativeArgumentError, "LoaderInfo requires one definition",
                        FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Object *info = loader_info(receiver.object);
    if (!info)
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_undefined(&out);
    if (load_name(name, "load"))
    {
        FVM_Object *target = 0;
        if (!count || count > 2 || !loader_instance(script.context, URLRequestType, args[0]) ||
            !load_context(script.context, count, args, false, target))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value url;
        FVM_Result result = url_request_vfs_path(*args[0].object, url);
        if (result == FVM_OK && url.type != FVM_VALUE_STRING)
        {
            result = FVM_INVALID_ARGUMENT;
        }
        return result == FVM_OK ? load_url(script, info, url, target, available, depth) : result;
    }
    if (load_name(name, "unload"))
    {
        return count == 0 ? enqueue_load(script, info, object(0)) : FVM_INVALID_ARGUMENT;
    }
    if (load_name(name, "loadBytes"))
    {
        FVM_Object *target = 0;
        return count && count <= 2 && load_context(script.context, count, args, true, target) ?
            enqueue_bytes(script, info, args[0], target) : FVM_INVALID_ARGUMENT;
    }
    if (load_name(name, "close"))
    {
        if (count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *job = load_object(info, InfoJob);
        if (job && load_slot(job, JobInput).type != FVM_VALUE_NULL)
        {
            release_load_job(job);
            if (!load_object(info, InfoContent))
            {
                clear_load_content(info);
            }
            prune(script.context->avm2_loads);
        }
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
FVM_Result pump_loader(FVM_Context *context, FVM_ExecutionWorkScope &work)
{
    LoadQueue &queue = context->avm2_loads;
    if (queue.empty() || context->avm2_loading)
    {
        return FVM_OK;
    }
    LoaderPump active(context);
    const size_t count = queue.size();
    fvm_detail::vector<FVM_Value> batch;
    FVM_ValueVectorRootScope retained(context, batch);
    batch.reserve(count);
    for (size_t i = 0; i < count; ++i)
    {
        batch.push_back(object(queue[i]));
    }
    for (size_t i = 0; i < batch.size(); ++i)
    {
        const FVM_Result result = advance_load_job(batch[i].object, work);
        if (result != FVM_OK)
        {
            prune(queue);
            return result;
        }
    }
    prune(queue);
    return FVM_OK;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
void reset_loader(FVM_Context *context)
{
    retire_load_scope(context->swf_root);
    for (size_t i = 0; i < context->avm2_loads.size(); ++i)
    {
        release_load_job(context->avm2_loads[i]);
    }
    context->avm2_loads.clear();
}
}
