/* Copyright (c) 2026 bhgv
 * EN: Deliver a credited terminal wakeup on the AVM2 movie owner.
 * RU: Доставлять уведомление терминала с кредитами владельцу фильма AVM2.
 */
#include "player_terminal.h"
#include "../avm2/bound_method.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/runtime.hpp"
#include <new>


/* EN/RU: See player_terminal.h. / См. player_terminal.h. */
extern "C" int fvm_styxrpc_player_avm2_callback(FVM_Context *context, const FVM_Value *callback)
{
    return callback && callback->type == FVM_VALUE_OBJECT && callback->object &&
        callback->object->owner == context && callback->object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION;
}


/* [GC:] EN/RU: See player_terminal.h. / См. player_terminal.h. */
extern "C" FVM_Result fvm_styxrpc_player_avm2_turn(FVM_Context *context, const FVM_Value *callback, FVM_Value *out)
{
    if (!fvm_styxrpc_player_avm2_callback(context, callback) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionWorkScope work(context);
        fvm_value_undefined(out);
        return fvm_avm2::deliver_function(callback->object, 0, 0, work, 0, out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
