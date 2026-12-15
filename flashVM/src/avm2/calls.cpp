/* Copyright (c) 2026 bhgv
 * [GC:] EN: Invoke AVM2 methods and constructors on rooted receivers within their lexical domain.
 * RU: Вызывать методы и конструкторы AVM2 на удерживаемых получателях в их лексическом домене.
 */
#include "proxy.hpp"
#include "library_values.hpp"
#include "url_variables.hpp"
#include "global_functions.hpp"
#include "slot_records.hpp"
#include "activation.hpp"
#include "library_dictionary.hpp"
#include "bitmap.hpp"
#include "byte_array.hpp"
#include "date.hpp"
#include "display_list.hpp"
#include "domain_resource.hpp"
#include "events.hpp"
#include "graphics.hpp"
#include "matrix.hpp"
#include "display_transform.hpp"
#include "activation_slots.hpp"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "filters.hpp"
#include "font.hpp"
#include "loader.hpp"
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
#include "../core/string_internal.hpp"
#include "../standard/movieclip_construction.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_script(size_t index, const FVM_Value &receiver, size_t count,
                                   const FVM_Value *args, FVM_Value &out)
{
    const Method &method = script_.movie.methods[index];
    const FVM_Value *outer = 0;
    if (method.klass != FVM_AVM2_NO_CLASS)
    {
        const Class &klass = script_.movie.classes[method.klass];
        if (!class_method_receiver(script_.movie, index, receiver))
        {
            return FVM_ERROR;
        }
        outer = klass.scope.begin();
    }
    if (method.entry == script_.index)
    {
        return invoke(script_, index, receiver, count, args, available_, depth_ + 1, out, outer);
    }
    FVM_Value global;
    const FVM_Result result = script_.resolve(method.entry, available_, depth_ + 1, global);
    if (result != FVM_OK)
    {
        return result;
    }
    Script owner(script_.context, script_.movie, method.entry, script_.root, script_.work);
    return invoke(owner, index, receiver, count, args, available_, depth_ + 1, out, outer);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::construct(const FVM_Value &value, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *domain = fvm_avm2_class_domain(script_.context, value);
    const size_t index = domain ? class_index(*domain, value) : FVM_AVM2_NO_CLASS;
    if (index == FVM_AVM2_NO_CLASS)
    {
        const GlobalNative builtin = builtin_class_id(script_.context, value);
        if (builtin == NativeXml || builtin == NativeXmlList)
        {
            return XmlOperation(*this).construct(builtin, count, args, true, out);
        }
        if (builtin == NativeArray)
        {
            return construct_array(count, args, out);
        }
        if (builtin == NativeSimpleButton)
        {
            return construct_button(script_, count, args, out);
        }
        if (builtin == NativeShape || builtin == NativeSprite || builtin == NativeMovieClip)
        {
            return construct_display(script_, builtin, count, out);
        }
        if (builtin == NativeDate)
        {
            return DateOperation(*this).construct(count, args, out);
        }
        if (builtin == NativeTransform)
        {
            return construct_transform(script_.context, count, args, out);
        }
        if (builtin == NativeMatrix)
        {
            return MatrixOperation(*this).construct(count, args, out);
        }
        if (builtin == NativeBitmapData || builtin == NativeBitmap || builtin == NativePoint ||
            builtin == NativeRectangle || builtin == NativeColorTransform)
        {
            return BitmapOperation(*this).construct(builtin, count, args, out);
        }
        if (builtin == NativeProxy)
        {
            return count ? raise_error(script_.context, NativeArgumentError, "Proxy takes no arguments",
                FVM_AVM2_ARGUMENT_COUNT_ERROR) : new_library_value(script_.context, NativeProxy, out);
        }
        if (library_class(builtin))
        {
            return LibraryOperation(*this).construct(builtin, count, args, out);
        }
        if (builtin == NativeURLVariables)
        {
            return QueryOperation(*this).construct(count, args, out);
        }
        if (record_class(builtin))
        {
            return construct_record(script_.context, builtin, count, args, out);
        }
        if (builtin >= NativeBitmapFilter && builtin <= NativeDisplacementMapFilter)
        {
            return construct_filter(builtin, count, args, out);
        }
        if (builtin == NativeFont || builtin == NativeTextField || builtin == NativeTextFormat)
        {
            return construct_text(script_, builtin, count, args, out);
        }
        if (builtin == NativeEvent || builtin == NativeEventDispatcher || builtin == NativeTimerEvent ||
            builtin == NativeMouseEvent || builtin == NativeKeyboardEvent || builtin == NativeFocusEvent || payload_event_class(builtin))
        {
            return EventOperation(*this).construct(builtin, count, args, out);
        }
        if (builtin == NativeTimer)
        {
            return TimerOperation(*this).construct(count, args, out);
        }
        if (builtin == NativeFrameLabel)
        {
            if (count != 2)
            {
                return raise_error(script_.context, NativeArgumentError, "FrameLabel takes a name and a frame",
                    FVM_AVM2_ARGUMENT_COUNT_ERROR);
            }
            fvm_detail::vector<FVM_Value> values(2);
            values[0] = args[0];
            values[1] = args[1];
            FVM_ValueVectorRootScope roots(script_.context, values);
            FVM_Result status = coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS);
            if (status == FVM_OK)
            {
                status = coerce_operand(values[1], IntType, FVM_AVM2_NO_CLASS);
            }
            return status == FVM_OK ? make_frame_label(script_.context, values[0], values[1], out) : status;
        }
        if (builtin == NativeByteArray)
        {
            return ByteArrayOperation(*this).construct(false, count, args, out);
        }
        if (builtin == NativeRegExp)
        {
            return RegexOperation(*this).construct(false, count, args, out);
        }
        if (is_scalar_class(builtin))
        {
            return scalar_class_call(builtin, count, args, out);
        }
        if (builtin == NativeObject)
        {
            return construct_object(count, args, out);
        }
        if (builtin == NativeRef)
        {
            return construct_reference(script_.context, count, args, out);
        }
        if (is_error_type(error_type(builtin)))
        {
            return construct_error(script_.context, builtin, count, args, out);
        }
        return builtin != NoNative ? construct_loader(script_, builtin, count, args, out) :
            construct_native(script_.context, value, static_cast<unsigned int>(count), args, out);
    }
    return construct_class_value(script_, *domain, index, value, count, args, available_, depth_ + 1, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_late_property(const FVM_Value &receiver, const FVM_Value &key,
                                          size_t count, const FVM_Value *args, FVM_Value &out)
{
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
        if (loader_instance(script_.context, DisplayObjectType, receiver) && has_display_method(receiver.object, name))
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
    FVM_Result result;
    const Property &binding = script_.movie.properties[ins.index];
    const bool super = ins.opcode == CallSuper || ins.opcode == CallSuperVoid;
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
                         ins.arguments, args, value) : FVM_NOT_FOUND;
    if (result != FVM_NOT_FOUND)
    {
        return result;
    }
    if (ins.opcode == ConstructProp)
    {
        FVM_Value klass;
        result = read_property(receiver, binding, klass);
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
        if (array_member_arity(name) != FVM_AVM2_NO_METHOD)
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
    else if (native_global && (payload_event_class(binding.native) || record_class(binding.native) ||
        library_reference(library_type(binding.native)) ||
        binding.native == NativeURLVariables || binding.native == NativeIEventDispatcher))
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
        const size_t klass = class_index(script_.movie, receiver);
        const Instance target = klass == FVM_AVM2_NO_CLASS ? instance(script_.movie, receiver) : Instance();
        const ClassMember *member;
        result = lookup_member(klass, target, binding, ReadMember, super, member);
        if (result != FVM_OK)
        {
            return result;
        }
        if (member)
        {
            if (member->binding == MethodBinding)
            {
                result = call_script(member->target, receiver, ins.arguments, args, value);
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
            return array_member_arity(key) != FVM_AVM2_NO_METHOD ? visit_array(receiver, key, ins.arguments, args, value) :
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
                    result = lookup_member(klass, target, binding, AnyMember, false, fixed);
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
            if (!super && event_arity(script_.context, receiver, event_key) != FVM_AVM2_NO_METHOD)
            {
                return EventOperation(*this).call(*receiver.object, event_key, ins.arguments, args, value);
            }
            result = call_loader(script_, receiver, binding.member, ins.arguments, args, value);
            if (result == FVM_NOT_FOUND)
            {
                if (target.storage && !super && binding.member.type == FVM_VALUE_STRING &&
                    (!loader_instance(script_.context, DisplayObjectType, receiver) ||
                     !has_display_method(receiver.object, binding.member)))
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
    return result;
}
}
