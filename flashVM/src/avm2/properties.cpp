/* Copyright (c) 2026 bhgv
 * EN: Execute verified script and instance member accesses and calls.
 * RU: Исполнять проверенный доступ к членам скрипта и экземпляра и их вызовы.
 */
#include "activation.hpp"
#include "bound_method.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "scene.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_construction.hpp"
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
        out = script.get(binding.target);
        return FVM_OK;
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


/* EN: Resolve the declared field or method for a managed instance, if present.
 * RU: Найти объявленное поле или метод управляемого экземпляра, если оно есть. */
FVM_Result instance_member(const FVM_AVM2Movie &movie, const Instance &target, const Property &binding,
                           const InstanceMember *&member)
{
    member = 0;
    return target.storage ? find_member(movie, movie.classes[target.index], binding, member) : FVM_OK;
}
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
        if (target.index != method_.klass)
        {
            return FVM_ERROR;
        }
        const Class &klass = script_.movie.classes[target.index];
        const fvm_detail::map<unsigned long, size_t>::const_iterator slot = klass.slot_ids.find(ins.index);
        if (slot == klass.slot_ids.end())
        {
            return FVM_ERROR;
        }
        if (read)
        {
            value = get_field(script_.movie, target, slot->second);
        }
        else
        {
            result = set_field(script_.movie, target, slot->second, stack_.back(), false);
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
            value = script_.get(slot);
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
    if (opcode != FindDefinition && method_.klass != FVM_AVM2_NO_CLASS)
    {
        for (size_t depth = method_.outer + scopes_.size(); depth > 0; --depth)
        {
            const size_t index = depth - 1;
            const FVM_Value &scope = index < method_.outer ? outer_[index] : scopes_[index - method_.outer];
            if (!display_node(script_.movie, scope))
            {
                continue;
            }
            const Instance target = instance(script_.movie, scope);
            const InstanceMember *member;
            const FVM_Result result = instance_member(script_.movie, target, binding, member);
            if (result != FVM_OK)
            {
                return result;
            }
            if (member || has_display_property(binding.member, movieclip_base(script_.movie, target)) ||
                has_display_method(binding.member))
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
FVM_Result Activation::read_property(const FVM_Value &receiver, const Property &binding, FVM_Value &out)
{
    if (binding.entry != FVM_AVM2_NO_ENTRY && script_.owns_entry(binding.entry, receiver))
    {
        Script owner(script_.context, script_.movie, binding.entry, script_.root, script_.work);
        return read_global(owner, binding, out);
    }
    if (binding.entry == FVM_AVM2_NO_ENTRY && script_.owns(receiver))
    {
        return read_global(script_, binding, out);
    }
    const bool display = loader_instance(script_.context, DisplayObjectType, receiver);
    const Instance target = display ? instance(script_.movie, receiver) : Instance();
    if (target.storage)
    {
        const InstanceMember *member;
        const FVM_Result result = instance_member(script_.movie, target, binding, member);
        if (result != FVM_OK)
        {
            return result;
        }
        if (member)
        {
            if (member->binding == MethodBinding)
            {
                return bind_method(script_, member->target, receiver, out);
            }
            out = get_field(script_.movie, target, member->target);
            return FVM_OK;
        }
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
    if (ins.opcode == GetProperty)
    {
        FVM_Value value;
        const FVM_Result result = read_property(stack_.back(), binding, value);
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
    if (script_.owns_entry(binding.entry, receiver))
    {
        if (binding.binding != SlotBinding && binding.binding != ClassBinding)
        {
            return FVM_ERROR;
        }
        Script owner(script_.context, script_.movie, binding.entry, script_.root, script_.work);
        result = owner.set(binding.target, value, init);
    }
    else if (loader_instance(script_.context, DisplayObjectType, receiver))
    {
        const Instance target = instance(script_.movie, receiver);
        const InstanceMember *member;
        result = instance_member(script_.movie, target, binding, member);
        if (result != FVM_OK)
        {
            return result;
        }
        if (member)
        {
            result = member->binding == SlotBinding ? set_field(script_.movie, target, member->target, value, init) : FVM_ERROR;
        }
        else
        {
            result = set_display_property(script_.context, receiver.object, binding.member,
                                          movieclip_base(script_.movie, target), value);
        }
    }
    else
    {
        result = write_loader(script_.context, receiver, binding.member, value);
        if (result == FVM_NOT_FOUND)
        {
            result = set_native(script_.context, receiver, binding.member, value);
        }
    }
    if (result == FVM_OK)
    {
        stack_.resize(first);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_script(size_t index, const FVM_Value &receiver, size_t count,
                                   const FVM_Value *args, FVM_Value &out)
{
    const Method &method = script_.movie.methods[index];
    const FVM_Value *outer = 0;
    if (method.klass != FVM_AVM2_NO_CLASS)
    {
        const Class &klass = script_.movie.classes[method.klass];
        if (instance(script_.movie, receiver).index != method.klass || index == klass.static_init ||
            index == klass.instance_init || method.outer > klass.scope.size())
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
    const size_t index = class_index(script_.movie, value);
    if (index == FVM_AVM2_NO_CLASS)
    {
        const GlobalNative builtin = loader_class_id(script_.context, value);
        return builtin != NoNative ? construct_loader(script_, builtin, count, args, out) :
            construct_native(script_.context, value, static_cast<unsigned int>(count), args, out);
    }
    const Class &klass = script_.movie.classes[index];
    const unsigned long symbol = klass.symbol_frame <= script_.movie.registered_frame ? klass.symbol : 0;
    FVM_Object *clip = 0;
    FVM_Result result = fvm_movieclip_create_symbol(script_.context, script_.movie.library, symbol, &clip);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(script_.context, clip);
    result = prepare_scene(script_.context, clip);
    if (result == FVM_OK)
    {
        result = construct_instance(script_, clip, index, count, args, available_, depth_ + 1);
    }
    if (result == FVM_OK)
    {
        out = fvm_movieclip_storage::object(clip);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call(const Instruction &ins)
{
    const size_t first = stack_.size() - ins.arguments - 1;
    const FVM_Value &receiver = stack_[first];
    const FVM_Value *args = ins.arguments ? stack_.begin() + first + 1 : 0;
    FVM_Value value;
    fvm_value_undefined(&value);
    FVM_Result result;
    if (ins.opcode == CallStatic)
    {
        result = call_script(ins.index, receiver, ins.arguments, args, value);
    }
    else if (ins.opcode == Construct)
    {
        result = construct(receiver, ins.arguments, args, value);
    }
    else
    {
        const Property &binding = script_.movie.properties[ins.index];
        const bool native_global = binding.entry == FVM_AVM2_NO_ENTRY && script_.owns(receiver);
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
        else if (binding.binding == MethodBinding && script_.owns_entry(binding.entry, receiver))
        {
            result = call_script(binding.target, receiver, ins.arguments, args, value);
        }
        else if (native_global && binding.native == NativeTrace)
        {
            result = trace_native(script_.context, ins.arguments, args);
        }
        else if (loader_instance(script_.context, DisplayObjectType, receiver))
        {
            const Instance target = instance(script_.movie, receiver);
            const InstanceMember *member;
            result = instance_member(script_.movie, target, binding, member);
            if (result != FVM_OK)
            {
                return result;
            }
            if (member)
            {
                result = member->binding == MethodBinding ? call_script(member->target, receiver, ins.arguments, args, value) : FVM_ERROR;
            }
            else
            {
                result = call_loader(script_, receiver, binding.member, ins.arguments, args, value);
                if (result == FVM_NOT_FOUND)
                {
                    result = call_display(receiver.object, binding.member, ins.arguments, args, script_.work, value);
                }
            }
        }
        else if (!native_global)
        {
            result = call_loader(script_, receiver, binding.member, ins.arguments, args, value);
            if (result == FVM_NOT_FOUND)
            {
                result = call_native(script_.context, receiver, binding.member, static_cast<unsigned int>(ins.arguments), args, value);
            }
        }
        else
        {
            result = FVM_UNSUPPORTED;
        }
    }
    if (result == FVM_OK)
    {
        stack_.resize(first);
        if (ins.opcode != CallPropVoid)
        {
            stack_.push_back(value);
        }
    }
    return result;
}
}
