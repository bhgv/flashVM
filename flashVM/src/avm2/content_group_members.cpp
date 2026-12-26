/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind AS3 GroupElement properties and methods to shared C entry points.
 * RU: Связать свойства и методы AS3 GroupElement с общими точками входа C.
 */
#include "content_group.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "content_text.h"
#include "host_bindings.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Use a range exception for invalid element or UTF-16 indices.
 * RU: Использовать исключение диапазона для неверных индексов элементов или UTF-16. */
FVM_Result range_error(FVM_Context *context)
{
    return raise_error(context, NativeRangeError, "GroupElement index or range", FVM_FTE_TEXT_RANGE_ERROR);
}
}


/* EN/RU: See content_group.hpp. / См. content_group.hpp. */
FVM_Result group_error(FVM_Context *context, FVM_Result result)
{
    return result == FVM_INVALID_ARGUMENT ?
        raise_error(context, NativeArgumentError, "Invalid GroupElement children or rotation", 0) : result;
}


/* EN/RU: See content_group.hpp. / См. content_group.hpp. */
size_t group_arity(const FVM_Value &name)
{
    if (core_name(name, "getElementAt") || core_name(name, "getElementAtCharIndex") ||
        core_name(name, "getElementIndex") || core_name(name, "setElements") ||
        core_name(name, "ungroupElements"))
    {
        return 1U;
    }
    if (core_name(name, "groupElements") || core_name(name, "mergeTextElements") ||
        core_name(name, "splitTextElement"))
    {
        return 2U;
    }
    return core_name(name, "replaceElements") ? 3U : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::content_group_method(FVM_Object &record, const FVM_Value &name,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = record.owner;
    const size_t arity = group_arity(name);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (count != arity)
    {
        return raise_error(context, NativeArgumentError, "GroupElement argument count",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool set = core_name(name, "setElements");
    const bool replace = core_name(name, "replaceElements");
    const bool index_of = core_name(name, "getElementIndex");
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const Type type = set || (replace && i == 2U) ? VectorContentElementType :
            (index_of ? ContentElementType : IntType);
        const FVM_Result result = frame_.coerce_operand(values[i], type, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result == FVM_ERROR && type != IntType ?
                raise_error(context, NativeTypeError, "GroupElement operand type", FVM_AVM2_COERCION_ERROR) : result;
        }
    }
    // EN: Take the current snapshot only after argument coercions.
    // RU: Снять текущий снимок только после приведения аргументов.
    const VectorValue *children = group_children(record);
    const size_t size = children ? children->elements.size() : 0;
    if (index_of)
    {
        long index = -1;
        for (size_t i = 0; i < size; ++i)
        {
            const FVM_Result result = frame_.script_.work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (values[0].type == FVM_VALUE_OBJECT && values[0].object == children->elements[i].object)
            {
                index = static_cast<long>(i);
                break;
            }
        }
        fvm_value_number(&out, static_cast<double>(index));
        return FVM_OK;
    }
    if (set)
    {
        FVM_Value removed;
        const FVM_Result status = fvm_fte_group_replace(context, &record, 0,
            static_cast<long>(size), &values[0], &removed);
        if (status == FVM_OK)
        {
            fvm_value_undefined(&out);
        }
        return group_error(context, status);
    }
    const long first = static_cast<long>(values[0].number);
    const long last = count > 1U ? static_cast<long>(values[1].number) : 0;
    if (core_name(name, "getElementAtCharIndex"))
    {
        const FVM_Result result = fvm_fte_group_at_char(context, &record, first, &out);
        return result == FVM_INVALID_ARGUMENT ? range_error(context) : result;
    }
    if (core_name(name, "getElementAt"))
    {
        if (first < 0 || static_cast<size_t>(first) >= size)
        {
            return range_error(context);
        }
        out = children->elements[static_cast<size_t>(first)];
        return FVM_OK;
    }
    if (replace)
    {
        if (first < 0 || last < first || static_cast<size_t>(last) > size)
        {
            return range_error(context);
        }
        return group_error(context, fvm_fte_group_replace(context, &record, first, last, &values[2], &out));
    }
    FVM_FTEGroupEdit operation = FVM_FTE_GROUP_NEST;
    if (core_name(name, "ungroupElements"))
    {
        operation = FVM_FTE_GROUP_UNNEST;
    }
    else if (core_name(name, "mergeTextElements"))
    {
        operation = FVM_FTE_GROUP_MERGE;
    }
    else if (core_name(name, "splitTextElement"))
    {
        operation = FVM_FTE_GROUP_SPLIT;
    }
    const FVM_Result status = fvm_fte_group_edit(context, &record, operation, first, last, &out);
    return status == FVM_NOT_FOUND ? range_error(context) : group_error(context, status);
}
}
