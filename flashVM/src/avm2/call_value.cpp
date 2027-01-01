/* Copyright (c) 2026 bhgv
 * [GC:] EN: Call AVM2 values and dynamic data members in their lexical domain.
 * RU: Вызывать значения AVM2 и члены данных в их лексическом домене.
 */
#include "air51_sequences.hpp"
#include "native_library.hpp"
#include "url_variables.hpp"
#include "global_functions.hpp"
#include "slot_records.hpp"
#include "activation.hpp"
#include "vector_value.hpp"
#include "bitmap.hpp"
#include "byte_array.hpp"
#include "date.hpp"
#include "display_list.hpp"
#include "events.hpp"
#include "fre_status.hpp"
#include "graphics.hpp"
#include "matrix.hpp"
#include "native_prototypes.hpp"
#include "object_properties.hpp"
#include "display_transform.hpp"
#include "activation_slots.hpp"
#include "bound_method.hpp"
#include "../core/native_lease_internal.hpp"
#include "function_constructor.hpp"
#include "core_members.hpp"
#include "abc_ids.h"
#include "builtin_version.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "filters.hpp"
#include "font.hpp"
#include "loader.hpp"
#include "regexp.hpp"
#include "scene.hpp"
#include "simple_button.hpp"
#include "timeline_scenes.hpp"
#include "timer.hpp"
#include "scalar_classes.hpp"
#include "text_field.hpp"
#include "xml_value.hpp"
#include "../core/object_root_scope.hpp"
#include "../avm1/encoding_constants.h"
#include "../standard/movieclip_construction.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{


/* EN: Coerce the borrowed argument to a linked class or interface in its declaring domain.
 * Do not allocate an instance. Return an AS3 exception for wrong arity or incompatible input.
 * RU: Привести заимствованный аргумент к классу или интерфейсу в домене объявления.
 * Экземпляр не создаётся. При неверной арности или типе вернуть исключение AS3. */
static FVM_Result cast_class(const FVM_AVM2Movie &domain, const FVM_Value &klass,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (count != 1)
    {
        return raise_error(domain.owner, NativeArgumentError, "Class cast expects one value", FVM_AVM2_CLASS_COERCION_ARITY_ERROR);
    }
    const size_t index = class_index(domain, klass);
    if (index == FVM_AVM2_NO_CLASS)
    {
        return FVM_ERROR;
    }
    FVM_Value result = args[0];
    const FVM_Result status = coerce_linked(domain, result, ClassInstanceType, index);
    if (status == FVM_OK)
    {
        out = result;
    }
    return status == FVM_ERROR ?
        raise_error(domain.owner, NativeTypeError, "Incompatible value for linked class", FVM_AVM2_COERCION_ERROR) : status;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_value(const FVM_Value &function, const FVM_Value &receiver, size_t count,
                                  const FVM_Value *args, FVM_Value &out)
{
    const GlobalNative builtin = builtin_class_id(script_.context, function);
    if (builtin == NativeFunction)
    {
        return construct_empty_function(script_, count, out);
    }
    if (builtin == NativeXml || builtin == NativeXmlList)
    {
        return XmlOperation(*this).construct(builtin, count, args, false, out);
    }
    if (vector_type(builtin) != AnyType)
    {
        return VectorOperation(*this).convert(builtin, count, args, out);
    }
    if (builtin == NativeArray)
    {
        return construct_array(count, args, out);
    }
    if (builtin == NativeDate)
    {
        return date_call(script_.context, out);
    }
    if (builtin == NativeByteArray)
    {
        return ByteArrayOperation(*this).construct(true, count, args, out);
    }
    if (builtin == NativeRegExp)
    {
        return RegexOperation(*this).construct(true, count, args, out);
    }
    if (builtin == NativeObject)
    {
        return construct_object(count, args, out);
    }
    if (is_scalar_class(builtin))
    {
        return scalar_class_call(builtin, count, args, out);
    }
    if (builtin == NativeNamespace || builtin == NativeQName)
    {
        return LibraryOperation(*this).construct(builtin, count, args, out);
    }
    if (is_native_reference_cast(builtin))
    {
        return cast_native_reference(builtin, count, args, out);
    }
    if (is_error_type(error_type(builtin)))
    {
        return construct_error(script_.context, builtin, count, args, out);
    }
    if (const FVM_AVM2Movie *domain = fvm_avm2_class_domain(script_.context, function))
    {
        return cast_class(*domain, function, count, args, out);
    }
    if (function.type != FVM_VALUE_OBJECT || !function.object ||
        (function.object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION &&
         !fvm_native_lease_function(function.object)))
    {
        return raise_error(script_.context, NativeTypeError, "Value is not a function", FVM_AVM2_NONCALLABLE_ERROR);
    }
    return invoke_function(script_.context, function.object, receiver, count, args, available_, depth_ + 1,
        script_.work, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_data(const FVM_Value &owner, const FVM_Value &receiver, const FVM_Value &name,
                                 size_t count, const FVM_Value *args, FVM_Value &out)
{
    const FVM_Value *entry = fvm_fre_call_member(script_.context,owner,name);
    if (entry)
    {
        const FVM_Value function = *entry;
        return call_value(function,receiver,count,args,out);
    }
    if (owner.type == FVM_VALUE_OBJECT && owner.object && name.type == FVM_VALUE_STRING &&
        (owner.object->resource_kind == FVM_RESOURCE_ARRAY || owner.object->resource_kind == FVM_RESOURCE_OBJECT))
    {
        FVM_Value function;
        const FVM_Result status = read_dynamic(owner.object, name, function);
        if (status == FVM_OK)
        {
            return call_value(function, receiver, count, args, out);
        }
        if (status != FVM_NOT_FOUND)
        {
            return status;
        }
        if (array_receiver(script_.context, owner))
        {
            const FVM_AVM2ApiProfile level = native_api_level(script_.movie.swf_version, script_.movie.api_profile);
            if (array_member_arity(name, level) != FVM_AVM2_NO_METHOD ||
                air51_sequence_arity(script_.context, name, false) != FVM_AVM2_NO_METHOD)
            {
                return visit_array(owner, name, count, args, out);
            }
            if (collection_edit_arity(name, FVM_AVM2_API_FP19) != FVM_AVM2_NO_METHOD)
            {
                return raise_error(script_.context, NativeTypeError, "Array edit requires FP19",
                    FVM_AVM2_NONCALLABLE_ERROR);
            }
        }
    }
    return call_native(script_.context, owner, name, static_cast<unsigned int>(count), args, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::invoke_core(Script &script, const FVM_Value &receiver, const FVM_Value &key, GlobalNative prototype,
                                   size_t count, const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out)
{
    if (prototype == NativeFunction && core_name(key, "Function"))
    {
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH)
    {
        return FVM_ERROR;
    }
    Method intrinsic = Method();
    intrinsic.lexical_class = FVM_AVM2_NO_CLASS;
    Activation frame(script, intrinsic, 0, 0, available, depth);
    if (prototype == NativeArray)
    {
        return frame.visit_array(receiver, key, count, args, out);
    }
    if (prototype == NativeObject)
    {
        if (object_property_arity(key) != FVM_AVM2_NO_METHOD)
        {
            return ObjectPropertyOperation(frame).call(receiver, key, count, args, out);
        }
        return call_object_prototype(script, receiver, key, out);
    }
    if (prototype == NativeXml || prototype == NativeXmlList)
    {
        if (prototype == NativeXml && core_name(key, "toString") && is_xml_prototype(script, receiver))
        {
            return fvm_value_string(&out, "");
        }
        const Type type = prototype == NativeXml ? XmlType : XmlListType;
        if (!loader_instance(script.context, type, receiver))
        {
            return raise_error(script.context, NativeTypeError, "Incompatible XML method receiver", FVM_AVM2_COERCION_ERROR);
        }
        return XmlOperation(frame).call(*receiver.object, key, count, args, out);
    }
    return frame.call_core_member(receiver, key, count, args, out);
}
}
