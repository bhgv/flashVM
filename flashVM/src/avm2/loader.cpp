/* Copyright (c) 2026 bhgv
 * [GC:] EN: Run deferred AS3 loads from VFS or memory and publish their lifecycle.
 * RU: Исполнять отложенные загрузки AS3 из VFS или памяти и доставлять их события.
 */
#include "loader.hpp"
#include "loader_content.hpp"
#include "display_events.hpp"
#include "input_events.hpp"
#include "input_target.hpp"
#include "loader_scope.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "activation.hpp"
#include "byte_array.hpp"
#include "host_bindings.hpp"
#include "domain_resource.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_scene.hpp"
#include "../swf/import_assets.hpp"
#include "flashvm/movieclip.h"
#include "flashvm/swf.h"
#include <new>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
typedef fvm_detail::vector<FVM_Object *> LoadQueue; /* Rooted by the context or current batch. */


/* EN: Recognize the current operation on a Loader and a live originating movie.
 * RU: Проверить текущую операцию Loader и действующий фильм-источник. */
bool current(FVM_Object *job)
{
    return load_object(load_object(job, JobInfo), InfoJob) == job &&
        loader_scope_active(load_object(job, JobDomain));
}


/* [GC:] EN: Release a job only if the Loader still points to this operation.
 * RU: Освободить запрос только если Loader по-прежнему указывает на эту операцию. */
void release_job(FVM_Object *job)
{
    FVM_Object *info = load_object(job, JobInfo);
    if (load_object(info, InfoJob) == job)
    {
        info->indexed[InfoJob] = object(0);
    }
}


/* [GC:] EN: Wipe the current job on exit, preserving a replacement from a listener.
 * RU: Очистить текущий запрос при выходе, сохранив замену от слушателя. */
class FinishedJob
{
    FVM_Object *job_; /* Rooted by the active batch. */

  public:


    /* EN: Track this rooted operation until it finishes. RU: Отслеживать удерживаемую операцию до конца. */
    explicit FinishedJob(FVM_Object *job) : job_(job)
    {
    }


    /* EN: Clear only the finished operation. RU: Очистить только завершённую операцию. */
    ~FinishedJob()
    {
        release_job(job_);
    }
};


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
        live[i] = current(queue[i]);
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
            release_job(queue[i]);
        }
    }
    queue.resize(kept);
}


/* [GC:] EN: Stage the next operation without altering the earlier job on allocation failure.
 * RU: Подготовить следующую операцию, сохранив прежний запрос при ошибке выделения. */
FVM_Result enqueue(Script &script, FVM_Object *info, const FVM_Value &input)
{
    LoadQueue &queue = script.context->avm2_loads;
    prune(queue);
    if (!loader_scope_active(script.movie.resource))
    {
        return FVM_ERROR;
    }
    FVM_Object *previous = load_object(info, InfoJob);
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
    job->indexed[JobDomain] = object(script.movie.resource);
    job->indexed[JobInfo] = object(info);
    job->indexed[JobInput] = input;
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
    info->indexed[InfoJob] = object(job);
    return FVM_OK;
}


/* [GC:] EN: Queue a snapshot of the entire ByteArray with the caller's work limit.
 * RU: Поставить в очередь снимок всего ByteArray с учётом бюджета работы. */
FVM_Result enqueue_bytes(Script &script, FVM_Object *info, const FVM_Value &input)
{
    const ByteArray *bytes = byte_array(script.context, input);
    if (!bytes || bytes->data.empty())
    {
        return raise_error(script.context, NativeArgumentError, "Loader.loadBytes requires a nonempty ByteArray", 0);
    }
    FVM_Value snapshot;
    FVM_Result result = new_byte_array(script.context, bytes->encoding, snapshot);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(script.context, snapshot.object);
    Bytes &data = byte_array(script.context, snapshot)->data;
    result = resize_byte_array(script, data, bytes->data.size());
    if (result != FVM_OK)
    {
        return result;
    }
    std::memcpy(data.begin(), bytes->data.begin(), data.size());
    return enqueue(script, info, snapshot);
}


/* EN: Hold the source and end any VFS lease after import on the same thread.
 * RU: Удерживать источник и завершить заимствование VFS после импорта в том же потоке. */
class LoadSource
{
  public:
    FVM_SWFLibrarySource value;   /* Counted bytes and path used by the importer. */
    fvm_detail::string location; /* Owned import base for a memory load. */


    /* EN: Start with no bytes or cleanup hook. RU: Начать без байтов и обработчика завершения. */
    LoadSource()
    {
        std::memset(&value, 0, sizeof(value));
    }


    /* EN: Release the provider's source once. RU: Один раз завершить заимствование. */
    ~LoadSource()
    {
        if (value.release)
        {
            value.release(value.release_userdata);
        }
    }
};


/* EN: Use the originating movie's base for nested relative imports.
 * RU: Использовать базовый адрес исходного фильма для вложенных относительных импортов. */
FVM_Result load_base(FVM_Object *domain, fvm_detail::string &location)
{
    FVM_Context *context = domain->owner;
    FVM_Object *root = 0;
    if (private_object(fvm_avm2_domain_plan(domain)->library, "root", root) != FVM_OK)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Value base;
    const FVM_Result found = fvm_movieclip_get_source(context, root, &base);
    if (found != FVM_OK && found != FVM_NOT_FOUND)
    {
        return found;
    }
    location = found == FVM_OK ? fvm_detail::string(base.string, fvm_value_string_size(&base)) :
        context->swf_library_base;
    return FVM_OK;
}


/* EN: Obtain bytes from the rooted snapshot or resolve a counted VFS reference.
 * RU: Взять байты из удерживаемого снимка или разрешить адрес VFS с известной длиной. */
FVM_Result read_source(FVM_Object *domain, const FVM_Value &url, const ByteArray *memory, LoadSource &source)
{
    FVM_Context *context = domain->owner;
    FVM_Result result = load_base(domain, source.location);
    if (result != FVM_OK)
    {
        return result;
    }
    if (memory)
    {
        source.value.bytes = memory->data.begin();
        source.value.size = memory->data.size();
        source.value.location = source.location.empty() ? "/" : source.location.c_str();
        return FVM_OK;
    }
    const size_t size = fvm_value_string_size(&url);
    if (!context->swf_library_reader)
    {
        return FVM_NOT_FOUND;
    }
    if (!size || size > FVM_SWF_IMPORT_LOCATION_MAX || std::memchr(url.string, 0, size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < size; ++i)
    {
        if (std::strchr(":\\?#", url.string[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    const fvm_detail::string reference(url.string, size);
    FVM_NativeCallGuard guard(context);
    result = context->swf_library_reader(source.location.c_str(), reference.c_str(), &source.value,
                                         context->swf_library_userdata);
    if (result != FVM_OK)
    {
        return result;
    }
    return source.value.bytes && source.value.size && source.value.location && *source.value.location &&
        std::strlen(source.value.location) <= FVM_SWF_IMPORT_LOCATION_MAX ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN: Apply one current job and deliver only the events that still belong to it.
 * RU: Выполнить один запрос и доставить только события, которые ещё ему принадлежат. */
FVM_Result run(FVM_Object *job, FVM_ExecutionWorkScope &work)
{
    FinishedJob finished(job);
    if (!current(job))
    {
        return FVM_OK;
    }
    FVM_Object *info = load_object(job, JobInfo);
    const FVM_Value input = load_slot(job, JobInput);
    const bool had_content = load_object(info, InfoContent) != 0;
    FVM_Result result = detach_load_content(info, &work);
    if (result == FVM_OK && had_content)
    {
        result = loader_dispatch(info, LoadUnload, 0, 0, work);
    }
    if (result != FVM_OK || input.type == FVM_VALUE_NULL || !current(job))
    {
        return result;
    }
    const ByteArray *memory = byte_array(info->owner, input);
    if (!memory)
    {
        info->indexed[InfoURL] = input;
    }
    result = loader_dispatch(info, LoadOpen, 0, 0, work);
    if (result != FVM_OK || !current(job))
    {
        return result;
    }
    LoadSource source;
    result = read_source(load_object(job, JobDomain), input, memory, source);
    if (result != FVM_OK)
    {
        if (result == FVM_OUT_OF_MEMORY || result == FVM_EXCEPTION)
        {
            return result;
        }
        return loader_dispatch(info, LoadError, 0, "Cannot read content from VFS", work);
    }
    if (!memory)
    {
        FVM_Value canonical;
        result = fvm_native_result(info->owner, fvm_value_string(&canonical, source.value.location), &canonical);
        if (result != FVM_OK)
        {
            return result;
        }
        info->indexed[InfoURL] = canonical;
    }
    info->indexed[InfoBytes] = number(static_cast<double>(source.value.size));
    result = loader_dispatch(info, LoadProgress, source.value.size, 0, work);
    if (result != FVM_OK || !current(job))
    {
        return result;
    }
    result = install_load_content(*job, source.value, work);
    if (result == FVM_OUT_OF_MEMORY || result == FVM_EXCEPTION)
    {
        return result;
    }
    if (!current(job))
    {
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        return loader_dispatch(info, LoadError, 0, "Cannot initialize loaded content", work);
    }
    result = loader_dispatch(info, LoadInit, source.value.size, 0, work);
    if (result == FVM_OK && current(job))
    {
        result = loader_dispatch(info, LoadComplete, source.value.size, 0, work);
    }
    return result;
}
}


/* EN: Check whether the context selects the host's default local Loader domain.
 * RU: Проверить, выбирает ли контекст стандартный локальный домен Loader. */
static bool default_load_context(FVM_Context *context, const FVM_Value &value)
{
    if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        return true;
    }
    return library_value_id(context, value) == NativeLoaderContext &&
        !load_slot(value.object, LibraryFirst).boolean && !load_object(value.object, LibrarySecond) &&
        !load_object(value.object, LibraryThird);
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
FVM_Result call_loader(Script &script, const FVM_Value &receiver, const FVM_Value &name, size_t count,
                       const FVM_Value *args, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != script.context)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *info = loader_info(receiver.object);
    if (!info)
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_undefined(&out);
    if (load_name(name, "load"))
    {
        if (!count || count > 2 || !loader_instance(script.context, URLRequestType, args[0]) ||
            (count == 2 && !default_load_context(script.context, args[1])))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value url;
        FVM_Result result = fvm_object_get(script.context, args[0].object, "url", &url);
        if (result == FVM_OK && url.type != FVM_VALUE_STRING)
        {
            result = FVM_INVALID_ARGUMENT;
        }
        return result == FVM_OK ? enqueue(script, info, url) : result;
    }
    if (load_name(name, "unload"))
    {
        return count == 0 ? enqueue(script, info, object(0)) : FVM_INVALID_ARGUMENT;
    }
    if (load_name(name, "loadBytes"))
    {
        return count && count <= 2 && (count == 1 || default_load_context(script.context, args[1])) ?
            enqueue_bytes(script, info, args[0]) : FVM_INVALID_ARGUMENT;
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
            release_job(job);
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
        FVM_Object *job = batch[i].object;
        for (size_t at = 0; at < queue.size(); ++at)
        {
            if (queue[at] == job)
            {
                queue.erase(queue.begin() + at);
                break;
            }
        }
        const FVM_Result result = run(job, work);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
void reset_loader(FVM_Context *context)
{
    retire_load_scope(context->swf_root);
    for (size_t i = 0; i < context->avm2_loads.size(); ++i)
    {
        release_job(context->avm2_loads[i]);
    }
    context->avm2_loads.clear();
}
}
