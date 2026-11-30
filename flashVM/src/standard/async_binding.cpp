/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain the lexical definition of a detached function on its owner.
 * RU: Удерживать лексическое определение отдельной функции у её владельца.
 */
#include "async_capture.hpp"
#include "../avm1/handlers/support.hpp"
#include "../core/runtime.hpp"


/* [GC:] EN: Retain only the source scope, timeline and detached code for the wrapper.
 * RU: Удержать окружение, шкалу и отделённый код для вызываемой функции. */
FVM_Result fvm_async_capture_binding(FVM_Context *context, FVM_Object *source, FVM_Object *entry,
                                     const FVM_Value *names, FVM_Value *out)
{
    FVM_ExecutionRoots roots(context, 4);
    FVM_Value &wrapper = roots.values[0];
    wrapper.type = FVM_VALUE_OBJECT;
    FVM_Result status = fvm_object_create(context, &wrapper.object);
    if (status != FVM_OK)
    {
        return status;
    }
    roots.values[1].type = FVM_VALUE_OBJECT;
    roots.values[1].object = entry;
    status = fvm_object_set(context, wrapper.object, "entry", &roots.values[1]);
    if (status == FVM_OK && names && fvm_value_string_size(names))
    {
        FVM_Object *descriptor = source->resource_result.object;
        status = fvm_object_set(context, wrapper.object, "names", names);
        const char *const fields[] = {"closure", "base_clip"};
        for (unsigned i = 0; status == FVM_OK && i < 2; ++i)
        {
            status = fvm_object_get(context, descriptor, fields[i], &roots.values[2 + i]);
            if (status == FVM_OK)
            {
                if (i == 1 && roots.values[3].type != FVM_VALUE_OBJECT && context->avm1_target_clip)
                {
                    roots.values[3].type = FVM_VALUE_OBJECT;
                    roots.values[3].object = context->avm1_target_clip;
                }
                status = fvm_object_set(context, wrapper.object, fields[i], &roots.values[2 + i]);
            }
        }
    }
    if (status == FVM_OK)
    {
        *out = wrapper;
    }
    return status;
}


/* [GC:] EN: Resolve a previously retained definition scope at task launch.
 * RU: Найти ячейки в сохранённом окружении определения при запуске задачи. */
FVM_Result fvm_async_capture_from_binding(FVM_Context *context, FVM_Object *binding,
                                          FVM_AsyncCapture **out, FVM_Value *initial)
{
    FVM_Value scope, target, names;
    FVM_Result status = fvm_object_get(context, binding, "names", &names);
    if (status == FVM_OK)
    {
        status = fvm_object_get(context, binding, "closure", &scope);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_get(context, binding, "base_clip", &target);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    return fvm_async_capture_create(context, scope.type == FVM_VALUE_OBJECT ? scope.object : 0,
        target.type == FVM_VALUE_OBJECT ? target.object : 0, names, out, initial);
}
