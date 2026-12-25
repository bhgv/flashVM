/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read AVM2 properties on the current rooted receiver and lexical domain.
 * RU: Читать свойства AVM2 удерживаемого получателя в текущем лексическом домене.
 */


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
