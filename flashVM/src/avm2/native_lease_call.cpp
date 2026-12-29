/* Copyright (c) 2026 bhgv
 * [GC:] EN: Pass verified AVM2 arguments through the existing native lease gate.
 * RU: Передавать проверенные аргументы AVM2 через существующий шлюз lease.
 */
#include "native_lease_call.hpp"
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "../avm1/encoding_constants.h"
#include "../core/execution_work_scope.hpp"
#include "flashvm/function.h"
#include <climits>

namespace fvm_avm2
{

/* EN/RU: See native_lease_call.hpp. / См. native_lease_call.hpp. */
FVM_Result invoke_native_lease(FVM_Context *context, FVM_Object *function,
    const FVM_Value &receiver, size_t count, const FVM_Value *args, size_t available,
    unsigned int depth, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    if (!context || !function || function->owner != context || !fvm_native_lease_function(function) ||
        (count && !args))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH)
    {
        return FVM_ERROR;
    }
    /* EN: Bound the count and logical function/argument root snapshot before
     * narrowing to the C callback's unsigned int count.
     * RU: Ограничить счётчик и логический снимок корней до сужения в unsigned int. */
    if (count > UINT_MAX || count >= available / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Object *self = 0;
    if (receiver.type == FVM_VALUE_OBJECT && receiver.object && receiver.object->owner == context)
    {
        self = receiver.object;
    }
    else if (receiver.type != FVM_VALUE_NULL && receiver.type != FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeTypeError, "Native lease receiver must be an object or null",
            FVM_AVM2_COERCION_ERROR);
    }
    const FVM_Result ready = work.step();
    if (ready != FVM_OK)
    {
        return ready;
    }
    /* [GC:] EN: The common C entry snapshots args/function/receiver, validates
     * return values and retains the gate anchor across the callback. A null
     * receiver follows the existing C API's global-receiver convention.
     * RU: Общий вход C удерживает args/function/receiver и anchor, проверяет
     * результат. Null-получатель следует существующему правилу глобального. */
    return fvm_function_invoke(context, function, self, static_cast<unsigned int>(count), args, &out);
}
}
