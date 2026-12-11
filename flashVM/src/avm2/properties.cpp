/* Copyright (c) 2026 bhgv
 * EN: Execute verified script and instance member accesses and calls.
 * RU: Исполнять проверенный доступ к членам скрипта и экземпляра и их вызовы.
 */
#include "activation.hpp"
#include "activation_slots.hpp"
#include "bound_method.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Read a linked slot, class or method bound to its script global.
 * RU: Прочитать связанный слот, класс или метод, связанный с глобалом скрипта. */
FVM_Result read_global(Script &script, const Property &binding, FVM_Value &out)
{
    if (binding.binding == SlotBinding || binding.binding == ClassBinding)
    {
        return script.get(binding.target, out);
    }
    if (binding.binding == NoBinding)
    {
        return script.read_class(binding.native, out);
    }
    if (binding.binding == MethodBinding)
    {
        return bind_method(script, binding.target, script.global(), out);
    }
    return FVM_UNSUPPORTED;
}


/* EN: Determine the native display surface exposed by this managed receiver.
 * RU: Установить, какие нативные свойства сцены доступны получателю. */
bool movieclip_base(const FVM_AVM2Movie &movie, const Instance &target)
{
    return !target.storage || movie.classes[target.index].base == NativeMovieClip;
}


} // namespace


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::lookup_instance(const Instance &target, const Property &binding, MemberAccess access,
                                       bool super, const InstanceMember *&out)
{
    size_t first = target.storage ? target.index : FVM_AVM2_NO_CLASS;
    if (super)
    {
        if (!is_subclass(script_.movie, first, method_.klass))
        {
            return FVM_ERROR;
        }
        first = script_.movie.classes[method_.klass].base_class;
    }
    return find_member(script_.movie, first, method_.lexical_class, binding, access, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::fixed_slot(const Instruction &ins)
{
    const bool read = ins.opcode == GetSlot || ins.opcode == GetGlobalSlot;
    const bool explicit_receiver = ins.opcode == GetSlot || ins.opcode == SetSlot;
    const size_t used = static_cast<size_t>(explicit_receiver) + static_cast<size_t>(!read);
    const size_t first = stack_.size() - used;
    FVM_Value value;
    fvm_value_undefined(&value);
    FVM_Result result = FVM_OK;
    const Instance target = explicit_receiver ? instance(script_.movie, stack_[first]) : Instance();
    if (target.storage)
    {
        if (!is_subclass(script_.movie, target.index, method_.lexical_class))
        {
            return FVM_ERROR;
        }
        const size_t slot = instance_slot(script_.movie, method_.lexical_class, static_cast<unsigned long>(ins.index));
        if (slot == FVM_AVM2_NO_SLOT)
        {
            return FVM_ERROR;
        }
        if (read)
        {
            value = get_field(script_.movie, target, slot);
        }
        else
        {
            result = set_field(script_.movie, target, slot, stack_.back(), false);
        }
    }
    else if (explicit_receiver && activation_scope(script_.movie, stack_[first]))
    {
        FVM_Object *scope = stack_[first].object;
        size_t slot;
        result = activation_slot(script_, scope, ins.index, 0, slot);
        if (result == FVM_OK)
        {
            if (read)
            {
                value = read_capture(script_.movie, scope, slot);
            }
            else
            {
                result = write_capture(script_.movie, scope, slot, stack_.back(), false);
            }
        }
    }
    else
    {
        const size_t slot = explicit_receiver ? ins.arguments : ins.index;
        if (explicit_receiver && (slot == FVM_AVM2_NO_SLOT || !script_.owns(stack_[first])))
        {
            return FVM_ERROR;
        }
        if (read)
        {
            result = script_.get(slot, value);
        }
        else
        {
            result = script_.set(slot, stack_.back(), false);
        }
    }
    if (result == FVM_OK)
    {
        stack_.resize(first);
        if (read)
        {
            stack_.push_back(value);
        }
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::lexical_receiver(const Property &binding, Opcode opcode, FVM_Value &out)
{
    if (opcode != FindDefinition && (method_.lexical_class != FVM_AVM2_NO_CLASS ||
        method_.enclosing != FVM_AVM2_NO_METHOD || method_.activation_count || method_.handler_count))
    {
        for (size_t depth = outer_count_ + scopes_.size(); depth > 0; --depth)
        {
            const size_t index = depth - 1;
            const FVM_Value &scope = index < outer_count_ ? outer_[index] : scopes_[index - outer_count_];
            if (activation_scope(script_.movie, scope))
            {
                size_t slot;
                const FVM_Result result = activation_slot(script_, scope.object, 0, &binding, slot);
                if (result != FVM_NOT_FOUND)
                {
                    out = scope;
                    return result;
                }
                continue;
            }
            const Instance target = instance(script_.movie, scope);
            const bool display = display_node(script_.movie, scope);
            if (!display && !target.storage)
            {
                continue;
            }
            const InstanceMember *member;
            const FVM_Result result = lookup_instance(target, binding, AnyMember, false, member);
            if (result != FVM_OK)
            {
                return result;
            }
            if (member || (display && (has_display_property(binding.member, movieclip_base(script_.movie, target)) ||
                has_display_method(binding.member))))
            {
                out = scope;
                return FVM_OK;
            }
        }
        if (opcode != FindProperty && binding.binding == NoBinding && binding.native == NoNative)
        {
            return FVM_NOT_FOUND;
        }
    }
    if (opcode == FindProperty && binding.entry >= script_.movie.visible)
    {
        out = script_.global();
        return FVM_OK;
    }
    return script_.resolve(binding.entry, available_, depth_ + 1, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::read_property(const FVM_Value &receiver, const Property &binding, FVM_Value &out, bool super)
{
    if (!super && activation_scope(script_.movie, receiver))
    {
        size_t slot;
        const FVM_Result result = activation_slot(script_, receiver.object, 0, &binding, slot);
        if (result == FVM_OK)
        {
            out = read_capture(script_.movie, receiver.object, slot);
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
    const bool display = loader_instance(script_.context, DisplayObjectType, receiver);
    const Instance target = instance(script_.movie, receiver);
    const InstanceMember *member;
    const FVM_Result lookup = lookup_instance(target, binding, ReadMember, super, member);
    if (lookup != FVM_OK)
    {
        return lookup;
    }
    if (member)
    {
        if (member->binding == MethodBinding)
        {
            return bind_method(script_, member->target, receiver, out);
        }
        if (member->binding == GetterBinding)
        {
            return call_script(member->target, receiver, 0, 0, out);
        }
        out = get_field(script_.movie, target, member->target);
        return FVM_OK;
    }
    const FVM_Result builtin = read_loader(script_.context, receiver, binding.member, out);
    if (builtin != FVM_NOT_FOUND)
    {
        return builtin;
    }
    return display ? get_display_property(script_.context, receiver.object, binding.member,
                                         !loader_info(receiver.object) && movieclip_base(script_.movie, target), out) :
        get_native(script_.context, receiver, binding.member, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::property(const Instruction &ins)
{
    const Property &binding = script_.movie.properties[ins.index];
    if (ins.opcode == FindProperty || ins.opcode == FindPropStrict || ins.opcode == FindDefinition || ins.opcode == GetLex)
    {
        FVM_Value receiver, value;
        FVM_Result result = lexical_receiver(binding, ins.opcode, receiver);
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
    const FVM_Value &value = stack_.back();
    const bool init = ins.opcode == InitProperty;
    FVM_Result result;
    const bool super = ins.opcode == SetSuper;
    if (!super && activation_scope(script_.movie, receiver))
    {
        size_t slot;
        result = activation_slot(script_, receiver.object, 0, &binding, slot);
        if (result == FVM_OK)
        {
            result = write_capture(script_.movie, receiver.object, slot, value, init);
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
    else
    {
        const Instance target = instance(script_.movie, receiver);
        const InstanceMember *member;
        result = lookup_instance(target, binding, WriteMember, super, member);
        if (result != FVM_OK)
        {
            return result;
        }
        if (member && member->binding == SetterBinding)
        {
            FVM_Value ignored;
            result = call_script(member->target, receiver, 1, &value, ignored);
        }
        else if (member)
        {
            result = set_field(script_.movie, target, member->target, value, init);
        }
        else if (loader_instance(script_.context, DisplayObjectType, receiver))
        {
            result = set_display_property(script_.context, receiver.object, binding.member,
                                          movieclip_base(script_.movie, target), value);
        }
        else
        {
            result = write_loader(script_.context, receiver, binding.member, value);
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
