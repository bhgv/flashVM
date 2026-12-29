/* Copyright (c) 2026 bhgv
 * [GC:] EN: Search native AS3 arrays and call AS3 functions over indexed values.
 * RU: Искать в нативных массивах AS3 и вызывать функции AS3 над их элементами.
 */
#include "air51_sequences.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "array_instance.hpp"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "builtin_version.hpp"
#include "host_bindings.hpp"
#include "native_lease_call.hpp"
#include "../core/numeric_words.hpp"
#include "../core/numeric_constants.h"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/table.h"

namespace fvm_avm2
{
namespace
{


/* EN: Resolve one supported Array operation. The order matches the name table.
 * RU: Определить операцию Array. Порядок соответствует таблице имён. */
enum ArrayMember
{
    ArrayIndexOf,     /* First equal element. */
    ArrayLastIndexOf, /* Last equal element. */
    ArrayEvery,       /* Stop at the first result other than true. */
    ArraySome,        /* Stop at the first true result. */
    ArrayForEach,     /* Run the callback for effects. */
    ArrayFilter,      /* Collect original values selected by the callback. */
    ArrayMap,         /* Collect callback results. */
    ArraySort,        /* Order values using flags or a callable comparator. */
    ArraySortOn,      /* Order values by named public fields. */
    NoArrayMember    /* Unrecognized property name. */
};


/* EN: Decode the counted key, without matching NUL-terminated prefixes.
 * RU: Распознать ключ с известной длиной, не сопоставляя префиксы до NUL. */
ArrayMember operation(const FVM_Value &key)
{
    const char *const names[NoArrayMember] = {
        "indexOf", "lastIndexOf", "every", "some", "forEach", "filter", "map", "sort", "sortOn"
    };
    for (size_t i = 0; i < NoArrayMember; ++i)
    {
        if (core_name(key, names[i]))
        {
            return static_cast<ArrayMember>(i);
        }
    }
    return NoArrayMember;
}


/* EN: Resolve a signed start against length. Use -1 for an empty reverse search.
 * RU: Вычислить знаковое начало поиска по length. Для пустого обратного поиска вернуть -1. */
double search_start(double first, unsigned long length, bool reverse)
{
    // EN: Clamp too-negative indices to zero in either direction.
    // RU: Слишком отрицательный индекс ограничивается нулём в обоих направлениях.
    if (first < 0)
    {
        first += length;
    }
    if (first < 0)
    {
        first = 0;
    }
    return reverse && first >= length ? static_cast<double>(length) - 1 : first;
}
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
bool array_receiver(FVM_Context *context, const FVM_Value &receiver)
{
    return receiver.type == FVM_VALUE_OBJECT && receiver.object && receiver.object->owner == context &&
        receiver.object->resource_kind == FVM_RESOURCE_ARRAY;
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
size_t collection_edit_arity(const FVM_Value &key, FVM_AVM2ApiProfile level)
{
    if (level < FVM_AVM2_API_FP19)
    {
        return FVM_AVM2_NO_METHOD;
    }
    return core_name(key, "insertAt") ? 2 : core_name(key, "removeAt") ? 1 : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
size_t array_member_arity(const FVM_Value &key, FVM_AVM2ApiProfile level)
{
    const ArrayMember member = operation(key);
    if (member == NoArrayMember)
    {
        return collection_edit_arity(key, level);
    }
    return member == ArraySort ? 0 : 2;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::array_scan_length(const FVM_Value &receiver, unsigned long &length)
{
    length = 0;
    if (receiver.type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    FVM_Value value, key;
    fvm_value_string(&key, "length");
    FVM_Result status = access_late(receiver, key, 0, value);
    if (status == FVM_NOT_FOUND)
    {
        return FVM_OK;
    }
    if (status == FVM_OK)
    {
        status = coerce_operand(value, UIntType, FVM_AVM2_NO_CLASS);
    }
    if (status == FVM_OK)
    {
        length = static_cast<unsigned long>(value.number);
    }
    return status;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::array_scan_element(const FVM_Value &receiver, unsigned long index, FVM_Value &out)
{
    if (array_receiver(script_.context, receiver))
    {
        return sealed_array(*receiver.object) ? read_sealed_array_element(script_.work, *receiver.object, index, out) :
            fvm_table_get_index(script_.context, receiver.object, index, &out);
    }
    FVM_Value name;
    fvm_value_number(&name, index);
    const FVM_Result status = access_late(receiver, name, 0, out);
    if (status == FVM_NOT_FOUND)
    {
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    return status;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::search_array(const FVM_Value &receiver, bool reverse, size_t count,
                                    const FVM_Value *args, FVM_Value &out)
{
    double first = reverse ? FVM_INT32_MAX_NUMBER : 0;
    if (count > 1)
    {
        FVM_Value offset = args[1];
        const FVM_Result status = coerce_operand(offset, IntType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        first = offset.number;
    }
    unsigned long length;
    FVM_Result status = array_scan_length(receiver, length);
    if (status != FVM_OK)
    {
        return status;
    }
    const int direction = reverse ? -1 : 1;
    for (double i = search_start(first, length, reverse); i >= 0 && i < length; i += direction)
    {
        status = script_.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Value value, equal;
        status = array_scan_element(receiver, static_cast<unsigned long>(i), value);
        if (status == FVM_OK)
        {
            status = scalar_pair(StrictEquals, value, args[0], equal);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (equal.boolean)
        {
            fvm_value_number(&out, fvm_numeric_signed_word(static_cast<unsigned long>(i)));
            return FVM_OK;
        }
    }
    fvm_value_number(&out, -1);
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::visit_array(const FVM_Value &receiver, const FVM_Value &key,
                                   size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (air51_collection_key(key))
    {
        return air51_collection(receiver, key, count, args, out);
    }
    const size_t edit = collection_edit_arity(key,
        native_api_level(script_.movie.swf_version, script_.movie.api_profile));
    if (edit != FVM_AVM2_NO_METHOD)
    {
        FVM_Context *context = script_.context;
        if (count != edit)
        {
            return raise_error(context, NativeArgumentError, "Wrong Array edit argument count",
                FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        if (!array_receiver(context, receiver))
        {
            return raise_error(context, NativeTypeError, "Expected Array receiver", 1034);
        }
        /* [GC:] EN: Coerce only the index before reading length. Keep the payload
         * rooted through valueOf and use the existing sparse splice transaction.
         * RU: Привести только индекс до чтения длины. Удерживать значение при
         * valueOf и использовать существующую транзакцию разреженного splice. */
        fvm_detail::vector<FVM_Value> values(3);
        FVM_ValueVectorRootScope roots(context, values);
        values[0] = args[0];
        const bool insert = edit == 2;
        if (insert)
        {
            values[2] = args[1];
        }
        unsigned long length = 0;
        FVM_Result status = coerce_operand(values[0], IntType, FVM_AVM2_NO_CLASS);
        if (status == FVM_OK)
        {
            status = array_scan_length(receiver, length);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        double index = values[0].number;
        if (index < 0)
        {
            index += length;
        }
        fvm_value_undefined(&out);
        if (!insert && (index < 0 || index >= length))
        {
            return FVM_OK;
        }
        /* EN: The shared legacy mover uses a signed length. Avoid wraparound.
         * RU: Общий перенос использует знаковую длину. Не допускать переполнения. */
        if (length > FVM_INT32_MAX_LONG || (insert && length == FVM_INT32_MAX_LONG))
        {
            return FVM_UNSUPPORTED;
        }
        fvm_value_number(&values[0], index < 0 ? 0 : index > length ? length : index);
        fvm_value_number(&values[1], insert ? 0 : 1);
        FVM_Value splice, removed;
        status = fvm_value_string(&splice, "splice");
        if (status != FVM_OK)
        {
            return status;
        }
        status = call_array_builtin(context, receiver.object, splice, insert ? 3 : 2, &values[0], removed);
        if (status != FVM_OK || insert)
        {
            return status;
        }
        if (!array_receiver(context, removed))
        {
            return FVM_ERROR;
        }
        FVM_ObjectRootScope retained(context, removed.object);
        return fvm_table_get_index(context, removed.object, 0, &out);
    }
    const ArrayMember member = operation(key);
    if (member == NoArrayMember)
    {
        return FVM_NOT_FOUND;
    }
    if (member == ArraySort || member == ArraySortOn)
    {
        return sort_array(receiver, member == ArraySortOn, count, args, out);
    }
    FVM_Context *context = script_.context;
    if (!count || count > 2)
    {
        return raise_error(context, NativeArgumentError, "Array method expects one or two arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (member == ArrayIndexOf || member == ArrayLastIndexOf)
    {
        return search_array(receiver, member == ArrayLastIndexOf, count, args, out);
    }
    const bool callable = args[0].type == FVM_VALUE_OBJECT && args[0].object &&
        args[0].object->owner == context && (args[0].object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION ||
        fvm_native_lease_function(args[0].object));
    if (!callable && args[0].type != FVM_VALUE_NULL && args[0].type != FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeTypeError, "Array callback must be a Function", FVM_AVM2_COERCION_ERROR);
    }
    FVM_Value callback_this;
    default_value(ObjectType, callback_this);
    if (count > 1)
    {
        callback_this = args[1];
    }
    if (callable && member != ArrayMap && callback_this.type != FVM_VALUE_NULL &&
        args[0].object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION && function_is_bound(args[0].object))
    {
        return raise_error(context, NativeTypeError, "A bound Array callback requires a null thisObject",
                           FVM_AVM2_ARRAY_BOUND_CALLBACK_ERROR);
    }
    const bool produces_array = member == ArrayMap || member == ArrayFilter;
    FVM_Object *result = 0;
    if (produces_array)
    {
        const FVM_Result status = fvm_array_create_like(context, 0, 0, &result, true);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_ObjectRootScope keep_result(context, result);
    unsigned long length = 0;
    if (callable)
    {
        const FVM_Result status = array_scan_length(receiver, length);
        if (status != FVM_OK)
        {
            return status;
        }
    }

    // [GC:] Keep the item and returned value alive independently of edits to the source array.
    // RU: Удерживать элемент и результат вызова независимо от изменений исходного массива.
    fvm_detail::vector<FVM_Value> values(4);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Value &element = values[0];
    FVM_Value &index = values[1];
    values[2] = receiver;
    FVM_Value &returned = values[3];
    fvm_value_undefined(&element);
    fvm_value_undefined(&index);
    fvm_value_undefined(&returned);
    unsigned long stored = 0;
    for (unsigned long i = 0; i < length; ++i)
    {
        FVM_Result status = script_.work.step();
        if (status == FVM_OK)
        {
            status = array_scan_element(receiver, i, element);
        }
        if (status == FVM_OK)
        {
            fvm_value_number(&index, i);
            status = call_value(args[0], callback_this, 3, values.begin(), returned);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        const bool selected = returned.type == FVM_VALUE_BOOLEAN && returned.boolean;
        if ((member == ArrayEvery && !selected) || (member == ArraySome && selected))
        {
            fvm_value_boolean(&out, selected);
            return FVM_OK;
        }
        if (member == ArrayMap || (member == ArrayFilter && selected))
        {
            status = fvm_array_store_own(context, result, stored, member == ArrayMap ? returned : element);
            if (status != FVM_OK)
            {
                return status;
            }
            ++stored;
        }
    }
    if (produces_array)
    {
        fvm_value_number(&result->resource_result, stored);
        out = fvm_movieclip_storage::object(result);
    }
    else if (member != ArrayForEach)
    {
        fvm_value_boolean(&out, member == ArrayEvery);
    }
    else
    {
        fvm_value_undefined(&out);
    }
    return FVM_OK;
}


/* EN: Restrict the Array bridge to supported native methods.
 * RU: Ограничить мост Array поддерживаемыми штатными методами. */
bool native_array_method(const FVM_Value &name)
{
    const char *const methods[] = {"push", "pop", "shift", "unshift", "slice", "splice", "concat",
                                   "join", "reverse", "toString", "toLocaleString", "hasOwnProperty",
                                   "propertyIsEnumerable", "isPrototypeOf"};
    for (size_t i = 0; i < sizeof(methods) / sizeof(*methods); ++i)
    {
        if (core_name(name, methods[i]))
        {
            return true;
        }
    }
    return false;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result call_array_builtin(FVM_Context *context, FVM_Object *owner, const FVM_Value &name,
    unsigned int count, const FVM_Value *args, FVM_Value &out)
{
    if (collection_edit_arity(name, FVM_AVM2_API_FP19) != FVM_AVM2_NO_METHOD)
    {
        return raise_error(context, NativeTypeError, "Array edit requires FP19", FVM_AVM2_NONCALLABLE_ERROR);
    }
    if (!context->array_builtin_prototype || !native_array_method(name))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value method;
    const FVM_Result result = fvm_object_get_bytes(context, context->array_builtin_prototype,
        name.string, fvm_value_string_size(&name), &method);
    if (result != FVM_OK)
    {
        return result;
    }
    return method.type == FVM_VALUE_OBJECT ?
        fvm_function_invoke(context, method.object, owner, count, args, &out) : FVM_UNSUPPORTED;
}
}
