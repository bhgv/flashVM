/* Copyright (c) 2026 bhgv
 * [GC:] EN: Trusted host FRE lifecycle. Private lease Functions borrow stable
 * context records until group revocation. A pinned owner sentinel handles VM
 * shutdown without calling foreign finalizers from the collector.
 * RU: Жизненный цикл доверенного FRE. Частные функции заимствуют записи
 * контекста до группового отзыва. Закреплённый маркер отсоединяет VM при
 * завершении без вызова чужих финализаторов из сборщика.
 */
#include "fre_context_private.hpp"
#include "flashvm/gc.h"
#include "flashvm/userdata.h"
#include "flashvm/utf8.h"
#include "fre_frame.hpp"
#include "../core/runtime.hpp"
#include <cstring>
#include <new>


namespace
{
FVM_FRE_TLS FVM_FREContext *active = 0; /* Callback-local data access / Контекст на потоке. */


/* EN: Require an idle owner outside collection. Detached cleanup is handled separately.
 * RU: Требовать свободного владельца вне GC. Отсоединённый контекст очищается отдельно. */
bool available(FVM_Context *owner)
{
    return owner && !owner->destroying && !owner->gc_collecting &&
        !owner->gc_releasing && !owner->native_module_busy && !active;
}


/* EN: Block lifecycle reentry and owner destruction through a trusted call.
 * RU: Запретить повторный вход и уничтожение владельца на время вызова. */
struct Operation
{
    FVM_FREExtension *extension; /* Remains allocated through guard / Жив до выхода. */
    FVM_Context *owner;          /* May be detached / Может быть отсоединён. */


    /* EN: Enter an admitted operation on ext, granting data access only to ctx.
     * RU: Начать разрешённую операцию ext. Доступ к данным только для ctx. */
    Operation(FVM_FREExtension *ext, FVM_FREContext *ctx) : extension(ext), owner(ext->owner)
    {
        extension->busy = true;
        if (owner)
        {
            owner->native_module_busy = true;
        }
        active = ctx;
    }


    /* EN: Restore owner state even when trusted code throws.
     * RU: Восстановить владельца, в том числе при исключении. */
    ~Operation()
    {
        active = 0;
        if (owner)
        {
            owner->native_module_busy = false;
        }
        extension->busy = false;
    }
};


/* [GC:] EN: Detach the host record at owner shutdown or explicit release.
 * RU: Отсоединить запись хоста при удалении владельца или явном освобождении. */
void detach(void *record)
{
    FVM_FREExtension *extension = static_cast<FVM_FREExtension *>(record);
    fvm_fre_status_withdraw(extension, 0);
    extension->owner = 0;
    extension->sentinel = 0;
}


/* [GC:] EN: Balance the private sentinel pin and clear its release callback
 * before deleting extension. The owner's native operation remains guarded.
 * RU: Снять закрепление маркера и убрать его callback перед удалением
 * extension. Блокировка операций владельца сохраняется. */
void release_sentinel(FVM_FREExtension *extension)
{
    if (extension->sentinel)
    {
        FVM_Context *owner = extension->owner;
        FVM_Object *sentinel = extension->sentinel;
        fvm_gc_unpin(owner, sentinel);
        fvm_release_object_resource(owner, sentinel);
    }
}


/* EN: Validate a trusted terminated string under the name/type limit.
 * RU: Проверить строку доверенного модуля с нулём в пределах имени или типа. */
bool valid_text(const char *text)
{
    size_t length = 0;
    while (length <= FVM_FRE_NAME_LIMIT && text[length])
    {
        ++length;
    }
    return length <= FVM_FRE_NAME_LIMIT && fvm_utf8_validate(text, length, 0) == FVM_UTF8_OK;
}


/* EN: Copy count names and callback pairs into an unpublished context. Reject
 * duplicates and any invalid record, including ones never requested by name.
 * RU: Скопировать count имён и обработчиков в неопубликованный context.
 * Отклонить повторы и неверные записи, даже если их никогда не запросят. */
FVM_Result copy_table(FVM_FREContext *context, uint32_t count, const FRENamedFunction *table)
{
    if (count > FVM_FRE_FUNCTION_LIMIT || (count && !table))
    {
        return FVM_UNSUPPORTED;
    }
    for (uint32_t i = 0; i < count; ++i)
    {
        const char *name = reinterpret_cast<const char *>(table[i].name);
        if (!name || !*name || !valid_text(name) || !table[i].function)
        {
            return FVM_UNSUPPORTED;
        }
        const fvm_detail::string key(name);
        if (context->functions.find(key) != context->functions.end())
        {
            return FVM_UNSUPPORTED;
        }
        FREBinding &binding = context->functions[key];
        binding.context = context;
        binding.call = table[i].function;
        binding.data = table[i].functionData;
        binding.function = 0;
    }
    return FVM_OK;
}


/* EN: Finalize the active context once while its native data is still visible.
 * RU: Однократно завершить активный context с доступом к нативным данным. */
FVM_Result finalize(FVM_FREContext *context)
{
    fvm_fre_status_withdraw(context->extension, context);
    try
    {
        if (context->extension->finish)
        {
            fvm_fre::Frame frame(context->budget);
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


/* [GC:] EN: Enter a live lease on owner. The receiver is unused. Marshal argc
 * borrowed argv values and copy the successful result to out.
 * RU: Войти в живую регистрацию owner без использования получателя.
 * Передать argc аргументов argv и записать успешный результат в out. */
FVM_Result invoke(FVM_Context *owner, FVM_Object *, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *userdata)
{
    FREBinding *binding = static_cast<FREBinding *>(userdata);
    FVM_FREContext *context = binding->context;
    FVM_FREExtension *extension = context->extension;
    if (owner != extension->owner || !available(owner) || extension->busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Operation operation(extension, context);
    return fvm_fre_invoke(owner, context->token, binding->call, binding->data, argc, argv, out);
}
}


/* [GC:] EN: Pin an owner sentinel before invoking a trusted initializer.
 * RU: Закрепить маркер владельца перед вызовом инициализатора. См. fre.h. */
extern "C" FVM_Result fvm_fre_extension_open(FVM_Context *owner, FREInitializer initializer,
    FREFinalizer finalizer, FVM_FREExtension **out)
{
    if (!available(owner) || !initializer || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FREExtension *extension = new (std::nothrow) FVM_FREExtension();
    if (!extension)
    {
        return FVM_OUT_OF_MEMORY;
    }
    extension->owner = owner;
    extension->close = finalizer;
    FVM_Result status;
    {
        Operation operation(extension, 0);
        FVM_Object *object = 0;
        status = fvm_object_create(owner, &object);
        if (status == FVM_OK)
        {
            status = fvm_gc_pin(owner, object);
            if (status == FVM_OK)
            {
                status = fvm_userdata_attach(owner, object, extension, detach);
                if (status != FVM_OK)
                {
                    fvm_gc_unpin(owner, object);
                }
            }
        }
        if (status == FVM_OK)
        {
            extension->sentinel = object;
            try
            {
                initializer(&extension->data, &extension->init, &extension->finish);
                if (!extension->init)
                {
                    status = FVM_UNSUPPORTED;
                }
            }
            catch (...)
            {
                status = FVM_ERROR;
            }
            if (status != FVM_OK)
            {
                try
                {
                    if (finalizer)
                    {
                        finalizer(extension->data);
                    }
                }
                catch (...)
                {
                    status = FVM_ERROR;
                }
                release_sentinel(extension);
            }
        }
    }
    if (status != FVM_OK)
    {
        delete extension;
        return status;
    }
    *out = extension;
    return FVM_OK;
}


/* EN: Initialize one private context and copy its complete export table.
 * RU: Инициализировать частный контекст и скопировать всю таблицу. См. fre.h. */
extern "C" FVM_Result fvm_fre_context_create(FVM_FREExtension *extension,
    const char *type, FVM_FREContext **out)
{
    if (!extension || extension->busy || !available(extension->owner) || !out ||
        (type && !valid_text(type)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FREContext *context;
    try
    {
        context = new FVM_FREContext;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    context->extension = extension;
    context->budget = fvm_fre::budget_for(extension->owner);
    context->data = 0;
    context->token = reinterpret_cast<FREContext>(fvm_fre_next_token());
    if (!context->token)
    {
        delete context;
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result status;
    {
        Operation operation(extension, context);
        fvm_fre_status_register(context);
        const FRENamedFunction *table = 0;
        uint32_t count = 0;
        try
        {
            {
                fvm_fre::Frame frame(context->budget);
                fvm_fre::Activation scope(frame);
                extension->init(extension->data, reinterpret_cast<const uint8_t *>(type),
                    context->token, &count, &table);
            }
            status = copy_table(context, count, table);
        }
        catch (const std::bad_alloc &)
        {
            status = FVM_OUT_OF_MEMORY;
        }
        catch (...)
        {
            status = FVM_ERROR;
        }
        if (status != FVM_OK && finalize(context) != FVM_OK)
        {
            status = FVM_ERROR;
        }
    }
    if (status != FVM_OK)
    {
        delete context;
        return status;
    }
    ++extension->contexts;
    *out = context;
    return FVM_OK;
}


/* [GC:] EN: Look up a counted name, creating and pinning the private lease once.
 * RU: По имени создать и закрепить частную функцию один раз. См. fre.h. */
extern "C" FVM_Result fvm_fre_context_function(FVM_FREContext *context,
    const char *name, size_t length, FVM_Object **out)
{
    if (!context || !out || !name || !length || length > FVM_FRE_NAME_LIMIT ||
        std::memchr(name, 0, length) || fvm_utf8_validate(name, length, 0) != FVM_UTF8_OK ||
        context->extension->busy || !available(context->extension->owner))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Context *owner = context->extension->owner;
    Operation operation(context->extension, 0);
    try
    {
        FRETable::iterator found = context->functions.find(fvm_detail::string(name, length));
        if (found == context->functions.end())
        {
            return FVM_NOT_FOUND;
        }
        FREBinding &binding = found->second;
        if (!binding.function)
        {
            context->leases.push_back(0);
            FVM_NativeLease &lease = context->leases.back();
            FVM_Object *function = 0;
            FVM_Result status = fvm_native_lease_create(owner, invoke, &binding, 0, &function, &lease);
            if (status == FVM_OK)
            {
                status = fvm_gc_pin(owner, function);
                if (status != FVM_OK)
                {
                    fvm_native_lease_revoke(owner, lease);
                }
            }
            if (status != FVM_OK)
            {
                context->leases.pop_back();
                return status;
            }
            binding.function = function;
        }
        *out = binding.function;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Revoke all context leases before dropping pins and calling the finalizer.
 * RU: Отозвать всю группу до снятия закреплений и финализации. См. fre.h. */
extern "C" FVM_Result fvm_fre_context_dispose(FVM_FREContext *context)
{
    if (!context || active || context->extension->busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FREExtension *extension = context->extension;
    FVM_Context *owner = extension->owner;
    if (owner && !available(owner))
    {
        return FVM_INVALID_ARGUMENT;
    }
    Operation operation(extension, context);
    if (owner)
    {
        FVM_Result status = fvm_native_lease_revoke_many(owner,
            context->leases.begin(), context->leases.size());
        if (status != FVM_OK)
        {
            return status;
        }
        for (FRETable::iterator it = context->functions.begin(); it != context->functions.end(); ++it)
        {
            if (it->second.function)
            {
                fvm_gc_unpin(owner, it->second.function);
            }
        }
    }
    FVM_Result status = finalize(context);
    --extension->contexts;
    delete context;
    return status;
}


/* [GC:] EN: Close a childless extension, including a detached owner.
 * RU: Закрыть расширение без экземпляров, в том числе после удаления VM. */
extern "C" FVM_Result fvm_fre_extension_close(FVM_FREExtension *extension)
{
    if (!extension || active || extension->busy || extension->contexts ||
        (extension->owner && !available(extension->owner)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = FVM_OK;
    {
        Operation operation(extension, 0);
        try
        {
            if (extension->close)
            {
                extension->close(extension->data);
            }
        }
        catch (...)
        {
            status = FVM_ERROR;
        }
        release_sentinel(extension);
    }
    delete extension;
    return status;
}


/* EN: Return only the current native context's borrowed pointer.
 * RU: Вернуть заимствованный указатель только текущего контекста. */
extern "C" FREResult FREGetContextNativeData(FREContext context, void **out)
{
    if (!active)
    {
        return FRE_WRONG_THREAD;
    }
    if (fvm_fre::holding_bytes())
    {
        return FRE_ILLEGAL_STATE;
    }
    if (active->token != context || !out)
    {
        return FRE_INVALID_ARGUMENT;
    }
    *out = active->data;
    return FRE_OK;
}


/* EN: Associate a borrowed native pointer with this callback's context.
 * RU: Связать заимствованный указатель с контекстом этого вызова. */
extern "C" FREResult FRESetContextNativeData(FREContext context, void *data)
{
    if (!active)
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
    active->data = data;
    return FRE_OK;
}


/* EN: Borrow the context only while guarded by Operation on this thread.
 * RU: Заимствовать контекст только под защитой Operation в этом потоке. */
FVM_FREContext *fvm_fre_active_context()
{
    return active;
}


/* EN: Reuse the owner guard for status consumption outside FRE callbacks.
 * RU: Проверять готовность владельца context вне обработчиков FRE. */
bool fvm_fre_status_ready(FVM_FREContext *context)
{
    return context && !context->extension->busy && available(context->extension->owner);
}
