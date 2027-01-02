/* Copyright (c) 2027 bhgv
 * [GC:] EN: Run an AVM2 closure or access public traits of an ABC instance.
 * RU: Выполнить замыкание AVM2 или обратиться к публичным членам экземпляра ABC.
 */


#include "fre_air_caller.hpp"
#include "fre_context_private.hpp"
#include "../avm2/bound_method.hpp"
#include "../avm2/domain_resource.hpp"
#include "../avm2/reflection.hpp"
#include "../avm2/instance.hpp"
#include "../avm2/loader_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/exception.h"
#include "../core/execution_work_scope.hpp"
#include "../avm2/abc_ids.h"
#include <algorithm>
#include <cstring>

/* [GC:] EN/RU: See fre_frame.hpp. / См. fre_frame.hpp. */
bool fvm_fre::instance_argument(FVM_Context *owner, const FVM_Value &value)
{
    if (!owner || value.type != FVM_VALUE_OBJECT || !value.object || value.metatable ||
        value.object->resource_kind != FVM_RESOURCE_AVM2_INSTANCE)
    {
        return false;
    }
    FVM_AVM2Movie *domain = fvm_avm2::instance_domain(owner,value);
    if (!domain || domain->fault != FVM_OK || !fvm_avm2::loader_scope_active(domain->resource))
    {
        return false;
    }
    const fvm_avm2::Instance target = fvm_avm2::instance(*domain,value);
    return target.storage == value.object && target.index != FVM_AVM2_NO_CLASS &&
        domain->classes[target.index].base == fvm_avm2::NativeObject;
}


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


/* [GC:] EN: Admit a public class trait or an own data field with a live
 * ABC closure. Copy argc native argv tokens before entering the guest.
 * An undefined receiver selects the constructor. Outputs are optional. No host or prototype fallback.
 * RU: Разрешить публичный член класса или собственное поле с живым
 * замыканием ABC. Скопировать argc токенов argv до входа в скрипт.
 * Для конструктора receiver равен undefined. Не искать в прототипах и функциях хоста. */
FREResult guest_method(Frame &frame, const FVM_Value &receiver, const char *name,
    uint32_t argc, FREObject *argv, FREObject *out, FREObject *thrown, bool property = false)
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
    const bool construct = receiver.type == FVM_VALUE_UNDEFINED;
    if (receiver.metatable || static_cast<unsigned char>(name[0]) < 32U || !std::strcmp(name,"__proto__") ||
        (!construct && (receiver.object->accessors.get_entry(name) || receiver.object->watchers.get_entry(name))))
    {
        return FRE_NO_SUCH_NAME;
    }
    FVM_AVM2Movie *domain = construct ? fvm_avm2_domain_plan(owner->avm2_calling_movie) :
        fvm_avm2::instance_domain(owner,receiver);
    if (construct && (!domain || domain->owner != owner || domain->fault != FVM_OK ||
        !fvm_avm2::loader_scope_active(domain->resource)))
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Object *function = 0;
    if (!domain)
    {
        const FVM_Value *field = receiver.object->properties.get(name);
        if (!field || field->type != FVM_VALUE_OBJECT || !field->object || field->metatable ||
            field->object->owner != owner || field->object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION ||
            fvm_avm2::function_index(field->object) == FVM_AVM2_NO_METHOD)
        {
            return FRE_NO_SUCH_NAME;
        }
        function = field->object;
        if (!fvm_avm2::loader_scope_active(fvm_avm2::function_domain(function)))
        {
            return FRE_ILLEGAL_STATE;
        }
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
        const FVM_Value *args = argc ? values.begin() : 0;
        if (domain)
        {
            status = construct ? fvm_avm2::construct_visible_instance(*domain,name,argc,args,limit-bytes,
                caller->depth+1,caller->work,result) : fvm_avm2::invoke_public_instance(owner,*domain,receiver,
                name,property,argc,args,limit-bytes,caller->depth+1,caller->work,result);
            if (status == FVM_NOT_FOUND)
            {
                return FRE_NO_SUCH_NAME;
            }
        }
        else
        {
            status = fvm_avm2::invoke_function(owner,function,receiver,argc,args,
                limit-bytes,caller->depth+1,caller->work,result);
        }
    }
    return guest_result(frame,*caller,status,result,out,thrown);
}
}


/* [GC:] EN/RU: See fre_frame.hpp. / См. fre_frame.hpp. */
FREResult fvm_fre::guest_property(FREObject token, const char *name, FREObject *input, FREObject *out, FREObject *thrown)
{
    Frame &frame = *current;
    return guest_method(frame,*frame.find(token),name,input ? 1U : 0U,input,out,thrown,true);
}


/* [GC:] EN/RU: See fre_air_caller.hpp. / См. fre_air_caller.hpp. */
FREResult fvm_fre::construct_guest(const char *name, uint32_t argc, FREObject *argv, FREObject *out, FREObject *thrown)
{
    if (!AirCaller::current)
    {
        return FRE_NO_SUCH_NAME;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    return guest_method(*current,receiver,name,argc,argv,out,thrown);
}
