/* Copyright (c) 2026 bhgv
 * EN: Execute verified static member reads, writes, calls and constructors.
 * RU: Исполнять проверенное чтение, запись и вызов членов и конструкторов.
 */
#include "activation.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::fixed_slot(const Instruction &ins)
{
    const bool read = ins.opcode == GetSlot || ins.opcode == GetGlobalSlot;
    const bool explicit_receiver = ins.opcode == GetSlot || ins.opcode == SetSlot;
    const size_t used = (size_t)explicit_receiver + (size_t)!read;
    const size_t first = stack_.size() - used;
    if (explicit_receiver && !script_.owns(stack_[first]))
    {
        return FVM_ERROR;
    }
    FVM_Value value;
    fvm_value_undefined(&value);
    if (read)
    {
        value = script_.get(ins.index);
    }
    else
    {
        const FVM_Result result = script_.set(ins.index, stack_.back(), false);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    stack_.resize(first);
    if (read)
    {
        stack_.push_back(value);
    }
    return FVM_OK;
}


/* EN: Read a linked global slot or class; callable method values are a separate operation.
 * RU: Прочитать связанный глобальный слот или класс. Значения методов требуют отдельной операции. */
static FVM_Result read_global(Script &script, const Property &binding, FVM_Value &out)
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
    return FVM_UNSUPPORTED;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::lexical_receiver(const Property &binding, Opcode opcode, FVM_Value &out)
{
    if (opcode != FindDefinition && has_document_property(binding.member, script_.movie.document_class.base == NativeMovieClip))
    {
        for (size_t depth = method_.outer + scopes_.size(); depth > 0; --depth)
        {
            const size_t index = depth - 1;
            const FVM_Value &scope = index < method_.outer ? outer_[index] : scopes_[index - method_.outer];
            if (script_.is_root(scope) || script_.owns_entry(binding.entry, scope))
            {
                out = scope;
                return FVM_OK;
            }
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
    if (script_.is_root(receiver))
    {
        return get_document_property(script_.context, receiver.object, binding.member,
                                     script_.movie.document_class.base == NativeMovieClip, out);
    }
    return get_native(script_.context, receiver, binding.member, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::property(const Instruction &ins)
{
    const Property &binding = script_.movie.properties[ins.index];
    FVM_Value value;
    if (ins.opcode == FindProperty || ins.opcode == FindPropStrict || ins.opcode == FindDefinition ||
        ins.opcode == GetLex)
    {
        FVM_Value receiver;
        FVM_Result result = lexical_receiver(binding, ins.opcode, receiver);
        if (result != FVM_OK)
        {
            return result;
        }
        if (ins.opcode == GetLex)
        {
            result = read_property(receiver, binding, value);
        }
        else
        {
            value = receiver;
        }
        if (result == FVM_OK)
        {
            stack_.push_back(value);
        }
        return result;
    }
    if (ins.opcode == GetProperty)
    {
        const FVM_Result result = read_property(stack_.back(), binding, value);
        if (result == FVM_OK)
        {
            stack_.back() = value;
        }
        return result;
    }
    const size_t first = stack_.size() - 2;
    FVM_Result result;
    if (script_.owns_entry(binding.entry, stack_[first]))
    {
        if (binding.binding != SlotBinding && binding.binding != ClassBinding)
        {
            return FVM_ERROR;
        }
        Script owner(script_.context, script_.movie, binding.entry, script_.root, script_.work);
        result = owner.set(binding.target, stack_.back(), ins.opcode == InitProperty);
    }
    else if (script_.is_root(stack_[first]))
    {
        result = set_document_property(script_.context, stack_[first].object, binding.member,
                                       script_.movie.document_class.base == NativeMovieClip, stack_.back());
    }
    else
    {
        result = set_native(script_.context, stack_[first], binding.member, stack_.back());
    }
    if (result == FVM_OK)
    {
        stack_.resize(first);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_script(size_t method, const FVM_Value &receiver, size_t count,
                                   const FVM_Value *args, FVM_Value &out)
{
    const size_t entry = script_.movie.methods[method].entry;
    if (entry == script_.index)
    {
        return invoke(script_, method, receiver, count, args, available_, depth_ + 1, out);
    }
    FVM_Value global;
    const FVM_Result result = script_.resolve(entry, available_, depth_ + 1, global);
    if (result != FVM_OK)
    {
        return result;
    }
    Script owner(script_.context, script_.movie, entry, script_.root, script_.work);
    return invoke(owner, method, receiver, count, args, available_, depth_ + 1, out);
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
        result = construct_native(script_.context, receiver, (unsigned int)ins.arguments, args, value);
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
                /* [GC:] Root the class returned by the property before native construction. */
                FVM_ObjectRootScope root(script_.context, klass.type == FVM_VALUE_OBJECT ? klass.object : 0);
                result = construct_native(script_.context, klass, (unsigned int)ins.arguments, args, value);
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
        else if (!native_global)
        {
            result = call_native(script_.context, receiver, binding.member, (unsigned int)ins.arguments, args, value);
        }
        else
        {
            return FVM_UNSUPPORTED;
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
