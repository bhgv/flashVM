/* Copyright (c) 2026 bhgv
 * [GC:] EN: Materialize Function values and root their instances during construction.
 * RU: Создавать значения Function и удерживать их экземпляры во время конструирования.
 */
#include "function_constructor.hpp"
#include "bound_method.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "native_prototypes.hpp"
#include "loader_state.hpp"
#include "loader.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/property.h"

#define FVM_AVM2_FUNCTION_SOURCE_ERROR 1066 /* Runtime compilation via Function is unavailable. */

namespace fvm_avm2
{
using fvm_movieclip_storage::object;
namespace
{


/* [GC:] EN: Read the cached base Object prototype for a new native object.
 * RU: Прочитать сохранённый базовый прототип Object для нового нативного объекта. */
FVM_Result object_prototype(Script &script, FVM_Value &out)
{
    FVM_Value object_class, key;
    const FVM_Result result = builtin_class(script.movie, NativeObject, object_class);
    fvm_value_string(&key, "prototype");
    return result == FVM_OK ? read_native_prototype(script, object_class, key, out) : result;
}
}


/* [GC:] EN/RU: See function_constructor.hpp. / См. function_constructor.hpp. */
FVM_Result construct_empty_function(Script &script, size_t count, FVM_Value &out)
{
    FVM_Context *context = script.context;
    if (count)
    {
        return raise_error(context, NativeEvalError, "Function source compilation is unavailable",
            FVM_AVM2_FUNCTION_SOURCE_ERROR);
    }
    FVM_Value receiver, key, function;
    fvm_value_undefined(&receiver);
    fvm_value_string(&key, "Function");
    FVM_Result result = bind_core_method(script, receiver, key, 0, function, NativeFunction);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, function.object);
    FVM_Value prototype;
    result = read_function_instance_prototype(script, *function.object, prototype);
    if (result == FVM_OK)
    {
        function.object->prototype = prototype.object->prototype;
        out = function;
    }
    return result;
}


/* [GC:] EN/RU: See function_constructor.hpp. / См. function_constructor.hpp. */
FVM_Result read_function_instance_prototype(Script &script, FVM_Object &function, FVM_Value &out)
{
    const fvm_movieclip_storage::Properties::const_iterator prior = function.properties.find("prototype");
    if (prior != function.properties.end())
    {
        out = prior->second;
        return FVM_OK;
    }
    if (function_is_bound(&function))
    {
        out = object(0);
        return FVM_OK;
    }
    FVM_ObjectRootScope retained(script.context, &function);
    FVM_Value base;
    FVM_Result result = object_prototype(script, base);
    FVM_Object *instance_prototype = 0;
    if (result == FVM_OK)
    {
        result = fvm_object_create(script.context, &instance_prototype);
    }
    if (result == FVM_OK)
    {
        instance_prototype->resource_kind = FVM_RESOURCE_OBJECT;
        instance_prototype->prototype = base.object;
        instance_prototype->properties["constructor"] = object(&function);
        instance_prototype->attributes["constructor"] = FVM_PROPERTY_DONT_ENUM;
        function.properties["prototype"] = object(instance_prototype);
        function.attributes["prototype"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
        out = object(instance_prototype);
    }
    return result;
}


/* [GC:] EN/RU: See function_constructor.hpp. / См. function_constructor.hpp. */
FVM_Result write_function_instance_prototype(FVM_Context *context, FVM_Object &function, const FVM_Value &value)
{
    if (function_is_bound(&function))
    {
        return raise_error(context, NativeReferenceError, "Bound function prototype is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    return fvm_object_set(context, &function, "prototype", &value);
}


/* [GC:] EN/RU: See function_constructor.hpp. / См. function_constructor.hpp. */
FVM_Result construct_function_instance(Script &script, const FVM_Value &function, size_t count,
    const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out)
{
    if (function.type != FVM_VALUE_OBJECT || !function.object ||
        function.object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = script.context;
    if (function.object->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (function_is_bound(function.object))
    {
        return raise_error(context, NativeTypeError, "Cannot call a bound method as a constructor",
            FVM_AVM2_BOUND_CONSTRUCTOR_ERROR);
    }
    FVM_ObjectRootScope retained(context, function.object);
    FVM_Value prototype;
    FVM_Result result = read_function_instance_prototype(script, *function.object, prototype);
    if (result == FVM_OK && prototype.type != FVM_VALUE_OBJECT)
    {
        result = object_prototype(script, prototype);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope inherited(context, prototype.object);
    FVM_Object *instance = 0;
    result = fvm_object_create(context, &instance);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope created(context, instance);
    instance->resource_kind = FVM_RESOURCE_OBJECT;
    instance->prototype = prototype.object;
    const FVM_Value receiver = object(instance);
    FVM_Value returned;
    result = invoke_function(context, function.object, receiver, count, args, available, depth,
        script.work, returned);
    if (result == FVM_OK)
    {
        out = returned.type == FVM_VALUE_OBJECT || returned.type == FVM_VALUE_NULL ? returned : receiver;
    }
    return result;
}
}
