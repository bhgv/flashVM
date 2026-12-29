/* Copyright (c) 2026 bhgv
 * EN: Resolve same-domain typed fields and pure virtual callees before native loop emission.
 * RU: Разрешать типизированные поля текущего домена и простые виртуальные вызовы до генерации цикла.
 */
#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../class_layout.hpp"
#include "../core_members.hpp"
#include "../instance.hpp"
#include "../object_properties.hpp"
#include <algorithm>

namespace fvm_avm2
{

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
unsigned long hash_key(const RegisterFieldKey &key)
{
    return fvm_detail::hash_key(static_cast<unsigned long>(key.receiver)) +
        fvm_detail::hash_key(static_cast<unsigned long>(key.slot));
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
unsigned long hash_key(const RegisterFieldUse &use)
{
    return fvm_detail::hash_key(static_cast<unsigned long>(use.field)) +
        fvm_detail::hash_key(static_cast<unsigned long>(use.operand + use.access)) +
        fvm_detail::hash_key(static_cast<unsigned long>(use.lexical));
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
size_t register_receiver_class(const FVM_AVM2Movie &movie, const Method &method, size_t receiver)
{
    if (!receiver)
    {
        return method.static_member ? FVM_AVM2_NO_CLASS : method.klass;
    }
    if (receiver <= method.parameter_count)
    {
        const Parameter &parameter = movie.parameters[method.parameters + receiver - 1];
        if (parameter.type == ClassInstanceType)
        {
            return parameter.klass;
        }
    }
    return FVM_AVM2_NO_CLASS;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
Instance register_instance(const FVM_AVM2Movie &movie, const FVM_Value &value, size_t klass)
{
    const Instance absent = {0, FVM_AVM2_NO_CLASS};
    if (value.type != FVM_VALUE_OBJECT || value.metatable || !value.object || value.object->metatable)
    {
        return absent;
    }
    const GlobalNative base = movie.classes[klass].base;
    const bool ordinary = base == NativeObject && value.object->resource_kind == FVM_RESOURCE_AVM2_INSTANCE;
    const bool display = (base == NativeSprite || base == NativeMovieClip) &&
        value.object->resource_kind == FVM_RESOURCE_MOVIECLIP && instance_domain(movie.owner, value) == &movie;
    if (!ordinary && !display)
    {
        return absent;
    }
    const Instance actual = instance(movie, value);
    return actual.storage && is_subclass(movie, actual.index, klass) &&
        ((ordinary && actual.storage == value.object && !intrinsic_receiver(movie.owner, value)) ||
         (display && !actual.storage->metatable)) ? actual : absent;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool register_public_binding(const FVM_AVM2Movie &movie, const Property &binding)
{
    return binding.entry == FVM_AVM2_NO_ENTRY && binding.binding == NoBinding && binding.native == NoNative &&
        binding.member.type == FVM_VALUE_STRING && binding.name_count == 1 && !binding.as3_member &&
        !binding.xml_only && !binding.xml_attribute && !binding.runtime_namespace && !binding.runtime_name &&
        movie.member_names[binding.names].space == movie.public_namespace &&
        object_property_arity(binding.member) == FVM_AVM2_NO_METHOD;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
const ClassMember *register_public_member(const FVM_AVM2Movie &movie, size_t klass, size_t lexical,
                                          size_t property, bool write)
{
    const Property &binding = movie.properties[property];
    const ClassMember *member = 0;
    if (register_public_binding(movie, binding) &&
        find_member(movie, klass, lexical, binding, write ? WriteMember : ReadMember, member) == FVM_OK &&
        member && member->domain == &movie && member->visibility == PublicMember)
    {
        return member;
    }
    return 0;
}

namespace
{


/* EN: Find a fixed field using the same lexical visibility as ordinary bytecode.
 * RU: Найти фиксированное поле по тем же правилам видимости, что у штатного байткода. */
size_t field_slot(const RegisterLowering &state, const Instruction &ins, size_t klass, size_t lexical, bool write)
{
    if (ins.opcode == GetSlot || ins.opcode == SetSlot)
    {
        return typed_instance_slot(state.movie, klass, lexical, ins.index);
    }
    const ClassMember *member = register_public_member(state.movie, klass, lexical, ins.index, write);
    return member && member->binding == SlotBinding ? member->target : FVM_AVM2_NO_SLOT;
}

/* EN: Admit exact numeric coercions only. / RU: Допустить только точные числовые приведения. */
bool numeric(Type type)
{
    return type == NumberType || type == IntType || type == UIntType;
}

/* EN: Check whether this leaf can be evaluated with numeric operands and isolated SSA locals.
 * RU: Проверить возможность вычислить метод с числовыми операндами и отдельными слотами SSA. */
bool leaf(const Method &callee, const Method &caller, size_t argc, bool discard)
{
    return callee.length && callee.klass != FVM_AVM2_NO_CLASS && !callee.static_member &&
        callee.entry == caller.entry && callee.enclosing == FVM_AVM2_NO_METHOD && !callee.outer_required &&
        !callee.handler_count && !callee.rest && !callee.arguments_object && !callee.sets_dxns &&
        argc == callee.parameter_count && (numeric(callee.result) || callee.result == AnyType ||
                                          (discard && callee.result == VoidType));
}
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_field(RegisterLowering &state, const Instruction &ins)
{
    const bool write = ins.opcode == SetSlot || ins.opcode == SetProperty;
    const size_t count = write ? 2 : 1;
    if (state.stack.size() < count || (write && !register_scalar_operands(state, 1)))
    {
        return false;
    }
    const size_t base = state.stack.size() - count;
    const size_t receiver = state.stack[base].receiver;
    const size_t klass = register_receiver_class(state.movie, state.method, receiver);
    if (klass == FVM_AVM2_NO_CLASS)
    {
        return false;
    }
    const bool positional = ins.opcode == GetSlot || ins.opcode == SetSlot;
    const GlobalNative base_class = state.movie.classes[klass].base;
    if (base_class != NativeObject && !(positional && (base_class == NativeSprite || base_class == NativeMovieClip)))
    {
        return false;
    }
    const size_t lexical = state.inline_method ? state.inline_method->lexical_class : state.method.lexical_class;
    const size_t slot = field_slot(state, ins, klass, lexical, write);
    if (slot == FVM_AVM2_NO_SLOT)
    {
        return false;
    }
    const Slot &definition = state.movie.fields[slot].slot;
    if (!numeric(definition.type) || (write && definition.constant))
    {
        return false;
    }
    const RegisterFieldAccess access = positional ? RegisterSlotAccess :
        (write ? RegisterFieldWrite : RegisterFieldRead);
    const RegisterFieldKey key = {receiver, slot};
    const fvm_detail::map<RegisterFieldKey, size_t>::iterator existing = state.by_field.find(key);
    size_t home;
    if (existing == state.by_field.end())
    {
        home = state.loop.homes.size();
        const RegisterField field = {receiver, klass, slot, home};
        const RegisterHome initial = {state.loop.fields.size(), false, false, false, FieldSource};
        state.loop.fields.push_back(field);
        state.loop.homes.push_back(initial);
        state.by_field[key] = home;
    }
    else
    {
        home = existing->second;
    }
    const RegisterFieldUse use = {state.loop.homes[home].slot, ins.index, lexical, access};
    if (state.used_fields.find(use) == state.used_fields.end())
    {
        state.used_fields[use] = true;
        state.loop.field_uses.push_back(use);
    }
    state.loop.binary64 = true;
    const size_t value = write ? state.stack.back().word : NoRegisterValue;
    state.stack.resize(base);
    if (write)
    {
        register_write(state, home, register_coerce(state.loop, value, definition.type));
    }
    else
    {
        state.stack.push_back(register_read(state, home));
    }
    return true;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_call(RegisterLowering &state, const Instruction &ins)
{
    const bool discard = ins.opcode == CallPropVoid;
    if (state.inline_locals || ins.arguments >= state.stack.size() || !register_scalar_operands(state, ins.arguments))
    {
        return false;
    }
    const size_t base = state.stack.size() - ins.arguments - 1;
    const size_t receiver = state.stack[base].receiver;
    const size_t klass = register_receiver_class(state.movie, state.method, receiver);
    if (klass == FVM_AVM2_NO_CLASS || state.movie.classes[klass].base != NativeObject)
    {
        return false;
    }
    const size_t lexical = state.method.lexical_class;
    const ClassMember *member = register_public_member(state.movie, klass, lexical, ins.index, false);
    if (!member || member->binding != MethodBinding)
    {
        return false;
    }
    const Method &callee = state.movie.methods[member->target];
    if (callee.length > state.scan_left || !leaf(callee, state.method, ins.arguments, discard))
    {
        return false;
    }
    state.scan_left -= callee.length;
    const Instruction *code = state.movie.instructions.begin() + callee.first;
    const Opcode terminal = code[callee.length - 1].opcode;
    if (terminal != ReturnValue && !(terminal == ReturnVoid && discard &&
        (callee.result == VoidType || callee.result == AnyType)))
    {
        return false;
    }
    fvm_detail::vector<size_t> locals(callee.locals);
    std::fill(locals.begin(), locals.end(), NoRegisterValue);
    for (size_t i = 0; i < ins.arguments; ++i)
    {
        const Type type = state.movie.parameters[callee.parameters + i].type;
        if (!numeric(type) && type != AnyType)
        {
            return false;
        }
        locals[i + 1] = register_coerce(state.loop, state.stack[base + 1 + i].word, type);
    }
    state.stack.resize(base);
    fvm_detail::vector<RegisterOperand> outer;
    outer.swap(state.stack);
    state.inline_locals = &locals;
    state.inline_method = &callee;
    state.inline_receiver = receiver;
    size_t start = 0;
    if (callee.length > 2 && code[0].opcode == GetLocal && !code[0].index && code[1].opcode == PushScope)
    {
        start = 2;
    }
    bool accepted = true;
    for (size_t i = start; i + 1 < callee.length && accepted; ++i)
    {
        accepted = lower_register_operation(state, code[i]);
    }
    accepted = accepted && (terminal == ReturnVoid ? state.stack.empty() :
        state.stack.size() == 1 && register_scalar_operands(state, 1));
    const size_t result = accepted && !discard ?
        register_coerce(state.loop, state.stack.back().word, callee.result) : NoRegisterValue;
    state.inline_locals = 0;
    state.inline_method = 0;
    state.inline_receiver = NoRegisterValue;
    outer.swap(state.stack);
    if (accepted)
    {
        const RegisterCall call = {receiver, klass, member->target, ins.index, lexical};
        state.loop.calls.push_back(call);
        state.loop.inline_work += callee.length;
        state.loop.inline_slots = std::max(state.loop.inline_slots, callee.locals + callee.stack + callee.scopes);
        if (!discard)
        {
            state.stack.push_back(result);
        }
    }
    return accepted;
}
}
#endif
