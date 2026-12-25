/* Copyright (c) 2026 bhgv
 * [GC:] EN: Search, copy, reverse and format dense typed Vectors in a rooted AVM2 frame.
 * RU: Искать, копировать, разворачивать и форматировать Vector в удерживаемом кадре AVM2.
 */
#include "activation.hpp"
#include "vector_value.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "../avm1/encoding_constants.h"
#include "../core/numeric_constants.h"
#include "../core/string_internal.hpp"
#include "../swf/format_constants.h"
#include <algorithm>
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* EN: Match the AS3 method name, excluding embedded-NUL aliases.
 * RU: Сопоставить имя метода AS3 без псевдонимов со встроенным NUL. */
enum SequenceMethod
{
    Reverse,      /* Reverse in place. */
    Slice,        /* Copy a clamped interval. */
    Concat,       /* Append same-specialization vectors. */
    IndexOf,      /* Search forwards. */
    LastIndexOf,  /* Search backwards. */
    Join,         /* Format with a caller-provided separator. */
    ToString,     /* Format with commas. */
    LocaleString, /* Format non-null entries with their locale methods. */
    Unknown       /* Leave other keys for the next dispatcher. */
};


/* EN: Decode a counted key using the order in SequenceMethod.
 * RU: Распознать ключ с известной длиной в порядке SequenceMethod. */
SequenceMethod identify(const FVM_Value &key)
{
    const char *const names[Unknown] = {
        "reverse", "slice", "concat", "indexOf", "lastIndexOf", "join", "toString", "toLocaleString"
    };
    for (size_t i = 0; i < Unknown; ++i)
    {
        if (core_name(key, names[i]))
        {
            return static_cast<SequenceMethod>(i);
        }
    }
    return Unknown;
}


/* [GC:] EN: Preflight sizes and types before allocating a shallow, non-fixed copy.
 * The receiver contributes [start,end), followed by every vector in args.
 * RU: Проверить размеры и типы до создания поверхностной копии переменной длины.
 * Сначала идёт диапазон [start,end) получателя, затем все векторы args. */
FVM_Result copy_sequence(Script &script, const VectorValue &source, size_t start, size_t end,
                         size_t count, const FVM_Value *args, FVM_Value &out)
{
    const size_t limit = byte_array_limit(script) / sizeof(FVM_Value);
    size_t length = end > start ? end - start : 0;
    if (length > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result step = script.work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        const VectorValue *other = vector_value(script.context, args[i]);
        if (!other || other->type != source.type)
        {
            return raise_error(script.context, NativeTypeError, "Vector.concat requires matching Vector types",
                               FVM_AVM2_COERCION_ERROR);
        }
        if (other->elements.size() > limit - length)
        {
            return FVM_OUT_OF_MEMORY;
        }
        length += other->elements.size();
    }
    const FVM_Result charged = charge_byte_array(script, length * sizeof(FVM_Value));
    if (charged != FVM_OK)
    {
        return charged;
    }
    const FVM_Result made = new_vector(script.context, source.type, length, false, out);
    if (made != FVM_OK)
    {
        return made;
    }
    /* [GC:] EN: No callbacks or allocations between creation and publication.
     * RU: Между созданием и публикацией нет вызовов скрипта и выделений памяти. */
    VectorValue &copy = *vector_value(script.context, out);
    size_t position = 0;
    for (size_t i = start; i < end; ++i)
    {
        copy.elements[position++] = source.elements[i];
    }
    for (size_t i = 0; i < count; ++i)
    {
        /* EN: SWF 10 inserts each argument at the original length (AVM+ bug 504525).
         * RU: SWF 10 вставляет каждый аргумент по исходной длине (ошибка AVM+ 504525). */
        const size_t index = script.movie.swf_version == FVM_SWF_VERSION_10 ? count - 1 - i : i;
        const VectorValue &other = *vector_value(script.context, args[index]);
        for (size_t j = 0; j < other.elements.size(); ++j)
        {
            copy.elements[position++] = other.elements[j];
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Keep the active receiver on the context's join stack across coercions.
 * RU: Удержать активный получатель в стеке join контекста на время приведений. */
struct JoinScope
{
    FVM_Context *context; /* Owner of the shared join stack. */


    /* [GC:] EN: Enter after checking depth and cycles. / RU: Войти после проверки глубины и циклов. */
    JoinScope(FVM_Context *owner, FVM_Object *object) : context(owner)
    {
        context->joining_arrays.push_back(object);
    }


    /* [GC:] EN: Restore the stack even on exception. / RU: Восстановить стек даже при исключении. */
    ~JoinScope()
    {
        context->joining_arrays.pop_back();
    }
};


/* EN: Append counted text to a bounded buffer, charging growth before copying.
 * RU: Дописать строку с длиной в ограниченный буфер, учтя рост до копирования. */
FVM_Result append_text(Script &script, Bytes &buffer, const FVM_Value &text)
{
    const size_t size = fvm_string_size(text);
    const size_t prior = buffer.size();
    if (size > byte_array_limit(script) - prior)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result status = resize_byte_array(script, buffer, prior + size);
    if (status == FVM_OK && size)
    {
        std::memcpy(buffer.begin() + prior, text.string, size);
    }
    return status;
}
}


/* EN: Keep the offset as Number until after negative adjustment and bounds checks.
 * RU: Сохранить тип Number до поправки на отрицательное смещение и проверки границ. */
size_t vector_clamp(double offset, size_t length)
{
    if (offset < 0)
    {
        offset += static_cast<double>(length);
    }
    if (!(offset > 0))
    {
        return 0;
    }
    return offset >= static_cast<double>(length) ? length : static_cast<size_t>(offset);
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
size_t vector_sequence_arity(const FVM_Value &key)
{
    const SequenceMethod method = identify(key);
    if (method == Unknown)
    {
        return FVM_AVM2_NO_METHOD;
    }
    return method == Slice || method == IndexOf || method == LastIndexOf ? 2 : method == Join ? 1 : 0;
}


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result VectorOperation::sequence(const FVM_Value &receiver, VectorValue &vector, const FVM_Value &key,
                                     size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    const SequenceMethod method = identify(key);
    if (method == Unknown)
    {
        return FVM_NOT_FOUND;
    }
    const bool search = method == IndexOf || method == LastIndexOf;
    if ((method != Concat && count > vector_sequence_arity(key)) || (search && !count))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Vector method arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (method == Reverse)
    {
        const FVM_Result status = charge_byte_array(script, vector.elements.size() * sizeof(FVM_Value));
        if (status == FVM_OK)
        {
            if (vector.elements.size() > 1)
            {
                std::reverse(vector.elements.begin(), vector.elements.end());
            }
            out = receiver;
        }
        return status;
    }
    if (method == Concat)
    {
        return copy_sequence(script, vector, 0, vector.elements.size(), count, args, out);
    }

    /* [GC:] EN: Keep converted operands independent of edits to the receiver in callbacks.
     * RU: Удержать приведённые операнды независимо от изменений получателя в функциях скрипта. */
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    if (method == Slice || search)
    {
        fvm_value_number(&values[0], 0);
        fvm_value_number(&values[1], method == IndexOf ? 0 : FVM_INT32_MAX_NUMBER);
        /* EN: Reference vectors search with an Object argument even for a narrower element type.
         * RU: При поиске в ссылочном векторе аргумент имеет тип Object даже для более узкого типа элементов. */
        const Type probe = vector_reference_elements(vector.type) ? VectorObjectType : vector.type;
        for (size_t i = 0; i < count; ++i)
        {
            values[i] = args[i];
            const FVM_Result status = search && i == 0 ? element(probe, values[i]) :
                frame_.coerce_operand(values[i], NumberType, FVM_AVM2_NO_CLASS);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        const size_t length = vector.elements.size();
        const size_t offset = vector_clamp(values[1].number, length);
        if (!search)
        {
            return copy_sequence(script, vector, vector_clamp(values[0].number, length), offset, 0, 0, out);
        }
        const bool backwards = method == LastIndexOf;
        size_t cursor = backwards && offset < length ? offset + 1 : offset;
        while (backwards ? cursor != 0 : cursor < length)
        {
            const size_t index = backwards ? --cursor : cursor++;
            FVM_Result status = script.work.step();
            if (status == FVM_OK)
            {
                status = frame_.scalar_pair(StrictEquals, vector.elements[index], values[0], values[1]);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            if (values[1].boolean)
            {
                fvm_value_number(&out, static_cast<double>(index));
                return FVM_OK;
            }
        }
        fvm_value_number(&out, -1);
        return FVM_OK;
    }

    for (size_t i = 0; i < context->joining_arrays.size(); ++i)
    {
        if (context->joining_arrays[i] == receiver.object)
        {
            return fvm_value_string(&out, "");
        }
    }
    if (context->joining_arrays.size() >= FVM_AVM1_MAX_SCRIPT_DEPTH)
    {
        return FVM_ERROR;
    }
    JoinScope joining(context, receiver.object);
    FVM_Value &separator = values[0];
    fvm_value_string(&separator, ",");
    if (count && args[0].type != FVM_VALUE_UNDEFINED && args[0].type != FVM_VALUE_NULL)
    {
        separator = args[0];
        const FVM_Result status = frame_.coerce_operand(separator, StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    Bytes text;
    const size_t length = vector.elements.size();
    for (size_t i = 0; i < length; ++i)
    {
        FVM_Result status = script.work.step();
        if (status == FVM_OK && i)
        {
            status = append_text(script, text, separator);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (i >= vector.elements.size())
        {
            return raise_error(context, NativeRangeError, "Vector index out of range", FVM_AVM2_VECTOR_INDEX_ERROR);
        }
        values[1] = vector.elements[i];
        if (method == LocaleString)
        {
            if (values[1].type == FVM_VALUE_NULL || values[1].type == FVM_VALUE_UNDEFINED)
            {
                continue;
            }
            if (values[1].type == FVM_VALUE_OBJECT)
            {
                status = frame_.call_late_property(values[1], key, 0, 0, values[2]);
                if (status != FVM_OK)
                {
                    return status;
                }
                values[1] = values[2];
            }
        }
        status = frame_.primitive(values[1], false, values[2]);
        if (status == FVM_OK)
        {
            status = frame_.coerce_operand(values[2], StringType, FVM_AVM2_NO_CLASS, true);
        }
        if (status == FVM_OK)
        {
            status = append_text(script, text, values[2]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    const char *data = text.empty() ? "" : reinterpret_cast<const char *>(text.begin());
    return fvm_native_result(context, fvm_value_string_bytes(&out, data, text.size()), &out);
}
}
