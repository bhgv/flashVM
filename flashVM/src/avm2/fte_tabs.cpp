/* Copyright (c) 2026 bhgv
 * [GC:] EN: Isolated tab-stop snapshots for FTE.
 * RU: Изолированные снимки табуляции для FTE.
 */
#include "fte_config.hpp"
#include "vector_value.hpp"
#include "loader_state.hpp"
#include "byte_array.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/execution_work_scope.hpp"

namespace fvm_avm2
{
/* [GC:] EN/RU: See fte_config.hpp. / См. fte_config.hpp. */
FVM_Result copy_fte_tabs(FVM_Context *context, const FVM_Value &input, FVM_Value &out)
{
    if (input.type == FVM_VALUE_NULL)
    {
        out = input;
        return FVM_OK;
    }
    const VectorValue *source = vector_value(context, input);
    if (!source || source->type != VectorTabStopType)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    const size_t count = source->elements.size();
    double previous = -1;
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        const FVM_Value &tab = source->elements[i];
        if (library_value_id(context, tab) != NativeTabStop)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const double position = load_slot(tab.object, LibrarySecond).number;
        if (!(position >= 0 && position > previous))
        {
            return FVM_INVALID_ARGUMENT;
        }
        previous = position;
    }
    FVM_Value copy;
    FVM_Result status = new_vector(context, VectorTabStopType, count, false, copy);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, copy.object);
    VectorValue &target = *vector_value(context, copy);
    for (size_t i = 0; i < count; ++i)
    {
        status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        status = clone_fte_config(*source->elements[i].object, target.elements[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    out = copy;
    return FVM_OK;
}
}
