/* Copyright (c) 2026 bhgv
 * [GC:] EN: Invoke AVM2 methods and constructors on rooted receivers within their lexical domain.
 * RU: Вызывать методы и конструкторы AVM2 на удерживаемых получателях в их лексическом домене.
 */
#include "air51_sequences.hpp"
#include "proxy.hpp"
#include "library_values.hpp"
#include "url_variables.hpp"
#include "global_functions.hpp"
#include "slot_records.hpp"
#include "activation.hpp"
#include "library_dictionary.hpp"
#include "bitmap.hpp"
#include "byte_array.hpp"
#include "vector_value.hpp"
#include "date.hpp"
#include "display_list.hpp"
#include "display_options.hpp"
#include "../swf/air_profile.hpp"
#include "domain_resource.hpp"
#include "events.hpp"
#include "graphics.hpp"
#include "graphics_data_value.hpp"
#include "matrix.hpp"
#include "vector3d.hpp"
#include "matrix3d.hpp"
#include "perspective.hpp"
#include "display_transform.hpp"
#include "transform_spatial.hpp"
#include "activation_slots.hpp"
#include "bound_method.hpp"
#include "function_constructor.hpp"
#include "core_members.hpp"
#include "builtin_version.hpp"
#include "host_bindings.hpp"
#include "filters.hpp"
#include "font.hpp"
#include "loader.hpp"
#include "native_prototypes.hpp"
#include "object_properties.hpp"
#include "runtime_globals.hpp"
#include "regexp.hpp"
#include "scene.hpp"
#include "simple_button.hpp"
#include "timeline_scenes.hpp"
#include "timer.hpp"
#include "scalar_classes.hpp"
#include "text_field.hpp"
#include "xml_value.hpp"
#include "../core/object_root_scope.hpp"
#include "../swf/format_constants.h"
#include "../core/string_internal.hpp"
#include "../standard/movieclip_construction.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{


#include "construct_value.inc"


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_late_property(const FVM_Value &receiver, const FVM_Value &key,
                                          size_t count, const FVM_Value *args, FVM_Value &out)
{
    const FVM_Result checked = check_property_receiver(receiver, &key);
    if (checked != FVM_OK)
    {
        return checked;
    }
    XmlName qualified;
    if (!dictionary_value(script_.context, receiver) && xml_qname(script_.context, key, qualified))
    {
        Property binding = Property();
        binding.runtime_name = true;
        Instruction operation = Instruction();
        operation.opcode = CallQualifiedLate;
        operation.arguments = count;
        return dispatch_qualified(operation, binding, receiver, &key, args, out);
    }
    FVM_Value name = key;
    FVM_Result result;
    if (xml_value(script_.context, receiver))
    {
        result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        return result == FVM_OK ? XmlOperation(*this).call_member(*receiver.object, name, count, args, out) : result;
    }
    const FunctionMember leased = lease_function_member(script_.context, receiver, name);
    if (leased == FunctionCall || leased == FunctionApply)
    {
        return call_function_member(receiver, leased, count, args, out);
    }
    if (intrinsic_receiver(script_.context, receiver))
    {
        result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        result = call_core_member(receiver, name, count, args, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    if (proxy_receiver(script_.movie, receiver))
    {
        FVM_Value literal = name;
        result = coerce_operand(literal, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        const TraitKey public_key = {script_.movie.public_namespace, literal.string, fvm_value_string_size(&literal)};
        const size_t index = instance(script_.movie, receiver).index;
        if (!named_member(script_.movie, index, method_.lexical_class, public_key, AnyMember))
        {
            return ProxyOperation(*this).call(receiver, ProxyCall, name, count, args, out);
        }
    }
    FVM_Value function;
    result = access_late(receiver, name, 0, function);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope root(script_.context, function.type == FVM_VALUE_OBJECT ? function.object : 0);
        return call_value(function, receiver, count, args, out);
    }
    if (name.type == FVM_VALUE_STRING && (result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED))
    {
        if (loader_instance(script_.context, DisplayObjectType, receiver) && has_display_method(receiver.object, name, script_.movie.swf_version))
        {
            return DisplayOperation(*this).call(*receiver.object, name, count, args, out);
        }
        return call_native(script_.context, receiver, name, static_cast<unsigned int>(count), args, out);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_property(const Instruction &ins, const FVM_Value &receiver,
                                     const FVM_Value *args, FVM_Value &value)
{
    const bool super = ins.opcode == CallSuper || ins.opcode == CallSuperVoid;
    const FVM_Result checked = check_property_receiver(receiver, 0, super);
    if (checked != FVM_OK)
    {
        return checked;
    }
    FVM_Result result;
    const Property &binding = script_.movie.properties[ins.index];
    if (!super && ins.opcode != ConstructProp && xml_value(script_.context, receiver))
    {
        const FVM_Value name = core_member_key(script_.movie, binding);
        XmlOperation xml(*this);
        return binding.member.type == FVM_VALUE_STRING ? xml.call_member(*receiver.object, name, ins.arguments, args, value) :
            xml.call(*receiver.object, name, ins.arguments, args, value);
    }
    const bool native_global = !super && binding.entry == FVM_AVM2_NO_ENTRY && script_.owns(receiver);
    const FunctionMember native_function = super ? NoFunctionMember :
        function_member(script_.movie, receiver, binding);
    FVM_Value call_receiver = receiver;
    if (ins.opcode == CallPropLex)
    {
        default_value(ObjectType, call_receiver);
    }
    result = !super && ins.opcode != ConstructProp && intrinsic_receiver(script_.context, receiver) ?
        call_core_member(receiver, amf_member_key(script_.movie, binding, receiver),
                         ins.arguments, args, value, binding.as3_member &&
                         binding.member.type != FVM_VALUE_STRING) : FVM_NOT_FOUND;
    if (result != FVM_NOT_FOUND)
    {
        return result;
    }
    if (ins.opcode == ConstructProp)
    {
        FVM_Value klass;
        result = read_property(receiver, binding, klass);
        if (result == FVM_ERROR && receiver.type == FVM_VALUE_NUMBER && binding.member.type == FVM_VALUE_STRING)
        {
            result = read_number_prototype_member(script_, binding.member, klass);
        }
        if (result == FVM_OK)
        {
            FVM_ObjectRootScope root(script_.context, klass.type == FVM_VALUE_OBJECT ? klass.object : 0);
            result = construct(klass, ins.arguments, args, value);
        }
    }
    else if (native_function == FunctionCall || native_function == FunctionApply)
    {
        result = call_function_member(receiver, native_function, ins.arguments, args, value);
    }
    else if (!super && !proxy_receiver(script_.movie, receiver) &&
             object_property_arity(core_member_key(script_.movie, binding)) != FVM_AVM2_NO_METHOD)
    {
        FVM_Value function;
        result = read_property(receiver, binding, function);
        if (result == FVM_OK)
        {
            FVM_ObjectRootScope root(script_.context, function.type == FVM_VALUE_OBJECT ? function.object : 0);
            result = call_value(function, call_receiver, ins.arguments, args, value);
        }
    }
    else if (!super && binding.as3_member && binding.member.type != FVM_VALUE_STRING &&
             array_receiver(script_.context, receiver))
    {
        const FVM_Value name = core_member_key(script_.movie, binding);
        if (air51_collection_key(name) || array_member_arity(name, native_api_level(script_.movie.swf_version, script_.movie.api_profile)) != FVM_AVM2_NO_METHOD)
        {
            return visit_array(receiver, name, ins.arguments, args, value);
        }
        return call_array_builtin(script_.context, receiver.object, name,
            static_cast<unsigned int>(ins.arguments), args, value);
    }
    else if (!super && binding.binding == MethodBinding && script_.owns_entry(binding.entry, receiver))
    {
        result = call_script(binding.target, receiver, ins.arguments, args, value);
    }
    else if (native_global && global_function(binding.native))
    {
        result = call_global_function(binding.native, ins.arguments, args, value);
    }
    else if (native_global && vector_type(binding.native) != AnyType)
    {
        result = VectorOperation(*this).convert(binding.native, ins.arguments, args, value);
    }
    else if (native_global && binding.native == NativeArray)
    {
        result = construct_array(ins.arguments, args, value);
    }
    else if (native_global && binding.native == NativeDate)
    {
        result = date_call(script_.context, value);
    }
    else if (native_global && binding.native == NativeByteArray)
    {
        result = ByteArrayOperation(*this).construct(true, ins.arguments, args, value);
    }
    else if (native_global && binding.native == NativeRegExp)
    {
        result = RegexOperation(*this).construct(true, ins.arguments, args, value);
    }
    else if (native_global && binding.native == NativeObject)
    {
        result = construct_object(ins.arguments, args, value);
    }
    else if (native_global && (binding.native == NativeXml || binding.native == NativeXmlList))
    {
        result = XmlOperation(*this).construct(binding.native, ins.arguments, args, false, value);
    }
    else if (native_global && is_scalar_class(binding.native))
    {
        result = scalar_class_call(binding.native, ins.arguments, args, value);
    }
    else if (native_global && is_error_type(error_type(binding.native)))
    {
        result = construct_error(script_.context, binding.native, ins.arguments, args, value);
    }
    else if (native_global && (binding.native == NativeNamespace || binding.native == NativeQName))
    {
        result = LibraryOperation(*this).construct(binding.native, ins.arguments, args, value);
    }
    else if (native_global && is_native_reference_cast(binding.native))
    {
        result = cast_native_reference(binding.native, ins.arguments, args, value);
    }
    else if (!super && (((binding.binding == SlotBinding || binding.binding == ClassBinding) &&
                         script_.owns_entry(binding.entry, receiver)) || activation_scope(script_.movie, receiver) ||
                        external_global_plan(script_, binding, receiver)))
    {
        FVM_Value function;
        result = read_property(receiver, binding, function);
        if (result == FVM_OK)
        {
            result = call_value(function, call_receiver, ins.arguments, args, value);
        }
    }
    else if (!native_global)
    {
        FVM_Value imported;
        result = super ? FVM_NOT_FOUND : access_foreign_member(script_, receiver, binding.member,
            0, available_, depth_ + 1, imported);
        if (result != FVM_NOT_FOUND)
        {
            FVM_ObjectRootScope root(script_.context, result == FVM_OK && imported.type == FVM_VALUE_OBJECT ?
                imported.object : 0);
            return result == FVM_OK ? call_value(imported, call_receiver, ins.arguments, args, value) : result;
        }
        const size_t klass = class_index(script_.movie, receiver);
        const Instance target = klass == FVM_AVM2_NO_CLASS ? instance(script_.movie, receiver) : Instance();
        const ClassMember *member;
        result = lookup_member(klass, target, receiver, binding, ReadMember, super, member);
        if (result != FVM_OK)
        {
            return result;
        }
        if (super && !member && target.storage)
        {
            const ClassMember *fixed;
            result = lookup_member(klass, target, receiver, binding, AnyMember, true, fixed);
            if (result != FVM_OK)
            {
                return result;
            }
            if (fixed)
            {
                return raise_error(script_.context, NativeReferenceError, "Cannot call write-only property",
                                   FVM_AVM2_WRITE_ONLY_ERROR);
            }
        }
        if (member)
        {
            if (member->binding == MethodBinding)
            {
                result = call_member(*member, receiver, ins.arguments, args, value);
            }
            else
            {
                FVM_Value function;
                result = read_property(receiver, binding, function, super);
                if (result == FVM_OK)
                {
                    result = call_value(function, call_receiver, ins.arguments, args, value);
                }
            }
        }
        else if (klass != FVM_AVM2_NO_CLASS)
        {
            result = FVM_NOT_FOUND;
        }
        else if (!super && array_receiver(script_.context, receiver))
        {
            return call_data(receiver, call_receiver, binding.member, ins.arguments, args, value);
        }
        else if (super && array_receiver(script_.context, receiver))
        {
            const FVM_Value key = core_member_key(script_.movie, binding);
            return (air51_collection_key(key) || array_member_arity(key, native_api_level(script_.movie.swf_version, script_.movie.api_profile)) != FVM_AVM2_NO_METHOD) ? visit_array(receiver, key, ins.arguments, args, value) :
                call_array_builtin(script_.context, receiver.object, key, ins.arguments, args, value);
        }
        else
        {
            if (ins.opcode != ConstructProp && proxy_receiver(script_.movie, receiver))
            {
                ProxyOperation operation(*this);
                result = operation.base_call(receiver, binding, ins.arguments, args, value);
                if (result == FVM_NOT_FOUND && !super)
                {
                    const ClassMember *fixed;
                    result = lookup_member(klass, target, receiver, binding, AnyMember, false, fixed);
                    if (result == FVM_OK)
                    {
                        result = fixed ? FVM_NOT_FOUND :
                            operation.property(receiver, ProxyCall, binding, ins.arguments, args, value);
                    }
                }
                if (result != FVM_NOT_FOUND && result != FVM_OK)
                {
                    return result;
                }
                if (result == FVM_OK)
                {
                    return FVM_OK;
                }
            }
            const FVM_Value event_key = event_property_key(script_.movie, receiver, binding);
            if (!super && event_key.type == FVM_VALUE_STRING && binding.member.type != FVM_VALUE_STRING &&
                instance_domain(script_.context, receiver))
            {
                return call_late_property(receiver, event_key, ins.arguments, args, value);
            }
            if ((!super || loader_instance(script_.context, EventType, receiver) ||
                 (target.storage && script_.movie.classes[target.index].base == NativeEventDispatcher)) &&
                event_arity(script_.context, receiver, event_key) != FVM_AVM2_NO_METHOD)
            {
                return EventOperation(*this).call(*receiver.object, event_key, ins.arguments, args, value);
            }
            result = call_loader(script_, receiver, binding.member, ins.arguments, args, value, available_, depth_ + 1);
            if (result == FVM_NOT_FOUND)
            {
                if (target.storage && !super && binding.member.type == FVM_VALUE_STRING &&
                    (!loader_instance(script_.context, DisplayObjectType, receiver) ||
                     !has_display_method(receiver.object, binding.member, script_.movie.swf_version)))
                {
                    FVM_Value function;
                    result = read_property(receiver, binding, function);
                    if (result == FVM_OK)
                    {
                        result = call_value(function, call_receiver, ins.arguments, args, value);
                    }
                }
                else if (loader_instance(script_.context, DisplayObjectType, receiver))
                {
                    result = DisplayOperation(*this).call(*receiver.object, binding.member, ins.arguments, args, value);
                }
                else
                {
                    result = call_data(receiver, call_receiver, binding.member, ins.arguments, args, value);
                }
            }
        }
    }
    else
    {
        result = FVM_UNSUPPORTED;
    }
    return super && result == FVM_NOT_FOUND ? raise_error(script_.context, NativeReferenceError,
        "Base method not found", FVM_AVM2_SUPER_CALL_MISSING_ERROR) : result;
}
}
