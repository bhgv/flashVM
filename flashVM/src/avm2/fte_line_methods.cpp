/* Copyright (c) 2026 bhgv
 * [GC:] EN: AS3 method adapter shared by interpreter and native JIT dispatch.
 * RU: Адаптер методов AS3, общий для интерпретатора и нативной диспетчеризации JIT.
 */
#include "activation.hpp"
#include "native_library.hpp"
#include "fte_line_chain.h"
#include "fte_boundary.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "content_text.h"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::fte_block_method(FVM_Object &record, const FVM_Value &name,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    using namespace fvm_movieclip_storage;
    FVM_Context *context = record.owner;
    const bool create = core_name(name, "createTextLine");
    const bool release = core_name(name, "releaseLines");
    const bool lookup = core_name(name, "getTextLineAtCharIndex");
    FVM_FTEBoundaryKind kind;
    const bool boundary = fte_boundary_method(name, kind);
    const size_t arity = create ? 4 : release ? 2 : (lookup || boundary) ? 1 : 0;
    if (count > arity || (!create && count != arity))
    {
        return raise_error(context, NativeArgumentError, "Wrong TextBlock argument count", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!arity)
    {
        // EN: No retained line-creation cache. RU: Кэш создания строк не сохраняется.
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    fvm_detail::vector<FVM_Value> values(arity);
    FVM_ValueVectorRootScope roots(context, values);
    if (create)
    {
        values[0] = object(0);
        values[1] = number(FVM_FTE_MAX_LINE_WIDTH);
        values[2] = number(0);
        fvm_value_boolean(&values[3], 0);
    }
    const Type types[] = {TextLineType, NumberType, NumberType, BooleanType};
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result status = frame_.coerce_operand(values[i], create ? types[i] :
            release ? TextLineType : IntType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Result status = FVM_OK;
    if (create)
    {
        status = fvm_fte_create_text_line(context, &frame_.script_.movie, &record,
            values[0].object, values[1].number, values[2].number, values[3].boolean, &out);
    }
    else if (release)
    {
        status = fvm_fte_release_lines(context, &record, values[0].object, values[1].object);
        if (status == FVM_OK)
        {
            fvm_value_undefined(&out);
        }
    }
    else if (boundary)
    {
        long index = -1;
        status = fvm_fte_block_boundary(context, &record, static_cast<long>(values[0].number), kind, &index);
        if (status == FVM_OK)
        {
            out = number(static_cast<double>(index));
        }
    }
    else
    {
        status = fvm_fte_line_at_char(context, &record, static_cast<long>(values[0].number), &out);
    }
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, (lookup || boundary) ? NativeRangeError : NativeArgumentError,
            "Invalid TextBlock line range or options", (lookup || boundary) ? FVM_FTE_TEXT_RANGE_ERROR : 2004);
    }
    if (boundary && status == FVM_NOT_FOUND)
    {
        return raise_error(context, NativeError, "TextBlock boundary requires valid composed lines", 0);
    }
    if (status == FVM_UNSUPPORTED || status == FVM_NOT_FOUND)
    {
        return raise_error(context, NativeError, "Unsupported FTE line configuration or unavailable font", 0);
    }
    return status;
}
}
