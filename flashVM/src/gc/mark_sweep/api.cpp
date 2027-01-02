/* Copyright (c) 2026 bhgv
 * [GC:] EN: Public collection policy, pinning and synchronous entry points.
 * RU: Режимы сборки, удержание объектов и синхронные входы API.
 */
#include "../../core/runtime.hpp"
#include "collect.hpp"
#include "../background/workers.hpp"
#include <new>
#include "flashvm/gc.h"
#include <climits>

extern "C" {


/* [GC:] EN: Set context policy, or request a full collection. Suspending
 * cancels unpublished automatic work. Return invalid for an unknown mode.
 * RU: Установить режим context или запросить полную сборку. При приостановке
 * отменить неопубликованную работу. Отклонить неизвестный режим. */
FVM_Result fvm_gc_mode(FVM_Context *context, int mode)
{
    if (!context || mode < -100 || mode > FVM_GC_FULL)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (mode == FVM_GC_FULL)
    {
        return fvm_gc_collect(context, 0);
    }
    context->gc_mode = mode;
    if (mode == FVM_GC_SUSPENDED)
    {
        fvm_gc_background_cancel(context);
    }
    return FVM_OK;
}


/* [GC:] EN: Copy the owner context's policy to mode.
 * RU: Скопировать режим контекста владельца в mode. */
FVM_Result fvm_gc_state(FVM_Context *context, int *mode)
{
    if (!context || !mode)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *mode = context->gc_mode;
    return FVM_OK;
}


/* [GC:] EN: Add a pin to an object owned by context. Count overflow and pins
 * during native resource release are rejected.
 * RU: Удержать объект context. Переполнение счётчика и удержание во время
 * нативного освобождения ресурса отклоняются. */
FVM_Result fvm_gc_pin(FVM_Context *context, FVM_Object *object)
{
    if (!context || !object || context->gc_releasing || object->owner != context || object->gc_pins == ULONG_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->gc_background.frame = 0;
    if (!object->gc_pins++)
    {
        const FVM_GCReferences refs = {object, 0, 0};
        context->gc_background.pins.store(reinterpret_cast<size_t>(object), refs);
    }
    return FVM_OK;
}


/* [GC:] EN: Copy the pin count for an object of context.
 * RU: Скопировать в count число удержаний объекта context. */
FVM_Result fvm_gc_pin_count(FVM_Context *context, FVM_Object *object, unsigned long *count)
{
    if (!context || !object || !count || object->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *count = object->gc_pins;
    return FVM_OK;
}


/* [GC:] EN: Consume a pin of context's object. Reject an unbalanced call or
 * calls from resource release.
 * RU: Снять удержание объекта context. Отклонить несбалансированный вызов
 * или вызов во время освобождения ресурса. */
FVM_Result fvm_gc_unpin(FVM_Context *context, FVM_Object *object)
{
    if (!context || !object || context->gc_releasing || object->owner != context || !object->gc_pins)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!--object->gc_pins)
    {
        const FVM_GCReferences empty = {0, 0, 0};
        context->gc_background.pins.store(reinterpret_cast<size_t>(object), empty);
        if (context->gc_background.loss_debt != ULONG_MAX)
        {
            ++context->gc_background.loss_debt;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Copy the number of objects still owned by context.
 * RU: Скопировать в count число объектов, которыми владеет context. */
FVM_Result fvm_gc_object_count(FVM_Context *context, unsigned long *count)
{
    if (!context || !count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *count = static_cast<unsigned long>(context->objects.size());
    return FVM_OK;
}


/* [GC:] EN: Validate the live heap on its owner and await the native
 * retirement receipt. Explicit calls do not move physical frees to the owner.
 * RU: Проверить живую кучу у владельца и дождаться сигнала нативного потока.
 * Явный вызов не переносит физическое освобождение к владельцу. */
FVM_Result fvm_gc_collect(FVM_Context *context, unsigned long *reclaimed)
{
    if (!context || context->gc_collecting || context->gc_native_depth)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (reclaimed)
    {
        *reclaimed = 0;
    }
    FVM_GCBackground &background = context->gc_background;
    if (!background.workers)
    {
        background.workers = fvm_gc_runtime_workers(context->runtime);
    }
    if (!background.workers)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_GCRetirement *batch = new (std::nothrow) FVM_GCRetirement;
    if (!batch)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_gc_background_cancel(context);
    const FVM_Result result = fvm_gc_run(context, 0, batch, reclaimed);
    FVM_GCRetirement *prior = background.retirement;
    background.retirement = 0;
    background.stats.detached += static_cast<unsigned long>(batch->objects.size());
    fvm_gc_workers_retire_wait(background.workers, prior, batch);
    return result;
}


/* [GC:] EN: Copy the allocation debt used by scheduling.
 * RU: Скопировать долг выделений context в count. */
FVM_Result fvm_gc_pending_allocations(FVM_Context *context, unsigned long *count)
{
    if (!context || !count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *count = context->gc_allocations;
    return FVM_OK;
}


/* [GC:] EN: Compute the current allocation threshold of context.
 * RU: Вычислить текущий порог выделений context. */
FVM_Result fvm_gc_threshold(FVM_Context *context, unsigned long *threshold)
{
    if (!context || !threshold)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *threshold = context->gc_mode == FVM_GC_SUSPENDED ? ULONG_MAX :
        static_cast<unsigned long>(1000 - context->gc_mode * 9);
    return FVM_OK;
}


/* [GC:] EN: Fill the existing caller-sized statistics on the heap owner.
 * RU: Заполнить существующую структуру статистики у владельца кучи. */
FVM_Result fvm_gc_stats(FVM_Context *context, FVM_GCStats *out)
{
    if (!context || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->live_objects = static_cast<unsigned long>(context->objects.size());
    out->pinned_objects = 0;
    for (size_t i = 0; i < context->objects.size(); ++i)
    {
        if (context->objects[i]->gc_pins)
        {
            ++out->pinned_objects;
        }
    }
    out->pending_allocations = context->gc_allocations;
    out->mode = context->gc_mode;
    out->collecting = context->gc_collecting ? 1 : 0;
    out->native_depth = context->gc_native_depth;
    return fvm_gc_threshold(context, &out->threshold);
}


/* [GC:] EN: Run the explicit threshold check and report this call's frees.
 * RU: Проверить порог явно и вернуть число освобождений этого вызова. */
FVM_Result fvm_gc_step(FVM_Context *context, unsigned long *reclaimed)
{
    if (!context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (reclaimed)
    {
        *reclaimed = 0;
    }
    if (context->gc_native_depth || context->gc_mode == FVM_GC_SUSPENDED)
    {
        return FVM_OK;
    }
    unsigned long threshold = 0;
    fvm_gc_threshold(context, &threshold);
    if (context->gc_allocations < threshold && context->gc_background.loss_debt < threshold)
    {
        return FVM_OK;
    }
    return fvm_gc_collect(context, reclaimed);
}
}
