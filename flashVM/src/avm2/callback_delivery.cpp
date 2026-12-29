/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver outside-script AVM2 callbacks through the shared invocation gate.
 * RU: Доставлять вызовы AVM2 извне скрипта через общий шлюз вызова.
 */
#include "bound_method.hpp"
#include "native_lease_call.hpp"
#include "domain_resource.hpp"
#include "loader_scope.hpp"

namespace fvm_avm2
{
namespace
{
/* EN: Guard the execution entry from host reentry until the callback has returned.
 * RU: Защитить вход от повторного вызова хостом до возврата обработчика. */
class CallbackEntry
{
    FVM_Context *context_; /* Owner whose AVM2 stack becomes active. */

  public:


    /* EN: Mark context active at a verified outside-script call site.
     * RU: Отметить context активным при вызове извне скрипта. */
    explicit CallbackEntry(FVM_Context *context) : context_(context)
    {
        context_->avm2_running = true;
    }


    /* EN: Clear the active state on returns and exceptions.
     * RU: Снять признак активности при возврате и исключении. */
    ~CallbackEntry()
    {
        context_->avm2_running = false;
    }
};
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result deliver_method(FVM_Object *bound, const FVM_Value &event, FVM_ExecutionWorkScope &work)
{
    return deliver_function(bound, 1, &event, work);
}


/* EN/RU: See bound_method.hpp. / См. bound_method.hpp. */
FVM_Result deliver_function(FVM_Object *bound, size_t count, const FVM_Value *args, FVM_ExecutionWorkScope &work,
                           const FVM_Value *client, FVM_Value *out)
{
    if (!bound || !bound->owner)
    {
        return FVM_OK;
    }
    FVM_Context *context = bound->owner;
    /* EN: A lease is owned by the context, not a bytecode domain. A saved
     * revoked gate still enters invoke_function and reports NOT_FOUND.
     * RU: Lease принадлежит контексту, не домену ABC. Отозванная сохранённая
     * функция по-прежнему проходит invoke_function и возвращает NOT_FOUND. */
    if (!fvm_native_lease_function(bound))
    {
        if (bound->resource_kind != FVM_RESOURCE_AVM2_FUNCTION)
        {
            return FVM_OK;
        }
        FVM_Object *domain = function_domain(bound);
        FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
        if (!movie || movie->fault != FVM_OK || !loader_scope_active(domain))
        {
            return FVM_OK;
        }
    }
    if (context->avm2_running)
    {
        return FVM_ERROR;
    }
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
    FVM_Value ignored;
    FVM_Value receiver;
    default_value(ObjectType, receiver);
    CallbackEntry active(context);
    return invoke_function(context, bound, client ? *client : receiver, count, args, limit, 0, work, out ? *out : ignored);
}
}
