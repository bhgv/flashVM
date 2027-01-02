/* Copyright (c) 2027 bhgv
 * [GC:] EN: Track local receiver copies by the ordinals of their rooted sources.
 * RU: Отслеживать копии получателей в локальных слотах по номерам их корней.
 */


/* [GC:] EN: Find typed root-to-local copies. Lowering still checks each
 * actual operand and proves that a copy reaches every selector read.
 * RU: Найти копии типизированных корней. При переводе проверить каждый
 * операнд и доказать, что копия предшествует каждому чтению селектора. */
void register_receiver_inputs(RegisterLowering &state, const Instruction *code, size_t first, size_t limit)
{
    if (limit - first > state.scan_left)
    {
        return;
    }
    state.scan_left -= limit - first;
    for (size_t pc = first + 1; pc < limit; ++pc)
    {
        const Instruction &store = code[pc];
        const Instruction &previous = code[pc - 1];
        const bool coerced = pc > first + 1 && (previous.opcode == Coerce || previous.opcode == CoerceAny);
        const Instruction &load = code[pc - (coerced ? 2 : 1)];
        if (store.opcode != SetLocal || store.index <= state.method.parameter_count || load.opcode != GetLocal ||
            register_receiver_class(state.movie, state.method, load.index) == FVM_AVM2_NO_CLASS)
        {
            continue;
        }
        fvm_detail::vector<size_t> &roots = state.receiver_choices[store.index];
        if (roots.size() > state.scan_left)
        {
            state.receiver_choices.clear();
            return;
        }
        state.scan_left -= roots.size();
        if (std::find(roots.begin(), roots.end(), load.index) == roots.end())
        {
            roots.push_back(load.index);
        }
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
    if (source.selector != NoRegisterValue || roots.size() > state.scan_left)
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
