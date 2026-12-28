/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bridge bounded native ATF jobs to owner-only Stage3D publication.
 * RU: Мост ограниченных нативных задач ATF к публикации Stage3D владельцем.
 */
#include "stage3d_private.hpp"
#include "stage.hpp"
#include "abc_ids.h"
#include "service_events.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/graphics_atf_queue.h"
#include "flashvm/stage.h"
#include <new>

namespace fvm_avm2
{
struct Stage3DAtfJobs
{
    struct Job
    {
        unsigned long ticket; /* Zero if free / Ноль для свободной записи. */
        FVM_GraphicsHandle texture; /* Native token only / Только нативный токен. */
        size_t scratch; /* Charged publication cap / Учтённый предел публикации. */
    };
    FVM_GraphicsAtfQueue *queue; /* Private worker / Закрытый worker. */
    Job slots[ContextAtfLimit]; /* Fixed owner-only records / Записи владельца. */
};


namespace
{
/* EN: Find an admitted token in this lease, not in any other device.
 * RU: Найти допущенный токен этой записи владения, не другого устройства. */
unsigned int find_token(const Stage3DAtfJobs &jobs, FVM_GraphicsHandle texture)
{
    for (unsigned int i = 0; i < ContextAtfLimit; ++i)
    {
        if (jobs.slots[i].ticket && jobs.slots[i].texture.owner == texture.owner &&
            jobs.slots[i].texture.token == texture.token)
        {
            return i;
        }
    }
    return ContextAtfLimit;
}


/* EN: Lazy allocation; the queue's combined encoded/decoded payload
 * budget is also bounded by the native device maximum.
 * RU: Ленивое выделение; общий бюджет входа/RGBA очереди дополнительно
 * ограничен нативным максимумом устройства. */
FVM_Result ensure_queue(Stage3DDeviceLease &lease, size_t cap)
{
    if (lease.atf)
    {
        return FVM_OK;
    }
    Stage3DAtfJobs *jobs = new (std::nothrow) Stage3DAtfJobs();
    if (!jobs)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t budget = cap < FVM_GRAPHICS_DEVICE_MAX_BYTES ?
        cap : FVM_GRAPHICS_DEVICE_MAX_BYTES;
    const FVM_Result result = fvm_graphics_atf_queue_create(ContextAtfLimit, budget, &jobs->queue);
    if (result != FVM_OK)
    {
        delete jobs;
        return result;
    }
    lease.atf = jobs;
    return FVM_OK;
}


/* [GC:] EN: Consume at most one result, remove the managed edge, publish and
 * free the image before guest callbacks can dispose/recreate this lease.
 * RU: Забрать не более одного результата, снять управляемую ссылку,
 * опубликовать и освободить image до callback, который может удалить контекст. */
FVM_Result drain(FVM_Object &owner, Stage3DDeviceLease &lease)
{
    Stage3DAtfJobs &jobs = *lease.atf;
    bool pending = false;
    for (unsigned int i = 0; i < ContextAtfLimit; ++i)
    {
        if (jobs.slots[i].ticket)
        {
            pending = true;
            break;
        }
    }
    if (!pending)
    {
        return FVM_OK;
    }
    /* EN: A worker cannot wake or call the VM; rearm until owner drains.
     * RU: Worker не будит VM и не вызывает её; повторять запрос до получения. */
    FVM_Result result = fvm_stage_request_update(owner.owner);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_GraphicsAtfCompletion completed;
    completed.struct_size = sizeof(completed);
    result = fvm_graphics_atf_queue_poll(jobs.queue, &completed);
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND ? FVM_OK : result;
    }
    for (unsigned int i = 0; i < ContextAtfLimit; ++i)
    {
        Stage3DAtfJobs::Job &job = jobs.slots[i];
        if (job.ticket != completed.ticket)
        {
            continue;
        }
        FVM_Object *wrapper = load_object(&owner, ContextAtfFirst + i);
        FVM_ObjectRootScope root(owner.owner, wrapper);
        const FVM_GraphicsHandle texture = job.texture;
        const size_t scratch = job.scratch;
        job.ticket = 0;
        owner.indexed.erase(ContextAtfFirst + i);
        result = completed.result;
        if (result == FVM_OK)
        {
            result = fvm_graphics_texture_upload_atf_image(lease.device, texture, completed.image, scratch);
        }
        fvm_graphics_atf_image_destroy(completed.image);
        if (!wrapper)
        {
            return FVM_ERROR;
        }
        if (result == FVM_OK)
        {
            return service_event(*wrapper, NativeEvent, "textureReady");
        }
        FVM_Value reason;
        result = fvm_value_string(&reason, "Unable to decode or publish compressed texture");
        return result == FVM_OK ? service_event(*wrapper, NativeErrorEvent, "error", &reason) : result;
    }
    fvm_graphics_atf_image_destroy(completed.image);
    return FVM_ERROR;
}
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
bool stage3d_atf_pending(const Stage3DDeviceLease &lease, FVM_GraphicsHandle texture)
{
    return lease.atf && find_token(*lease.atf, texture) < ContextAtfLimit;
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result stage3d_atf_enqueue(FVM_Object &wrapper, FVM_Object &owner,
    Stage3DDeviceLease &lease, FVM_GraphicsHandle texture, const void *data, size_t bytes, size_t cap)
{
    FVM_Result result = ensure_queue(lease, cap);
    if (result != FVM_OK)
    {
        return result;
    }
    Stage3DAtfJobs &jobs = *lease.atf;
    for (unsigned int i = 0; i < ContextAtfLimit; ++i)
    {
        Stage3DAtfJobs::Job &job = jobs.slots[i];
        if (job.ticket)
        {
            continue;
        }
        result = fvm_stage_request_update(owner.owner);
        if (result != FVM_OK)
        {
            return result;
        }
        /* [GC:] EN: The only potentially throwing edge allocation precedes
         * admission. Worker owns bytes, never this pointer.
         * RU: Единственное выделение ссылки до допуска; worker владеет
         * байтами, а не указателем обёртки. */
        owner.indexed[ContextAtfFirst + i] = fvm_movieclip_storage::object(&wrapper);
        result = fvm_graphics_atf_queue_submit(jobs.queue, data, bytes, &job.ticket);
        if (result != FVM_OK)
        {
            owner.indexed.erase(ContextAtfFirst + i);
            return result;
        }
        job.texture = texture;
        job.scratch = cap;
        return FVM_OK;
    }
    return FVM_OUT_OF_MEMORY;
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
void stage3d_atf_cancel(FVM_Object &owner, Stage3DDeviceLease &lease, FVM_GraphicsHandle texture)
{
    if (lease.atf)
    {
        const unsigned int i = find_token(*lease.atf, texture);
        if (i < ContextAtfLimit)
        {
            fvm_graphics_atf_queue_cancel(lease.atf->queue, lease.atf->slots[i].ticket);
            lease.atf->slots[i].ticket = 0;
            owner.indexed.erase(ContextAtfFirst + i);
        }
    }
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
void stage3d_atf_drop_roots(FVM_Object &owner)
{
    for (unsigned int i = 0; i < ContextAtfLimit; ++i)
    {
        owner.indexed.erase(ContextAtfFirst + i);
    }
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
void stage3d_atf_stop(Stage3DDeviceLease &lease)
{
    if (lease.atf)
    {
        fvm_graphics_atf_queue_destroy(lease.atf->queue);
        delete lease.atf;
        lease.atf = 0;
    }
}


/* [GC:] EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result stage3d_atf_render_event(FVM_Object &stage)
{
    for (unsigned int index = 0; index < stage.owner->stage3d_host.count; ++index)
    {
        FVM_Object *plane = load_object(&stage, Stage3DPlaneSlot + index);
        FVM_Object *owner = plane ? load_object(plane, PlaneContext) : 0;
        Stage3DDeviceLease *lease = owner ? context3d_live_lease(*owner) : 0;
        if (lease && lease->atf)
        {
            FVM_ObjectRootScope root(stage.owner, owner);
            const FVM_Result result = drain(*owner, *lease);
            if (result != FVM_OK || !stage_document(stage))
            {
                return result;
            }
        }
    }
    return FVM_OK;
}
}
