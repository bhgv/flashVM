/* Copyright (c) 2027 bhgv
 * [GC:] EN: Run an explicitly supplied AVM2 closure on a plain Object.
 * RU: Выполнить явно переданное замыкание AVM2 на обычном Object.
 */


#include "fre_air_caller.hpp"
#include "fre_context_private.hpp"
#include "../avm2/bound_method.hpp"
#include "../avm2/loader_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/exception.h"
#include "../core/execution_work_scope.hpp"
#include "../avm2/abc_ids.h"
#include <algorithm>
#include <cstring>

namespace
{
using fvm_fre::Frame;


/* [GC:] EN: Hide native tokens while guest code is running. The extension's
 * operation guard and all rooted values remain linked until the call returns.
 * RU: На время выполнения скрипта скрыть нативные токены. Защита расширения
 * и все корни остаются на месте до возврата из вызова. */
struct SuspendTokens
{
    Frame *prior; /* Outer handles / Внешние токены. */


    /* EN: Suspend the active callback. RU: Приостановить текущий обработчик. */
    SuspendTokens() : prior(fvm_fre::current)
    {
        fvm_fre::current = 0;
    }


    /* EN: Restore handles on all exits. RU: Восстановить токены при любом выходе. */
    ~SuspendTokens()
    {
        fvm_fre::current = prior;
    }
};


/* [GC:] EN: Copy result to the optional slot after script execution. A
 * returned undefined has no FRE value. Capture a thrown value separately.
 * RU: Скопировать результат в необязательный слот. Возвращённый undefined
 * не имеет значения FRE. Перехватить брошенное значение отдельно. */
FREResult guest_result(Frame &frame, fvm_fre::AirCaller &caller, FVM_Result status, FVM_Value &result,
    FREObject *out, FREObject *thrown)
{
    if (status == FVM_EXCEPTION && frame.owner->exception_pending)
    {
        result = frame.owner->exception_value;
        fvm_exception_clear(frame.owner);
        if (thrown)
        {
            const FREResult copied = frame.store(result,thrown,true);
            if (copied != FRE_OK)
            {
                return copied;
            }
        }
        return FRE_ACTIONSCRIPT_ERROR;
    }
    if (status != FVM_OK)
    {
        caller.failure = status;
        return fvm_fre_collections::result(status);
    }
    if (out && result.type == FVM_VALUE_UNDEFINED)
    {
        *out = 0;
        return FRE_OK;
    }
    return out ? frame.store(result,out,true) : FRE_OK;
}


/* [GC:] EN: Admit only an own named data field of receiver with a verified
 * live ABC closure. Copy argc native argv tokens before entering the guest.
 * out and thrown are independently optional. No host or prototype fallback.
 * RU: Разрешить только собственное именованное поле receiver с живым
 * замыканием ABC. Скопировать argc токенов argv до входа в скрипт.
 * Выходы out и thrown необязательны. Не искать в прототипах и функциях хоста. */
FREResult guest_method(Frame &frame, const FVM_Value &receiver, const char *name,
    uint32_t argc, FREObject *argv, FREObject *out, FREObject *thrown)
{
    fvm_fre::AirCaller *caller = fvm_fre::AirCaller::current;
    FVM_FREContext *active = fvm_fre_active_context();
    FVM_Context *owner = frame.owner;
    if (!caller || !active || active->dispatcher.function != caller->dispatcher ||
        active->extension->owner != owner || caller->failure != FVM_OK || owner->exception_pending ||
        owner->fault_pending || owner->destroying || owner->gc_releasing || owner->gc_collecting)
    {
        return FRE_ILLEGAL_STATE;
    }
    const FVM_Object &object = *receiver.object;
    if (receiver.metatable || static_cast<unsigned char>(name[0]) < 32U || !std::strcmp(name,"__proto__") ||
        object.accessors.get_entry(name) || object.watchers.get_entry(name))
    {
        return FRE_NO_SUCH_NAME;
    }
    const FVM_Value *field = object.properties.get(name);
    if (!field || field->type != FVM_VALUE_OBJECT || !field->object || field->metatable ||
        field->object->owner != owner || field->object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION ||
        fvm_avm2::function_index(field->object) == FVM_AVM2_NO_METHOD)
    {
        return FRE_NO_SUCH_NAME;
    }
    FVM_Object *function = field->object;
    if (!fvm_avm2::loader_scope_active(fvm_avm2::function_domain(function)))
    {
        return FRE_ILLEGAL_STATE;
    }
    const size_t limit = std::min(frame.available,caller->available);
    if (argc > limit/sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const size_t slots = argc*sizeof(FVM_Value);
    size_t bytes = slots;
    fvm_detail::vector<FVM_Value> values(argc);
    FVM_ValueVectorRootScope roots(owner,values);
    for (size_t i = 0; i < argc; ++i)
    {
        const FVM_Value *entry = frame.find(argv[i]);
        if (!entry)
        {
            return FRE_INVALID_OBJECT;
        }
        if (entry->type == FVM_VALUE_STRING)
        {
            if (entry->string_size >= limit-bytes)
            {
                return FRE_INSUFFICIENT_MEMORY;
            }
            bytes += entry->string_size+1;
        }
        values[i] = *entry;
    }
    FVM_Result status = caller->work.step();
    for (size_t i = 0; status == FVM_OK && i < argc; ++i)
    {
        status = caller->work.step();
        if (status == FVM_OK)
        {
            status = fvm_native_result(owner,FVM_OK,&values[i]);
        }
    }
    if (status != FVM_OK)
    {
        caller->failure = status;
        return fvm_fre_collections::result(status);
    }
    /* [GC:] EN: Strings can escape through guest writes. Charge VM copies
     * even if the guest later throws. RU: Строки могут остаться в полях
     * скрипта. Учесть их копии и при последующем исключении. */
    frame.available -= bytes;
    FVM_Value result;
    fvm_value_undefined(&result);
    {
        SuspendTokens suspended;
        status = fvm_avm2::invoke_function(owner,function,receiver,argc,argc ? values.begin() : 0,
            limit-bytes,caller->depth+1,caller->work,result);
    }
    return guest_result(frame,*caller,status,result,out,thrown);
}
}
