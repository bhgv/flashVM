/* Copyright (c) 2026 bhgv
 * [GC:] EN: Run typed Vector callbacks on the current rooted AVM2 frame.
 * RU: Выполнить обработчики Vector в текущем удерживаемом кадре AVM2.
 */
#include "activation.hpp"
#include "vector_value.hpp"
#include "abc_ids.h"
#include "bound_method.hpp"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "native_lease_call.hpp"
#include "loader.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Distinguish visitors, predicates and typed result builders.
 * RU: Различить обход, предикаты и формирование типизированного результата. */
enum CallbackMethod
{
    MapValues,    /* Convert callback outputs to the source specialization. */
    FilterValues, /* Retain original elements for true results. */
    SomeValue,    /* Stop at the first true result. */
    EveryValue,   /* Stop at the first non-true result. */
    VisitValues,  /* Invoke each callback for its side effects. */
    NoCallback    /* Continue normal member dispatch. */
};


/* EN: Match the complete counted key in CallbackMethod order.
 * RU: Сопоставить весь ключ с длиной в порядке CallbackMethod. */
CallbackMethod callback_method(const FVM_Value &key)
{
    const char *const names[NoCallback] = {"map", "filter", "some", "every", "forEach"};
    for (size_t i = 0; i < NoCallback; ++i)
    {
        if (core_name(key, names[i]))
        {
            return static_cast<CallbackMethod>(i);
        }
    }
    return NoCallback;
}
}


/* EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
size_t vector_callback_arity(const FVM_Value &key)
{
    return callback_method(key) == NoCallback ? FVM_AVM2_NO_METHOD : 2;
}


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result VectorOperation::callbacks(const FVM_Value &receiver, VectorValue &vector, const FVM_Value &key,
                                      size_t count, const FVM_Value *args, FVM_Value &out)
{
    const CallbackMethod method = callback_method(key);
    if (method == NoCallback)
    {
        return FVM_NOT_FOUND;
    }
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    if (!count || count > 2)
    {
        return raise_error(context, NativeArgumentError, "Vector callback expects one or two arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const FVM_Value &callback = args[0];
    const bool callable = callback.type == FVM_VALUE_OBJECT && callback.object &&
        callback.object->owner == context && (callback.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION ||
        fvm_native_lease_function(callback.object));
    if (!callable && callback.type != FVM_VALUE_NULL && callback.type != FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeTypeError, "Vector callback must be a Function", FVM_AVM2_COERCION_ERROR);
    }
    FVM_Value target;
    default_value(ObjectType, target);
    if (count == 2 && args[1].type != FVM_VALUE_UNDEFINED)
    {
        target = args[1];
    }
    const bool produces_vector = method == MapValues || method == FilterValues;
    /* EN: Only the shared Array predicates/visitor reject a bound callback with thisObject.
     * RU: Только общие с Array предикаты и обход запрещают привязанный метод с thisObject. */
    if (!produces_vector && callable && target.type != FVM_VALUE_NULL &&
        callback.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION && function_is_bound(callback.object))
    {
        return raise_error(context, NativeTypeError, "A bound Vector callback requires a null thisObject",
                           FVM_AVM2_ARRAY_BOUND_CALLBACK_ERROR);
    }

    /* [GC:] EN: The callback can shrink or reallocate the source. Keep a separate element,
     * index, receiver, return value and unpublished result, including across map coercion.
     * RU: Обработчик может уменьшить или переместить хранилище. Отдельно удержать элемент,
     * индекс, получатель, ответ и неопубликованный результат, в том числе при приведении map. */
    fvm_detail::vector<FVM_Value> values(5);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Value &item = values[0];
    FVM_Value &index = values[1];
    values[2] = receiver;
    FVM_Value &returned = values[3];
    FVM_Value &result = values[4];
    const size_t length = vector.elements.size();
    VectorValue *copy = 0;
    if (produces_vector)
    {
        const size_t capacity = method == MapValues || callable ? length : 0;
        if (capacity > byte_array_limit(script) / sizeof(FVM_Value))
        {
            return FVM_OUT_OF_MEMORY;
        }
        FVM_Result status = charge_byte_array(script, capacity * sizeof(FVM_Value));
        if (status == FVM_OK)
        {
            status = new_vector(context, vector.type, method == MapValues ? length : 0, false, result);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        copy = vector_value(context, result);
        if (method == FilterValues)
        {
            copy->elements.reserve(capacity);
        }
    }
    for (size_t i = 0; callable && i < length; ++i)
    {
        FVM_Result status = script.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (i >= vector.elements.size())
        {
            return raise_error(context, NativeRangeError, "Vector index out of range", FVM_AVM2_VECTOR_INDEX_ERROR);
        }
        item = vector.elements[i];
        fvm_value_number(&index, static_cast<double>(i));
        status = frame_.call_value(callback, target, 3, values.begin(), returned);
        if (status != FVM_OK)
        {
            return status;
        }
        const bool selected = returned.type == FVM_VALUE_BOOLEAN && returned.boolean;
        if ((method == SomeValue && selected) || (method == EveryValue && !selected))
        {
            fvm_value_boolean(&out, selected);
            return FVM_OK;
        }
        if (method == MapValues)
        {
            status = element(vector.type, returned);
            if (status != FVM_OK)
            {
                return status;
            }
            copy->elements.set(i, returned);
        }
        else if (method == FilterValues && selected)
        {
            copy->elements.push_back(item);
        }
    }
    if (produces_vector)
    {
        out = result;
    }
    else if (method == VisitValues)
    {
        fvm_value_undefined(&out);
    }
    else
    {
        fvm_value_boolean(&out, method == EveryValue);
    }
    return FVM_OK;
}
}
