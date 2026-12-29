/* Copyright (c) 2026 bhgv
 * [GC:] EN: Manage dense typed Vector values with shared work and allocation limits.
 * RU: Управлять плотными типизированными Vector с общим бюджетом работы и памяти.
 */
#include "activation.hpp"
#include "vector_value.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "../core/numeric_constants.h"
#include "../core/string_internal.hpp"
#include "../gc/common/edges.hpp"
#include "../standard/movieclip_storage.hpp"
#include <algorithm>
#include <memory>

namespace fvm_avm2
{
namespace
{


/* EN: Release vector storage on native object finalization.
 * RU: Освободить хранилище при финализации нативного объекта. */
void release_vector(void *resource)
{
    delete static_cast<VectorValue *>(resource);
}


/* EN: Make the initial element for the specialization type.
 * RU: Создать начальный элемент для типа специализации. */
void initial_element(Type type, FVM_Value &out)
{
    fvm_value_undefined(&out);
    if (vector_reference_elements(type))
    {
        out.type = FVM_VALUE_NULL;
    }
    else
    {
        fvm_value_number(&out, 0);
    }
}


/* EN: Recognize canonical unsigned decimal index keys (no aliases).
 * RU: Распознать канонические беззнаковые десятичные ключи без псевдонимов. */
bool index_key(const FVM_Value &key, size_t &index)
{
    if (key.type != FVM_VALUE_STRING)
    {
        return false;
    }
    const size_t size = fvm_string_size(key);
    if (!size || size > 10 || (size > 1 && key.string[0] == '0'))
    {
        return false;
    }
    unsigned long number = 0;
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned int digit = static_cast<unsigned char>(key.string[i]) - '0';
        if (digit > 9 || number > (FVM_UINT32_MASK - digit) / 10U)
        {
            return false;
        }
        number = number * 10U + digit;
    }
    index = static_cast<size_t>(number);
    return true;
}


/* EN: Report an index error without reading or mutating the vector.
 * RU: Сообщить ошибку индекса без чтения или изменения Vector. */
FVM_Result index_error(FVM_Context *context)
{
    return raise_error(context, NativeRangeError, "Vector index out of range", FVM_AVM2_VECTOR_INDEX_ERROR);
}


/* EN: Report a rejected length change of a fixed vector.
 * RU: Сообщить об отказе изменения длины фиксированного Vector. */
FVM_Result fixed_error(FVM_Context *context)
{
    return raise_error(context, NativeRangeError, "Cannot change fixed Vector length", FVM_AVM2_VECTOR_FIXED_ERROR);
}


/* EN: Limit packed element capacity and charge work before any publication.
 * RU: Ограничить ёмкость плотных элементов и учесть работу до публикации. */
FVM_Result resize_vector(Script &script, VectorValue &vector, size_t length)
{
    const size_t limit = byte_array_limit(script) / sizeof(FVM_Value);
    if (length > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t prior = vector.elements.size();
    const size_t capacity = vector.elements.capacity();
    const size_t changed = length > capacity ? length :
        (length > prior ? length - prior : prior - length);
    const FVM_Result status = charge_byte_array(script, changed * sizeof(FVM_Value));
    if (status != FVM_OK)
    {
        return status;
    }
    if (length > capacity)
    {
        const size_t growth = std::min(limit - capacity, std::max(capacity / 2, static_cast<size_t>(8)));
        vector.elements.reserve(std::max(length, capacity + growth));
    }
    vector.elements.resize(length);
    for (size_t i = prior; i < length; ++i)
    {
        initial_element(vector.type, vector.elements[i]);
    }
    return FVM_OK;
}
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
VectorValue *vector_value(FVM_Context *context, const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == context &&
        value.object->resource_kind == FVM_RESOURCE_AVM2_VECTOR ?
        static_cast<VectorValue *>(value.object->resource) : 0;
}


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
size_t vector_edges(const FVM_Object *object)
{
    return object->resource_kind == FVM_RESOURCE_AVM2_VECTOR ?
        static_cast<const VectorValue *>(object->resource)->elements.size() : 0;
}


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
void visit_vector(const FVM_Object *object, const FVM_GCVisitor &visitor)
{
    const VectorValue &vector = *static_cast<const VectorValue *>(object->resource);
    for (size_t i = 0; i < vector.elements.size(); ++i)
    {
        visitor.value(vector.elements[i]);
    }
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result apply_vector_type(Script &script, const FVM_Value &factory, size_t count,
                             const FVM_Value *args, FVM_Value &out)
{
    if (builtin_class_id(script.context, factory) != NativeVector)
    {
        return raise_error(script.context, NativeTypeError, "Target is not a generic class",
                           FVM_AVM2_APPLY_NONGENERIC_ERROR);
    }
    if (count != 1)
    {
        return raise_error(script.context, NativeTypeError, "Vector expects one type argument",
                           FVM_AVM2_TYPE_ARGUMENT_COUNT_ERROR);
    }
    const GlobalNative element = builtin_class_id(script.context, args[0]);
    const GlobalNative id = vector_class(element, args[0].type == FVM_VALUE_NULL);
    if (id == NoNative)
    {
        if (element != NoNative || matches_type(script.movie, args[0], ClassType, FVM_AVM2_NO_CLASS))
        {
            return FVM_UNSUPPORTED; /* Other element classes do not alias Vector.<Object>. */
        }
        return raise_error(script.context, NativeVerifyError, "Invalid generic type argument",
                           FVM_AVM2_CORRUPT_ABC_ERROR);
    }
    return builtin_class(script.movie, id, out);
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
size_t vector_arity(const FVM_Value &key, FVM_AVM2ApiProfile level)
{
    const size_t edit = collection_edit_arity(key, level);
    if (edit != FVM_AVM2_NO_METHOD)
    {
        return edit;
    }
    if (core_name(key, "sort"))
    {
        return 1;
    }
    if (core_name(key, "splice") || vector_callback_arity(key) != FVM_AVM2_NO_METHOD)
    {
        return 2;
    }
    return core_name(key, "push") || core_name(key, "pop") || core_name(key, "shift") ||
        core_name(key, "unshift") ? 0 : vector_sequence_arity(key);
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
bool vector_index_name(const FVM_Value &key)
{
    size_t index;
    return index_key(key, index);
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
bool has_vector_member(const VectorValue &vector, const FVM_Value &key, FVM_AVM2ApiProfile level)
{
    size_t index;
    return core_name(key, "length") || core_name(key, "fixed") ||
        vector_arity(key, level) != FVM_AVM2_NO_METHOD ||
        (index_key(key, index) && index < vector.elements.size());
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result read_vector(FVM_Context *context, const VectorValue &vector, const FVM_Value &key, FVM_Value &out)
{
    size_t index;
    if (core_name(key, "length"))
    {
        fvm_value_number(&out, static_cast<double>(vector.elements.size()));
    }
    else if (core_name(key, "fixed"))
    {
        fvm_value_boolean(&out, vector.fixed);
    }
    else if (index_key(key, index))
    {
        if (index >= vector.elements.size())
        {
            return index_error(context);
        }
        out = vector.elements[index];
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result VectorOperation::element(Type type, FVM_Value &value)
{
    const FVM_Result result = frame_.coerce_operand(value, vector_element_type(type), FVM_AVM2_NO_CLASS);
    if (result == FVM_ERROR && (type == VectorSpatialType || nested_vector_type(type) ||
        graphics_vector_type(type) || type == VectorContentElementType || type == VectorTabStopType ||
        type == VectorBitmapDataType))
    {
        return raise_error(frame_.script_.context, NativeTypeError, "Incompatible Vector element", FVM_AVM2_COERCION_ERROR);
    }
    return fvm_native_result(frame_.script_.context, result, &value);
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result VectorOperation::construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    if (id == NativeVector)
    {
        return raise_error(script.context, NativeTypeError, "Vector requires a type argument",
                           FVM_AVM2_NOT_A_CONSTRUCTOR_ERROR);
    }
    if (count > 2)
    {
        return raise_error(script.context, NativeArgumentError, "Vector expects length and fixed",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value length = fvm_movieclip_storage::number(0);
    FVM_Value fixed;
    fvm_value_boolean(&fixed, false);
    if (count)
    {
        length = args[0];
        const FVM_Result status = frame_.coerce_operand(length, UIntType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (count == 2)
    {
        fixed = args[1];
        const FVM_Result status = frame_.coerce_operand(fixed, BooleanType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    const size_t size = static_cast<size_t>(length.number);
    if (size > byte_array_limit(script) / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result status = charge_byte_array(script, size * sizeof(FVM_Value));
    return status == FVM_OK ? new_vector(script.context, vector_type(id), size, fixed.boolean != 0, out) : status;
}


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result new_vector(FVM_Context *context, Type type, size_t length, bool fixed, FVM_Value &out)
{
    if (!context || !vector_instance_type(type) || length > static_cast<size_t>(-1) / sizeof(FVM_Value))
    {
        return FVM_INVALID_ARGUMENT;
    }
    std::auto_ptr<VectorValue> vector(new VectorValue(type));
    vector->elements.resize(length);
    for (size_t i = 0; i < length; ++i)
    {
        initial_element(type, vector->elements[i]);
    }
    vector->fixed = fixed;
    FVM_Object *object = 0;
    const FVM_Result created = fvm_object_create(context, &object);
    if (created == FVM_OK)
    {
        object->resource_kind = FVM_RESOURCE_AVM2_VECTOR;
        object->resource = vector.release();
        object->release_resource = release_vector;
        out = fvm_movieclip_storage::object(object);
    }
    return created;
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result VectorOperation::write(VectorValue &vector, const FVM_Value &key, const FVM_Value &value)
{
    Script &script = frame_.script_;
    fvm_detail::vector<FVM_Value> converted(1);
    FVM_ValueVectorRootScope roots(script.context, converted);
    converted[0] = value;
    if (core_name(key, "fixed"))
    {
        const FVM_Result status = frame_.coerce_operand(converted[0], BooleanType, FVM_AVM2_NO_CLASS);
        if (status == FVM_OK)
        {
            vector.fixed = converted[0].boolean != 0;
        }
        return status;
    }
    if (core_name(key, "length"))
    {
        const FVM_Result status = frame_.coerce_operand(converted[0], UIntType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        return vector.fixed ? fixed_error(script.context) :
            resize_vector(script, vector, static_cast<size_t>(converted[0].number));
    }
    size_t index;
    if (!index_key(key, index))
    {
        return raise_error(script.context, NativeReferenceError, "Vector is sealed", FVM_AVM2_SEALED_WRITE_ERROR);
    }
    const FVM_Result status = element(vector.type, converted[0]);
    if (status != FVM_OK)
    {
        return status;
    }
    if (index > vector.elements.size() || (index == vector.elements.size() && vector.fixed))
    {
        return index_error(script.context);
    }
    if (index == vector.elements.size())
    {
        const FVM_Result grown = resize_vector(script, vector, index + 1);
        if (grown != FVM_OK)
        {
            return grown;
        }
    }
    vector.elements[index] = converted[0];
    return FVM_OK;
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result VectorOperation::method(VectorValue &vector, const FVM_Value &key, size_t count,
                                   const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    const bool front = core_name(key, "shift") || core_name(key, "unshift");
    const bool push = core_name(key, "push") || core_name(key, "unshift");
    if (!push && !front && !core_name(key, "pop"))
    {
        return FVM_NOT_FOUND;
    }
    if (!push && count)
    {
        return raise_error(script.context, NativeArgumentError, "Vector removal expects no arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (vector.fixed)
    {
        return fixed_error(script.context);
    }
    if (!push)
    {
        if (vector.elements.empty())
        {
            initial_element(vector.type, out);
            if (vector_reference_elements(vector.type))
            {
                fvm_value_undefined(&out);
            }
        }
        else
        {
            if (front)
            {
                const FVM_Result charged = charge_byte_array(script, vector.elements.size() * sizeof(FVM_Value));
                if (charged != FVM_OK)
                {
                    return charged;
                }
                out = vector.elements[0];
                std::copy(vector.elements.begin() + 1, vector.elements.end(), vector.elements.begin());
            }
            else
            {
                out = vector.elements.back();
            }
            vector.elements.pop_back();
        }
        return FVM_OK;
    }
    const size_t limit = byte_array_limit(script) / sizeof(FVM_Value);
    if (count > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result status = charge_byte_array(script, count * sizeof(FVM_Value));
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<FVM_Value> converted(count);
    FVM_ValueVectorRootScope roots(script.context, converted);
    for (size_t i = 0; i < count; ++i)
    {
        converted[i] = args[i];
        status = element(vector.type, converted[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    /* EN: Coercion can run user code. Recheck length and fixed after it.
     * RU: Приведение может выполнить пользовательский код. Перепроверить длину и fixed. */
    if (vector.fixed)
    {
        return fixed_error(script.context);
    }
    const size_t prior = vector.elements.size();
    if (prior > limit || count > limit - prior)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (front && count)
    {
        status = charge_byte_array(script, prior * sizeof(FVM_Value));
        if (status != FVM_OK)
        {
            return status;
        }
    }
    status = resize_vector(script, vector, prior + count);
    if (status != FVM_OK)
    {
        return status;
    }
    if (front && count && prior)
    {
        std::copy_backward(vector.elements.begin(), vector.elements.begin() + prior, vector.elements.end());
    }
    for (size_t i = 0; i < count; ++i)
    {
        vector.elements[(front ? 0 : prior) + i] = converted[i];
    }
    fvm_value_number(&out, static_cast<double>(vector.elements.size()));
    return FVM_OK;
}
}
