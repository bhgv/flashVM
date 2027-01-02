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


/* EN: Resolve one numeric field before emitting any part of a selected access.
 * RU: Разрешить числовое поле до выпуска любой части доступа по выбору. */
struct RegisterFieldOrigin
{
    size_t root;
    size_t klass;
    size_t slot;
    Type type;
};


/* EN: Find a field on this root using the original syntax and lexical visibility.
 * RU: Найти поле этого корня с исходным синтаксисом и лексической видимостью. */
bool resolve_field(const RegisterLowering &state, const Instruction &ins, size_t root, size_t lexical,
                   bool write, RegisterFieldOrigin &origin)
{
    const size_t klass = register_receiver_class(state.movie, state.method, root);
    if (klass == FVM_AVM2_NO_CLASS)
    {
        return false;
    }
    const bool positional = ins.opcode == GetSlot || ins.opcode == SetSlot;
    const GlobalNative base = state.movie.classes[klass].base;
    if (base != NativeObject && !(positional && (base == NativeSprite || base == NativeMovieClip)))
    {
        return false;
    }
    const ClassMember *const member = positional ? 0 : register_public_member(state.movie, klass, lexical, ins.index, write);
    const size_t slot = positional ? typed_instance_slot(state.movie, klass, lexical, ins.index) :
        (member && member->binding == SlotBinding ? member->target : FVM_AVM2_NO_SLOT);
    if (slot == FVM_AVM2_NO_SLOT)
    {
        return false;
    }
    const Slot &definition = state.movie.fields[slot].slot;
    if (!numeric(definition.type) || (write && definition.constant))
    {
        return false;
    }
    const RegisterFieldOrigin bound = {root, klass, slot, definition.type};
    origin = bound;
    return true;
}


/* [GC:] EN: Allocate one field home per actual root and remember every access guard.
 * RU: Выделить слот поля для фактического корня и запомнить каждую проверку доступа. */
size_t member_home(RegisterLowering &state, const Instruction &ins, const RegisterFieldOrigin &origin,
                   size_t lexical, RegisterFieldAccess access)
{
    const RegisterFieldKey key = {origin.root, origin.slot};
    const fvm_detail::map<RegisterFieldKey, size_t>::iterator existing = state.by_field.find(key);
    RegisterLoop &loop = state.loop;
    size_t home;
    if (existing == state.by_field.end())
    {
        home = loop.homes.size();
        const RegisterField field = {origin.root, origin.klass, origin.slot, home};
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


/* EN: Apply only the chosen field's numeric coercion before writing its slot.
 * RU: Применить числовое приведение только выбранного поля перед записью. */
void write_field_variants(RegisterLowering &state, const Instruction &ins, const RegisterOperand &receiver,
                          const fvm_detail::vector<RegisterFieldOrigin> &origins, size_t lexical,
                          RegisterFieldAccess access, size_t value)
{
    RegisterLoop &loop = state.loop;
    const size_t done = loop.inline_labels++;
    for (size_t i = 0; i < origins.size(); ++i)
    {
        const RegisterFieldOrigin &origin = origins[i];
        const bool last = i + 1 == origins.size();
        const size_t skip = last ? NoRegisterValue : loop.inline_labels++;
        if (!last)
        {
            register_inline_receiver_guard(loop, receiver.selector, origin.root, skip);
        }
        const size_t home = member_home(state, ins, origin, lexical, access);
        loop.homes[home].source = DirectFieldSource;
        register_write(state, home, register_coerce(loop, value, origin.type));
        if (!last)
        {
            register_inline_control(loop, RegisterInlineJump, done);
            register_inline_control(loop, RegisterInlineLabel, skip);
        }
    }
    register_inline_control(loop, RegisterInlineLabel, done);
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
    const bool positional = ins.opcode == GetSlot || ins.opcode == SetSlot;
    const size_t lexical = state.frame ? state.frame->method.lexical_class : state.method.lexical_class;
    RegisterFieldOrigin first;
    if (!resolve_field(state, ins, roots ? (*roots)[0] : receiver.receiver, lexical, write, first))
    {
        return false;
    }
    fvm_detail::vector<RegisterFieldOrigin> alternatives;
    bool common_type = true;
    if (roots)
    {
        if (roots->size() > state.scan_left)
        {
            return false;
        }
        state.scan_left -= roots->size();
        alternatives.push_back(first);
        for (size_t i = 1; i < roots->size(); ++i)
        {
            RegisterFieldOrigin origin;
            if (!resolve_field(state, ins, (*roots)[i], lexical, write, origin))
            {
                return false;
            }
            common_type = common_type && origin.type == first.type;
            alternatives.push_back(origin);
        }
    }
    const RegisterFieldAccess access = positional ? RegisterSlotAccess : (write ? RegisterFieldWrite : RegisterFieldRead);
    RegisterLoop &loop = state.loop;
    loop.binary64 = true;
    if (write && !common_type)
    {
        write_field_variants(state, ins, receiver, alternatives, lexical, access, state.stack.back().word);
        state.stack.resize(base);
        return true;
    }
    const size_t value = write ? register_coerce(loop, state.stack.back().word, first.type) : NoRegisterValue;
    state.stack.resize(base);
    if (roots)
    {
        const RegisterFieldSelection selection = {loop.field_choices.size(), alternatives.size()};
        const size_t output = write ? NoRegisterValue : loop.values++;
        const RegisterInstruction op = {write ? RegisterSelectedWrite : RegisterSelectedRead, output,
            receiver.selector, value, loop.field_selections.size(), 0};
        loop.field_selections.push_back(selection);
        for (size_t i = 0; i < alternatives.size(); ++i)
        {
            const RegisterFieldOrigin &origin = alternatives[i];
            const RegisterFieldChoice choice = {origin.root, member_home(state, ins, origin, lexical, access)};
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
    const size_t home = member_home(state, ins, first, lexical, access);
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
