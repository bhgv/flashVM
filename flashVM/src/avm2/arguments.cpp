/* Copyright (c) 2026 bhgv
 * [GC:] EN: Build the per-call Array for ABC methods with NEED_ARGUMENTS.
 * RU: Создавать отдельный Array для вызовов ABC-методов с NEED_ARGUMENTS.
 */
#include "activation.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/property.h"

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::make_arguments(size_t count, const FVM_Value *args, FVM_Object *active)
{
    const size_t formals = method_.parameter_count;
    FVM_Value &list = locals_[formals + 1];
    FVM_Object *array = 0;
    FVM_Result status = fvm_array_create_like(script_.context, 0, static_cast<unsigned long>(count), &array, true);
    if (status != FVM_OK)
    {
        return status;
    }
    list = fvm_movieclip_storage::object(array);
    for (size_t i = 0; i < count; ++i)
    {
        status = script_.work.step();
        if (status == FVM_OK)
        {
            const FVM_Value &value = i < formals ? locals_[i + 1] : args[i];
            status = fvm_array_store_own(script_.context, array, static_cast<unsigned long>(i), value);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Value callee;
    status = active_function(active, callee);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep_callee(script_.context, callee.object);
    array->properties["callee"] = callee;
    array->attributes["callee"] = FVM_PROPERTY_DONT_ENUM;
    return FVM_OK;
}
}
