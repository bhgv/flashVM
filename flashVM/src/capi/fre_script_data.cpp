/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep one independent ActionScript primitive per FRE context.
 * No VM pointers, managed strings or callback tokens survive in this slot.
 * RU: Сохранить один независимый примитив ActionScript на контекст FRE.
 * Слот не хранит указателей VM, управляемых строк или токенов обработчиков.
 */
#include "fre_context_private.hpp"
#include "fre_frame.hpp"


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
    if (fvm_fre::holding_bytes())
    {
        return FRE_ILLEGAL_STATE;
    }
    if (active->token != context)
    {
        return FRE_INVALID_ARGUMENT;
    }
    return fvm_fre::current->store(active->script, out);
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
    if (fvm_fre::holding_bytes())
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
    if (entry->type == FVM_VALUE_OBJECT)
    {
        return FRE_TYPE_MISMATCH;
    }
    FVM_Value next = *entry;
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
    active->script = next;
    return FRE_OK;
}
