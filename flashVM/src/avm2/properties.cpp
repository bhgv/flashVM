/* Copyright (c) 2026 bhgv
 * EN: Execute verified script and instance member accesses and calls.
 * RU: Исполнять проверенный доступ к членам скрипта и экземпляра и их вызовы.
 */
#include "socket.hpp"
#include "proxy.hpp"
#include "amf_contracts.hpp"
#include "library_scene_values.hpp"
#include "native_library.hpp"
#include "native_prototypes.hpp"
#include "events.hpp"
#include "activation.hpp"
#include "array_instance.hpp"
#include "bitmap.hpp"
#include "stage.hpp"
#include "byte_array.hpp"
#include "vector_value.hpp"
#include "date.hpp"
#include "graphics.hpp"
#include "matrix.hpp"
#include "vector3d.hpp"
#include "display_transform.hpp"
#include "activation_slots.hpp"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "regexp.hpp"
#include "host_bindings.hpp"
#include "filters.hpp"
#include "font.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "object_properties.hpp"
#include "runtime_globals.hpp"
#include "timer.hpp"
#include "text_field.hpp"
#include "xml_value.hpp"
#include "../core/value_compare.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::read_property(const FVM_Value &receiver, const Property &binding, FVM_Value &out, bool super)
{
    const FVM_Result checked = check_property_receiver(receiver, 0, super);
    if (checked != FVM_OK)
    {
        return checked;
    }
    const bool array = receiver.type == FVM_VALUE_OBJECT && array_instance_fields(receiver.object);
    if (!super && binding.xml_name.local.type == FVM_VALUE_STRING && xml_value(script_.context, receiver))
    {
        return XmlOperation(*this).linked_selection(*receiver.object, binding, false, false, 0, out);
    }
    if (binding.xml_only && (super || !proxy_receiver(script_.movie, receiver)))
    {
        return FVM_UNSUPPORTED;
    }
    if (!super && !array)
    {
        const bool as3_namespace = binding.as3_member && binding.member.type != FVM_VALUE_STRING;
        const FVM_Result core = read_core_property(receiver, amf_member_key(script_.movie, binding, receiver), out, as3_namespace);
        if (core != FVM_NOT_FOUND)
        {
            return core;
        }
    }
    if (!super && function_member(script_.movie, receiver, binding) == FunctionLength)
    {
        return function_length(receiver.object, out);
    }
    if (!super && activation_scope(script_.movie, receiver))
    {
        size_t slot;
        const FVM_Result result = activation_slot(script_, receiver.object, 0, &binding, slot);
        if (result == FVM_OK)
        {
            return read_capture(script_.movie, receiver.object, slot, out);
        }
        return result;
    }
    if (!super && binding.entry != FVM_AVM2_NO_ENTRY && script_.owns_entry(binding.entry, receiver))
    {
        Script owner(script_.context, script_.movie, binding.entry, script_.root, script_.work);
        return read_global(owner, binding, out);
    }
    if (!super && binding.entry == FVM_AVM2_NO_ENTRY && script_.owns(receiver))
    {
        return read_global(script_, binding, out);
    }
    FVM_AVM2Movie *external = super ? 0 : external_global_plan(script_, binding, receiver);
    if (external)
    {
        return read_package_global(script_, binding, receiver, *external, out);
    }
    const FVM_Result foreign = super ? FVM_NOT_FOUND : access_foreign_member(script_, receiver, binding.member,
        0, available_, depth_ + 1, out);
    if (foreign != FVM_NOT_FOUND)
    {
        return foreign;
    }
    const size_t klass = class_index(script_.movie, receiver);
    const Instance target = klass == FVM_AVM2_NO_CLASS ? instance(script_.movie, receiver) : Instance();
    const ClassMember *member;
    const FVM_Result lookup = lookup_member(klass, target, receiver, binding, ReadMember, super, member);
    if (lookup != FVM_OK)
    {
        return lookup;
    }
    if (member)
    {
        return read_member(*member, receiver, target.storage ? target.storage : receiver.object, out);
    }
    if (klass != FVM_AVM2_NO_CLASS)
    {
        return FVM_NOT_FOUND;
    }
    if (!super && proxy_receiver(script_.movie, receiver))
    {
        const ClassMember *fixed;
        const FVM_Result status = lookup_member(klass, target, receiver, binding, AnyMember, false, fixed);
        if (status != FVM_OK || !fixed)
        {
            return status != FVM_OK ? status : ProxyOperation(*this).property(receiver, ProxyGet, binding, 0, 0, out);
        }
    }
    if (target.storage && (super || binding.member.type == FVM_VALUE_STRING))
    {
        const ClassMember *fixed;
        const FVM_Result declared = lookup_member(klass, target, receiver, binding, AnyMember, super, fixed);
        if (declared != FVM_OK)
        {
            return declared;
        }
        if (fixed)
        {
            if (!super && event_constructor(script_.movie.classes[target.index].base))
            {
                const FVM_Result native = read_loader(script_.context, receiver, binding.member, out);
                if (native != FVM_NOT_FOUND)
                {
                    return native;
                }
            }
            return raise_error(script_.context, NativeReferenceError, "Cannot read write-only property", FVM_AVM2_WRITE_ONLY_ERROR);
        }
        const FVM_Result own = array || super ? FVM_NOT_FOUND : read_dynamic(target.storage, binding.member, out);
        if (own != FVM_NOT_FOUND)
        {
            return own;
        }
    }
    const FVM_Value property_key = core_member_key(script_.movie, binding);
    if (!super && core_name(property_key, "prototype"))
    {
        const FVM_Result prototype = read_native_prototype(script_, receiver, property_key, out);
        if (prototype != FVM_NOT_FOUND)
        {
            return prototype;
        }
    }
    if (!super)
    {
        const FVM_Result method = read_object_property(script_, receiver, property_key, out);
        if (method != FVM_NOT_FOUND)
        {
            return method;
        }
    }
    if (array)
    {
        const FVM_Value &key = property_key;
        if (key.type == FVM_VALUE_STRING)
        {
            const bool as3_namespace = binding.as3_member && binding.member.type != FVM_VALUE_STRING;
            const FVM_Result result = read_core_property(receiver, key, out, as3_namespace);
            const bool sealed = target.storage && script_.movie.classes[target.index].sealed;
            return result == FVM_NOT_FOUND ? read_array_subclass(script_.work, receiver, key, sealed, out) : result;
        }
    }
    const FVM_Value builtin_key = super ? binding.member : event_property_key(script_.movie, receiver, binding);
    if (!super && builtin_key.type == FVM_VALUE_STRING && binding.member.type != FVM_VALUE_STRING &&
        instance_domain(script_.context, receiver))
    {
        return access_late(receiver, builtin_key, 0, out);
    }
    const bool native_event = target.storage && event_constructor(script_.movie.classes[target.index].base);
    const FVM_Result builtin = read_display_member(script_, receiver, builtin_key, !super || native_event, out);
    if (builtin != FVM_NOT_FOUND)
    {
        return builtin;
    }
    if (target.storage && !super && binding.member.type == FVM_VALUE_STRING)
    {
        if (!script_.movie.classes[target.index].sealed)
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        return raise_error(script_.context, NativeReferenceError, "Property not found", FVM_AVM2_SEALED_READ_ERROR);
    }
    const FVM_Result native = get_native(script_.context, receiver, binding.member, out);
    return super && native == FVM_NOT_FOUND ? raise_error(script_.context, NativeReferenceError,
        "Base property not found", FVM_AVM2_SEALED_READ_ERROR) : native;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::property(const Instruction &ins)
{
    const Property &binding = script_.movie.properties[ins.index];
    if (ins.opcode == DeleteProperty)
    {
        const FVM_Value &receiver = stack_.back();
        const FVM_Result checked = check_property_receiver(receiver);
        if (checked != FVM_OK)
        {
            return checked;
        }
        if (binding.xml_name.local.type == FVM_VALUE_STRING && xml_value(script_.context, receiver))
        {
            FVM_Value deleted;
            const FVM_Result result = XmlOperation(*this).linked_selection(*receiver.object,
                binding, true, false, 0, deleted);
            if (result == FVM_OK)
            {
                stack_.back() = deleted;
            }
            return result;
        }
        const size_t klass = class_index(script_.movie, receiver);
        const Instance target = klass == FVM_AVM2_NO_CLASS ? instance(script_.movie, receiver) : Instance();
        const ClassMember *fixed;
        FVM_Result result = lookup_member(klass, target, receiver, binding, AnyMember, false, fixed);
        if (result == FVM_OK)
        {
            FVM_Value deleted;
            result = !fixed && proxy_receiver(script_.movie, receiver) ?
                ProxyOperation(*this).property(receiver, ProxyDelete, binding, 0, 0, deleted) :
                remove_property(receiver, binding.member, fixed, deleted);
            if (result == FVM_OK)
            {
                stack_.back() = deleted;
            }
        }
        return result;
    }
    if (ins.opcode == FindProperty || ins.opcode == FindPropStrict || ins.opcode == FindDefinition || ins.opcode == GetLex)
    {
        FVM_Value receiver, value;
        FVM_Result result = lexical_receiver(binding, ins, receiver);
        if (result != FVM_OK)
        {
            return result;
        }
        value = receiver;
        if (ins.opcode == GetLex)
        {
            result = read_property(receiver, binding, value);
        }
        if (result == FVM_OK)
        {
            stack_.push_back(value);
        }
        return result;
    }
    if (ins.opcode == GetDescendants)
    {
        const FVM_Value &receiver = stack_.back();
        const FVM_Result checked = check_property_receiver(receiver);
        if (checked != FVM_OK)
        {
            return checked;
        }
        FVM_Value value;
        const FVM_Result result = xml_value(script_.context, receiver) ?
            XmlOperation(*this).linked_selection(*receiver.object, binding, false, true, 0, value) :
            proxy_receiver(script_.movie, receiver) ?
                ProxyOperation(*this).property(receiver, ProxyDescendants, binding, 0, 0, value) : FVM_UNSUPPORTED;
        if (result == FVM_OK)
        {
            stack_.back() = value;
        }
        return result;
    }
    if (ins.opcode == GetProperty || ins.opcode == GetSuper)
    {
        FVM_Value value;
        const FVM_Result result = read_property(stack_.back(), binding, value, ins.opcode == GetSuper);
        if (result == FVM_OK)
        {
            stack_.back() = value;
        }
        return result;
    }
    const size_t first = stack_.size() - 2;
    const FVM_Value &receiver = stack_[first];
    const bool super = ins.opcode == SetSuper;
    const FVM_Result checked = check_property_receiver(receiver, 0, super);
    if (checked != FVM_OK)
    {
        return checked;
    }
    const FVM_Value &value = stack_.back();
    const bool init = ins.opcode == InitProperty;
    FVM_Result result;
    FVM_Value ignored;
    if (!super && binding.xml_name.local.type == FVM_VALUE_STRING && xml_value(script_.context, receiver))
    {
        FVM_Value ignored;
        result = XmlOperation(*this).linked_selection(*receiver.object, binding, false, false, &value, ignored);
    }
    else if (binding.xml_only && (super || !proxy_receiver(script_.movie, receiver)))
    {
        return FVM_UNSUPPORTED;
    }
    else if (!super && activation_scope(script_.movie, receiver))
    {
        size_t slot;
        result = activation_slot(script_, receiver.object, 0, &binding, slot);
        if (result == FVM_OK)
        {
            result = write_capture(script_, receiver.object, slot, value, init ? InitializeCapture : AssignCapture);
        }
    }
    else if (!super && script_.owns_entry(binding.entry, receiver))
    {
        if (binding.binding != SlotBinding && binding.binding != ClassBinding)
        {
            return FVM_ERROR;
        }
        Script owner(script_.context, script_.movie, binding.entry, script_.root, script_.work);
        result = owner.set(binding.target, value, init);
    }
    else if (FVM_AVM2Movie *external = super ? 0 : external_global_plan(script_, binding, receiver))
    {
        result = write_package_global(script_, binding, receiver, *external, value, init);
    }
    else if (!super && (result = access_foreign_member(script_, receiver, binding.member,
        &value, available_, depth_ + 1, ignored)) != FVM_NOT_FOUND)
    {
        /* The defining plan handled the write. / Запись обработана планом объявления. */
    }
    else
    {
        const size_t klass = class_index(script_.movie, receiver);
        const Instance target = klass == FVM_AVM2_NO_CLASS ? instance(script_.movie, receiver) : Instance();
        const ClassMember *member;
        result = lookup_member(klass, target, receiver, binding, WriteMember, super, member);
        if (result != FVM_OK)
        {
            return result;
        }
        if (member)
        {
            result = write_member(*member, receiver, target.storage ? target.storage : receiver.object, value, init);
        }
        else if (!super && proxy_receiver(script_.movie, receiver))
        {
            const ClassMember *fixed;
            result = lookup_member(klass, target, receiver, binding, AnyMember, false, fixed);
            if (result == FVM_OK)
            {
                FVM_Value ignored;
                result = fixed ? raise_error(script_.context, NativeReferenceError, "Cannot write read-only property",
                    FVM_AVM2_READ_ONLY_ERROR) : ProxyOperation(*this).property(receiver, ProxySet, binding, 1, &value, ignored);
            }
        }
        else if (FVM_Object *node = super ? 0 : transform_target(script_.context, receiver))
        {
            result = write_transform(*receiver.object, *node, binding.member, value);
        }
        else if (!super && matrix_value(script_.context, receiver))
        {
            result = MatrixOperation(*this).write(*receiver.object, binding.member, value);
        }
        else if (const GlobalNative filter = super ? NoNative : filter_value_id(script_.context, receiver))
        {
            result = write_filter(*receiver.object, filter, binding.member, value);
        }
        else if (!super && timer_value(script_.context, receiver))
        {
            result = TimerOperation(*this).write(*receiver.object, binding.member, value);
        }
        else if (!super && receiver.type == FVM_VALUE_OBJECT &&
                 (bitmap_value_type(script_.context, receiver) != AnyType ||
                  (bitmap_display_property(binding.member) && display_matches(receiver.object, BitmapType))))
        {
            result = BitmapOperation(*this).write(*receiver.object, binding.member, value);
        }
        else if (!super && library_value_id(script_.context, receiver) == NativeSocket)
        {
            result = write_socket(*receiver.object, amf_member_key(script_.movie, binding, receiver), value);
        }
        else if (!super && (library_value_id(script_.context, receiver) == NativeObjectInput ||
                 library_value_id(script_.context, receiver) == NativeObjectOutput))
        {
            result = write_amf_stream(*this, *receiver.object, amf_member_key(script_.movie, binding, receiver), value);
        }
        else if (!super && library_value_id(script_.context, receiver) == NativeVideo &&
                 (core_name(binding.member, "deblocking") || core_name(binding.member, "smoothing")))
        {
            result = write_scene_value(receiver, NativeVideo, binding.member, value);
        }
        else if (!super && core_name(binding.member, "dynamicPropertyWriter") &&
                 builtin_class_id(script_.context, receiver) == NativeObjectEncoding)
        {
            result = set_dynamic_property_writer(*receiver.object, value);
        }
        else if (!super && builtin_class_id(script_.context, receiver) == NativeByteArray &&
                 core_name(binding.member, "defaultObjectEncoding"))
        {
            result = ByteArrayOperation(*this).write_default_encoding(*receiver.object, value);
        }
        else if (!super && loader_instance(script_.context, FontType, receiver) && font_property(binding.member))
        {
            result = protect_core_constant(script_.context, receiver, binding.member);
        }
        else if (klass != FVM_AVM2_NO_CLASS)
        {
            result = FVM_NOT_FOUND;
        }
        else if (!super && is_stage(script_.context, receiver))
        {
            result = write_stage(*receiver.object, script_.root, binding.member, value, script_.work, available_, depth_ + 1);
        }
        else if (!super && loader_instance(script_.context, TextFormatType, receiver))
        {
            result = TextOperation(*this).write_format(*receiver.object, binding.member, value);
        }
        else if (loader_instance(script_.context, DisplayObjectType, receiver) &&
                 has_display_property(receiver.object, binding.member, display_matches(receiver.object, MovieClipType)))
        {
            result = TextOperation(*this).write_display(*receiver.object, binding.member,
                display_matches(receiver.object, MovieClipType), value);
        }
        else if (loader_instance(script_.context, EventType, receiver) &&
                 (result = write_loader(script_.context, receiver, binding.member, value)) != FVM_NOT_FOUND)
        {
            /* The native event field has handled this assignment. / Запись обработана нативным полем события. */
        }
        else if (target.storage && (super || binding.member.type == FVM_VALUE_STRING))
        {
            const ClassMember *fixed;
            result = lookup_member(klass, target, receiver, binding, AnyMember, super, fixed);
            if (result == FVM_OK)
            {
                if (fixed)
                {
                    result = raise_error(script_.context, NativeReferenceError, "Cannot write read-only property", FVM_AVM2_READ_ONLY_ERROR);
                }
                else if (super)
                {
                    result = raise_error(script_.context, NativeReferenceError, "Base property not found",
                        FVM_AVM2_SEALED_WRITE_ERROR);
                }
                else if (array_instance_fields(receiver.object))
                {
                    result = write_array_subclass(receiver, binding.member, binding.member, value,
                                                  script_.movie.classes[target.index].sealed);
                }
                else if (script_.movie.classes[target.index].sealed)
                {
                    result = raise_error(script_.context, NativeReferenceError, "Cannot create property on sealed instance",
                        FVM_AVM2_SEALED_WRITE_ERROR);
                }
                else
                {
                    result = write_dynamic(script_.context, target.storage, binding.member, value);
                }
            }
        }
        else
        {
            VectorValue *vector = super ? 0 : vector_value(script_.context, receiver);
            ByteArray *bytes = super ? 0 : byte_array(script_.context, receiver);
            FVM_Object *date = super ? 0 : fvm_date_calendar::native(script_.context, receiver);
            result = !super && vector3d_value(script_.context, receiver) ?
                Vector3DOperation(*this).write(*receiver.object, binding.member, value) :
                date ? DateOperation(*this).write(*date, core_member_key(script_.movie, binding), value) :
                vector ? VectorOperation(*this).write(*vector, core_member_key(script_.movie, binding), value) :
                bytes ? ByteArrayOperation(*this).write(*bytes, core_member_key(script_.movie, binding, true), value) :
                !super && regex_pattern(script_.context, receiver) ?
                RegexOperation(*this).write(receiver, core_member_key(script_.movie, binding), value) :
                write_loader(script_.context, receiver, binding.member, value);
            if (result == FVM_NOT_FOUND)
            {
                result = set_native(script_.context, receiver, binding.member, value);
            }
        }
    }
    if (result == FVM_OK)
    {
        stack_.resize(first);
    }
    return result;
}
}
