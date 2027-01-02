/* Copyright (c) 2027 bhgv
 * [GC:] EN: Resolve fields of invariant and selected references over guarded roots.
 * RU: Разрешать поля постоянных и выбранных получателей по проверенным корням.
 */

namespace
{


/* [GC:] EN: Obtain the possible rooted sources of an ordinal operand.
 * RU: Получить возможные удерживаемые источники операнда с номером корня. */
const fvm_detail::vector<size_t> *selected_roots(const RegisterLowering &state, const RegisterOperand &operand)
{
    return operand.selector == NoRegisterValue ? 0 : &state.receiver_choices.find(operand.receiver)->second;
}


/* EN: Use a common class only if every possible root has that declaration.
 * RU: Использовать общий класс, только если он объявлен у каждого возможного корня. */
size_t member_class(RegisterLowering &state, const RegisterOperand &receiver,
                    const fvm_detail::vector<size_t> *roots)
{
    if (!roots)
    {
        return register_receiver_class(state.movie, state.method, receiver.receiver);
    }
    if (roots->size() > state.scan_left)
    {
        return FVM_AVM2_NO_CLASS;
    }
    state.scan_left -= roots->size();
    const size_t declared = register_receiver_class(state.movie, state.method, (*roots)[0]);
    for (size_t i = 1; i < roots->size(); ++i)
    {
        if (register_receiver_class(state.movie, state.method, (*roots)[i]) != declared)
        {
            return FVM_AVM2_NO_CLASS;
        }
    }
    return declared;
}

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


/* [GC:] EN: Allocate one field home per actual root and remember every access guard.
 * RU: Выделить слот поля для фактического корня и запомнить каждую проверку доступа. */
size_t member_home(RegisterLowering &state, const Instruction &ins, size_t root, size_t klass,
                   size_t slot, size_t lexical, RegisterFieldAccess access)
{
    const RegisterFieldKey key = {root, slot};
    const fvm_detail::map<RegisterFieldKey, size_t>::iterator existing = state.by_field.find(key);
    RegisterLoop &loop = state.loop;
    size_t home;
    if (existing == state.by_field.end())
    {
        home = loop.homes.size();
        const RegisterField field = {root, klass, slot, home};
        const RegisterHome initial = {loop.fields.size(), false, false, false, FieldSource};
        loop.fields.push_back(field);
        loop.homes.push_back(initial);
        state.by_field[key] = home;
    }
    else
    {
        home = existing->second;
    }
    const RegisterFieldUse use = {loop.homes[home].slot, ins.index, lexical, access};
    if (state.used_fields.find(use) == state.used_fields.end())
    {
        state.used_fields[use] = true;
        loop.field_uses.push_back(use);
    }
    return home;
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
    const RegisterOperand receiver = state.stack[base];
    const fvm_detail::vector<size_t> *const roots = selected_roots(state, receiver);
    const size_t klass = member_class(state, receiver, roots);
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
    const size_t lexical = state.frame ? state.frame->method.lexical_class : state.method.lexical_class;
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
    const RegisterFieldAccess access = positional ? RegisterSlotAccess : (write ? RegisterFieldWrite : RegisterFieldRead);
    RegisterLoop &loop = state.loop;
    loop.binary64 = true;
    const size_t value = write ? register_coerce(loop, state.stack.back().word, definition.type) : NoRegisterValue;
    state.stack.resize(base);
    if (roots)
    {
        const RegisterFieldSelection selection = {loop.field_choices.size(), roots->size()};
        const size_t output = write ? NoRegisterValue : loop.values++;
        const RegisterInstruction op = {write ? RegisterSelectedWrite : RegisterSelectedRead, output,
            receiver.selector, value, loop.field_selections.size(), 0};
        loop.field_selections.push_back(selection);
        for (size_t i = 0; i < roots->size(); ++i)
        {
            const size_t root = (*roots)[i];
            const RegisterFieldChoice choice = {root, member_home(state, ins, root, klass, slot, lexical, access)};
            loop.field_choices.push_back(choice);
            loop.homes[choice.home].source = DirectFieldSource;
            loop.homes[choice.home].written = loop.homes[choice.home].written || write;
        }
        loop.instructions.push_back(op);
        if (!write)
        {
            state.stack.push_back(output);
        }
        return true;
    }
    const size_t home = member_home(state, ins, receiver.receiver, klass, slot, lexical, access);
    if (write)
    {
        register_write(state, home, value);
    }
    else
    {
        state.stack.push_back(register_read(state, home));
    }
    return true;
}
