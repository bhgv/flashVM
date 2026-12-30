/* Copyright (c) 2026 bhgv
 * [GC:] EN: Isolated tab-stop snapshots for FTE.
 * RU: Изолированные снимки табуляции для FTE.
 */
#include "fte_config.hpp"
#include "vector_value.hpp"
#include "loader_state.hpp"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "../capi/text_layout_constants.h"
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
        FVM_Value value = target.elements[i];
        status = clone_fte_config(*source->elements[i].object, value);
        if (status == FVM_OK)
        {
            target.elements.set(i, value);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    out = copy;
    return FVM_OK;
}

/* [GC:] EN/RU: Contract in fte_config.hpp. / Контракт в fte_config.hpp. */
FVM_Result read_fte_tabs(FVM_Context *context, const FVM_Value &input,
    double *positions, FVM_TextTabAlignment *alignments, size_t capacity, size_t &count)
{
    if (input.type == FVM_VALUE_NULL)
    {
        count = 0;
        return FVM_OK;
    }
    const VectorValue *source = vector_value(context, input);
    if (!source || source->type != VectorTabStopType || !positions || !alignments)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (source->elements.size() > capacity)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_ExecutionWorkScope work(context);
    double previous = -1;
    for (size_t i = 0; i < source->elements.size(); ++i)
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
        const FVM_Value alignment = load_slot(tab.object, LibraryFirst);
        const FVM_Value position = load_slot(tab.object, LibrarySecond);
        if (position.type != FVM_VALUE_NUMBER ||
            !(position.number >= 0 && position.number <= FVM_TEXT_LAYOUT_MAX_EXTENT &&
              position.number > previous))
        {
            return FVM_UNSUPPORTED;
        }
        FVM_TextTabAlignment descriptor = {FVM_TEXT_TAB_START, 0, 0};
        if (core_name(alignment, "center"))
        {
            descriptor.anchor = FVM_TEXT_TAB_CENTER;
        }
        else if (core_name(alignment, "end"))
        {
            descriptor.anchor = FVM_TEXT_TAB_END;
        }
        else if (core_name(alignment, "decimal"))
        {
            const FVM_Value token = load_slot(tab.object, LibraryFirst + 2);
            if (token.type != FVM_VALUE_STRING || !token.string)
            {
                return FVM_INVALID_ARGUMENT;
            }
            descriptor.anchor = FVM_TEXT_TAB_DECIMAL;
            descriptor.token = token.string;
            descriptor.token_size = fvm_value_string_size(&token);
            if (descriptor.token_size > FVM_TEXT_TAB_MAX_TOKEN_BYTES)
            {
                return FVM_UNSUPPORTED;
            }
        }
        else if (!core_name(alignment, "start"))
        {
            return FVM_INVALID_ARGUMENT;
        }
        alignments[i] = descriptor;
        positions[i] = position.number;
        previous = position.number;
    }
    count = source->elements.size();
    return FVM_OK;
}

}
