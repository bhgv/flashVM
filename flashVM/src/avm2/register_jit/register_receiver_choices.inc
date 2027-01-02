/* Copyright (c) 2027 bhgv
 * [GC:] EN: Track local receiver copies by the ordinals of their rooted sources.
 * RU: Отслеживать копии получателей в локальных слотах по номерам их корней.
 */


/* [GC:] EN: One possible root that flowed to a copied local.
 * RU: Один возможный корень, дошедший до локальной копии. */
struct RegisterReceiverInput
{
    size_t local;
    size_t root;
};


/* EN: Enqueue each new local and root combination once, within the shared scan budget.
 * RU: Один раз поставить в очередь каждую новую пару слота и корня в пределах бюджета. */
static bool record_receiver_input(RegisterLowering &state, fvm_detail::vector<RegisterReceiverInput> *pending,
                                  size_t local, size_t root)
{
    fvm_detail::vector<size_t> &roots = state.receiver_choices[local];
    if (roots.size() >= state.scan_left)
    {
        return false;
    }
    state.scan_left -= roots.size() + 1;
    if (std::find(roots.begin(), roots.end(), root) == roots.end())
    {
        roots.push_back(root);
        if (pending)
        {
            const RegisterReceiverInput input = {local, root};
            pending->push_back(input);
        }
    }
    return true;
}


/* [GC:] EN: Follow typed roots through chains and cycles of local copies.
 * Lowering still checks each operand and proves every selector read defined.
 * RU: Проследить типизированные корни через цепочки и циклы копирований.
 * При переводе проверить операнды и доказать определённость каждого чтения. */
void register_receiver_inputs(RegisterLowering &state, const Instruction *code, size_t first, size_t limit)
{
    if (limit - first > state.scan_left)
    {
        return;
    }
    state.scan_left -= limit - first;
    fvm_detail::map<size_t, fvm_detail::vector<size_t> > copies;
    fvm_detail::vector<RegisterReceiverInput> pending;
    for (size_t pc = first + 1; pc < limit; ++pc)
    {
        const Instruction &store = code[pc];
        const Instruction &previous = code[pc - 1];
        const bool coerced = pc > first + 1 && (previous.opcode == Coerce || previous.opcode == CoerceAny);
        const Instruction &load = code[pc - (coerced ? 2 : 1)];
        if (store.opcode != SetLocal || store.index <= state.method.parameter_count || load.opcode != GetLocal)
        {
            continue;
        }
        if (load.index > state.method.parameter_count)
        {
            copies[load.index].push_back(store.index);
        }
        else if (register_receiver_class(state.movie, state.method, load.index) != FVM_AVM2_NO_CLASS &&
                 !record_receiver_input(state, &pending, store.index, load.index))
        {
            state.receiver_choices.clear();
            return;
        }
    }
    for (size_t i = 0; i < pending.size(); ++i)
    {
        const RegisterReceiverInput input = pending[i];
        const fvm_detail::map<size_t, fvm_detail::vector<size_t> >::const_iterator uses = copies.find(input.local);
        if (uses == copies.end())
        {
            continue;
        }
        for (size_t copy = 0; copy < uses->second.size(); ++copy)
        {
            if (!record_receiver_input(state, &pending, uses->second[copy], input.root))
            {
                state.receiver_choices.clear();
                return;
            }
        }
    }
}


/* [GC:] EN: Store an existing root ordinal in a synthetic join home. The
 * synthetic choice ID is outside the actual ABC local range and never leaves IR.
 * RU: Сохранить номер существующего корня во временной ячейке слияния.
 * Служебный номер выбора лежит вне слотов ABC и используется только в IR. */
bool join_register_result(RegisterLowering &state, const RegisterOperand &value, size_t &home, RegisterOperand &output)
{
    const bool reference = value.word == NoRegisterValue;
    if (reference && (value.receiver == NoRegisterValue || value.text || !state.loop.sliced))
    {
        return false;
    }
    RegisterLoop &loop = state.loop;
    if (home == NoRegisterValue)
    {
        home = register_inline_home(loop);
        if (reference)
        {
            loop.homes[home].source = InlineReceiverSource;
            output.receiver = state.by_local.size() + home;
        }
    }
    if (reference != (loop.homes[home].source == InlineReceiverSource))
    {
        return false;
    }
    if (!reference)
    {
        register_write(state, home, value.word);
        return true;
    }
    size_t selector = value.selector;
    if (selector != NoRegisterValue)
    {
        const fvm_detail::vector<size_t> &roots = state.receiver_choices.find(value.receiver)->second;
        for (size_t i = 0; i < roots.size(); ++i)
        {
            if (!record_receiver_input(state, 0, output.receiver, roots[i]))
            {
                return false;
            }
        }
    }
    else
    {
        if (register_receiver_class(state.movie, state.method, value.receiver) == FVM_AVM2_NO_CLASS ||
            !record_receiver_input(state, 0, output.receiver, value.receiver))
        {
            return false;
        }
        const RegisterInstruction ordinal = {RegisterLiteral, loop.values++, NoRegisterValue, NoRegisterValue,
            0, static_cast<double>(value.receiver + 1)};
        loop.instructions.push_back(ordinal);
        selector = ordinal.output;
    }
    register_write(state, home, selector);
    return true;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
void read_register_result(RegisterLowering &state, size_t home, RegisterOperand &output)
{
    const size_t value = register_read(state, home);
    if (state.loop.homes[home].source == InlineReceiverSource)
    {
        output.selector = value;
    }
    else
    {
        output = RegisterOperand(value);
    }
}


/* [GC:] EN: Move a root ordinal without introducing an untracked reference.
 * The home participates in the same must-write analysis as numeric locals.
 * RU: Переносить номер корня без появления неучтённой ссылки. Слот
 * участвует в анализе гарантированных записей наравне с числовыми слотами. */
bool lower_receiver_local(RegisterLowering &state, const Instruction &ins)
{
    RegisterLoop &loop = state.loop;
    size_t &home = state.by_local[ins.index];
    if (home == NoRegisterValue)
    {
        const RegisterHome initial = {ins.index, false, false, true, ReceiverSource};
        home = loop.homes.size();
        loop.homes.push_back(initial);
    }
    loop.binary64 = true;
    if (ins.opcode == GetLocal)
    {
        RegisterOperand operand;
        operand.receiver = ins.index;
        operand.selector = register_read(state, home);
        state.stack.push_back(operand);
        return true;
    }
    if (ins.opcode != SetLocal || state.stack.empty())
    {
        return false;
    }
    const RegisterOperand &source = state.stack.back();
    const fvm_detail::vector<size_t> &roots = state.receiver_choices.find(ins.index)->second;
    if (source.selector != NoRegisterValue)
    {
        const fvm_detail::vector<size_t> &inputs = state.receiver_choices.find(source.receiver)->second;
        for (size_t i = 0; i < inputs.size(); ++i)
        {
            if (roots.size() > state.scan_left)
            {
                return false;
            }
            state.scan_left -= roots.size();
            if (std::find(roots.begin(), roots.end(), inputs[i]) == roots.end())
            {
                return false;
            }
        }
        register_write(state, home, source.selector);
        state.stack.pop_back();
        return true;
    }
    if (roots.size() > state.scan_left)
    {
        return false;
    }
    state.scan_left -= roots.size();
    if (std::find(roots.begin(), roots.end(), source.receiver) == roots.end())
    {
        return false;
    }
    const RegisterInstruction ordinal = {RegisterLiteral, loop.values++, NoRegisterValue,
        NoRegisterValue, 0, static_cast<double>(source.receiver + 1)};
    loop.instructions.push_back(ordinal);
    register_write(state, home, ordinal.output);
    state.stack.pop_back();
    return true;
}
