/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve deferred AS3 SWF loads at the owner safe point and publish their lifecycle.
 * RU: Разрешать отложенные загрузки SWF в безопасной точке владельца и доставлять их события.
 */
#include "loader.hpp"
#include "display_events.hpp"
#include "input_events.hpp"
#include "input_target.hpp"
#include "loader_scope.hpp"
#include "loader_state.hpp"
#include "activation.hpp"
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
FVM_Result enqueue(Script &script, FVM_Object *info, const FVM_Value &url)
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
    job->indexed[JobURL] = url;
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


/* [GC:] EN: Reset content metadata without touching listeners or a newer request.
 * RU: Сбросить метаданные содержимого, сохранив слушателей и более новый запрос. */
void clear_content(FVM_Object *info)
{
    info->indexed[InfoContent] = object(0);
    info->indexed[InfoURL] = object(0);
    info->indexed[InfoBytes] = number(0);
}


/* [GC:] EN: Detach content and cancel its own work. An active work scope also
 * notifies listeners before removing a previously published child.
 * RU: Отсоединить содержимое и отменить его работу. Активный work также
 * доставляет события прежде, чем удалить опубликованного потомка. */
FVM_Result detach(FVM_Object *info, FVM_ExecutionWorkScope *work)
{
    FVM_Object *content = load_object(info, InfoContent);
    if (content)
    {
        FVM_ObjectRootScope retained(info->owner, content);
        const fvm_detail::string loader_link(ContentInfoKey), former_parent("avm1_parent");
        FVM_Object *loader = load_object(info, InfoLoader);
        FVM_Result result = FVM_OK;
        if (work && parent(content) == loader)
        {
            result = DisplayEvents(*work).before_remove(*content, 0);
        }
        if (result == FVM_OK && parent(content) == loader)
        {
            result = fvm_movieclip_scene_remove(info->owner, content);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        retire_load_scope(content);
        FVM_Object *data = content->resource_result.object;
        data->properties.erase(loader_link);
        data->properties.erase(former_parent);
        discard_detached_pointer(info->owner);
    }
    clear_content(info);
    return FVM_OK;
}


/* EN: Own one provider lease and release it after import or failure on the same thread.
 * RU: Удерживать заимствование провайдера и завершить его после импорта или ошибки в том же потоке. */
class VfsSource
{
  public:
    FVM_SWFLibrarySource value; /* Provider's counted bytes and canonical path. */


    /* EN: Start with no bytes or cleanup hook. RU: Начать без байтов и обработчика завершения. */
    VfsSource()
    {
        std::memset(&value, 0, sizeof(value));
    }


    /* EN: Release the provider's source once. RU: Один раз завершить заимствование. */
    ~VfsSource()
    {
        if (value.release)
        {
            value.release(value.release_userdata);
        }
    }
};


/* EN: Resolve a counted VFS reference relative to the originating movie's stored path.
 * RU: Разрешить адрес VFS с длиной относительно сохранённого пути исходного фильма. */
FVM_Result read_source(FVM_Object *domain, const FVM_Value &url, VfsSource &source)
{
    FVM_Context *context = domain->owner;
    FVM_Object *root = 0;
    const size_t size = fvm_value_string_size(&url);
    if (!context->swf_library_reader || private_object(fvm_avm2_domain_plan(domain)->library, "root", root) != FVM_OK)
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
    FVM_Value base;
    const FVM_Result found = fvm_movieclip_get_source(context, root, &base);
    if (found != FVM_OK && found != FVM_NOT_FOUND)
    {
        return found;
    }
    const fvm_detail::string location = found == FVM_OK ?
        fvm_detail::string(base.string, fvm_value_string_size(&base)) : context->swf_library_base;
    FVM_NativeCallGuard guard(context);
    const FVM_Result result = context->swf_library_reader(location.c_str(), reference.c_str(),
                                                         &source.value, context->swf_library_userdata);
    if (result != FVM_OK)
    {
        return result;
    }
    return source.value.bytes && source.value.size && source.value.location && *source.value.location &&
        std::strlen(source.value.location) <= FVM_SWF_IMPORT_LOCATION_MAX ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN: Place and initialize a child's independent movie before sending init.
 * RU: Разместить и запустить отдельный фильм потомка до отправки init. */
FVM_Result install(FVM_Object *job, const FVM_SWFLibrarySource &source, FVM_ExecutionWorkScope &work)
{
    FVM_Object *info = load_object(job, JobInfo);
    FVM_Context *context = info->owner;
    FVM_Object *content = 0;
    FVM_Result result = fvm_movieclip_load_child_swf(context, load_object(info, InfoLoader),
        source.bytes, source.size, source.location, &content);
    if (result != FVM_OK)
    {
        return result;
    }
    info->indexed[InfoContent] = object(content);
    try
    {
        result = link_load_scope(content, load_object(job, JobDomain));
        if (result == FVM_OK)
        {
            content->resource_result.object->properties[ContentInfoKey] = object(info);
            result = fvm_movieclip_scene_enter_loaded(context, content, work);
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result != FVM_OK)
    {
        const FVM_Result removed = detach(info, 0);
        return removed == FVM_OK ? result : removed;
    }
    if (parent(content) == load_object(info, InfoLoader))
    {
        result = DisplayEvents(work).after_add(*content, attached_to_stage(content), false);
    }
    return result;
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
    const FVM_Value url = load_slot(job, JobURL);
    const bool had_content = load_object(info, InfoContent) != 0;
    FVM_Result result = detach(info, &work);
    if (result == FVM_OK && had_content)
    {
        result = loader_dispatch(info, LoadUnload, 0, 0, work);
    }
    if (result != FVM_OK || url.type == FVM_VALUE_NULL || !current(job))
    {
        return result;
    }
    info->indexed[InfoURL] = url;
    result = loader_dispatch(info, LoadOpen, 0, 0, work);
    if (result != FVM_OK || !current(job))
    {
        return result;
    }
    VfsSource source;
    result = read_source(load_object(job, JobDomain), url, source);
    if (result != FVM_OK)
    {
        if (result == FVM_OUT_OF_MEMORY || result == FVM_EXCEPTION)
        {
            return result;
        }
        return loader_dispatch(info, LoadError, 0, "Cannot read SWF from VFS", work);
    }
    FVM_Value canonical;
    result = fvm_value_string(&canonical, source.value.location);
    result = fvm_native_result(info->owner, result, &canonical);
    if (result != FVM_OK)
    {
        return result;
    }
    info->indexed[InfoURL] = canonical;
    info->indexed[InfoBytes] = number(static_cast<double>(source.value.size));
    result = loader_dispatch(info, LoadProgress, source.value.size, 0, work);
    if (result != FVM_OK || !current(job))
    {
        return result;
    }
    result = install(job, source.value, work);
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
        return loader_dispatch(info, LoadError, 0, "Cannot initialize loaded SWF", work);
    }
    result = loader_dispatch(info, LoadInit, source.value.size, 0, work);
    if (result == FVM_OK && current(job))
    {
        result = loader_dispatch(info, LoadComplete, source.value.size, 0, work);
    }
    return result;
}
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
            (count == 2 && args[1].type != FVM_VALUE_NULL))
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
    if (load_name(name, "close"))
    {
        if (count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *job = load_object(info, InfoJob);
        if (job && load_slot(job, JobURL).type == FVM_VALUE_STRING)
        {
            release_job(job);
            if (!load_object(info, InfoContent))
            {
                clear_content(info);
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
