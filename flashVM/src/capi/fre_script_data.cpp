/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep one copied primitive or pinned local ActionScript object per
 * FRE context. Callback tokens never survive; detach drops object slots.
 * RU: Сохранить копию примитива или закреплённый локальный объект на
 * контекст FRE. Токены не сохраняются; отсоединение очищает слоты объектов.
 */
#include "fre_context_private.hpp"
#include "fre_frame.hpp"
#include "../core/value_vector_root_scope.hpp"


/* [GC:] EN: On the callback thread, copy the active context value into out.
 * Each non-null read uses a fresh handle from this frame's budget.
 * RU: В потоке обработчика скопировать значение активного context в out.
 * Для каждого чтения не-null выделяется новый токен из бюджета кадра. */
extern "C" FREResult FREGetContextActionScriptData(FREContext context, FREObject *out)
{
    FVM_FREContext *active = fvm_fre_active_context();
    if (!active || !fvm_fre::current)
    {
        return FRE_WRONG_THREAD;
    }
    if (fvm_fre::holding_view())
    {
        return FRE_ILLEGAL_STATE;
    }
    if (active->token != context)
    {
        return FRE_INVALID_ARGUMENT;
    }
    return fvm_fre::current->store(active->script, out, true);
}


/* [GC:] EN: Snapshot value in the active context on its callback thread.
 * Reserve and copy before committing so even a failed replacement leaves
 * the old string alive. The current frame keeps its independent copy.
 * RU: Сохранить value активного context в потоке обработчика. Подготовить
 * замену до записи, чтобы при отказе старая строка осталась цела. Кадр
 * хранит собственную независимую копию. */
extern "C" FREResult FRESetContextActionScriptData(FREContext context, FREObject value)
{
    FVM_FREContext *active = fvm_fre_active_context();
    fvm_fre::Frame *frame = fvm_fre::current;
    if (!active || !frame)
    {
        return FRE_WRONG_THREAD;
    }
    if (fvm_fre::holding_view())
    {
        return FRE_ILLEGAL_STATE;
    }
    if (active->token != context)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *entry = frame->find(value);
    if (!entry)
    {
        return FRE_INVALID_OBJECT;
    }
    FVM_Value next = *entry;
    if (next.type == FVM_VALUE_OBJECT)
    {
        if (!frame->owner || frame->owner != active->extension->owner || !next.object)
        {
            return FRE_TYPE_MISMATCH;
        }
        if (frame->available < sizeof(FVM_Value))
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        /* EN: Root the new object before releasing the old pin. No stale
         * per-value metadata alongside an object identity.
         * RU: Закрепить новый объект до снятия старого закрепления.
         * Не сохранять метаданные значения рядом с идентичностью объекта. */
        if (fvm_gc_pin(frame->owner, next.object) != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        next.metatable = 0;
        frame->available -= sizeof(FVM_Value);
    }
    if (next.type == FVM_VALUE_STRING)
    {
        const size_t bytes = next.string_size + 1;
        if (bytes > frame->available)
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        char *copy = new (std::nothrow) char[bytes];
        if (!copy)
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        std::memcpy(copy, next.string, bytes);
        next.string = copy;
        frame->available -= bytes;
    }
    if (active->script.type == FVM_VALUE_STRING)
    {
        delete[] active->script.string;
    }
    else if (active->script.type == FVM_VALUE_OBJECT)
    {
        fvm_gc_unpin(active->extension->owner, active->script.object);
    }
    active->script = next;
    return FRE_OK;
}


/* [GC:] EN/RU: Contract in fre_context_private.hpp / Договор в fre_context_private.hpp. */
FVM_Result fvm_fre_finalize_context(FVM_FREContext *context)
{
    fvm_fre_status_withdraw(context->extension, context);
    try
    {
        if (context->extension->finish)
        {
            FVM_Context *owner = context->extension->owner;
            fvm_fre::Frame frame(context->budget, owner);
            FVM_ValueVectorRootScope roots(owner, frame.retained.values());
            roots.publish(frame.retained.references());
            fvm_fre::Activation scope(frame);
            context->extension->finish(context->token);
        }
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
