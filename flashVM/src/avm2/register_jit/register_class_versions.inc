/* Copyright (c) 2027 bhgv
 * [GC:] EN: Specialize sliced leaves for linked overrides of rooted receivers.
 * RU: Специализировать порции для связанных переопределений удерживаемых получателей.
 */

namespace
{

const size_t RegisterClassCandidates = 4; /* At most four single and four paired versions per entry. */


/* EN: Lower one exact receiver class with the original CFG and machine budgets.
 * RU: Перевести участок с точным классом получателя в исходных бюджетах графа и кода. */
void compile_register_version(RegisterLowering &base, FVM_JitCode &parent, const RegisterLoopGate &original,
                              const RegisterClassVersion &choice, size_t first, size_t actions, size_t &scan,
                              size_t &code_left)
{
    const size_t length = original.exit - first;
    if (length > scan || !code_left)
    {
        return;
    }
    scan -= length;
    RegisterLoop loop = RegisterLoop();
    loop.once = base.loop.once;
    loop.returns = base.loop.returns;
    loop.sliced = true;
    fvm_detail::vector<size_t> by_local(base.method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    RegisterLowering state(base.movie, base.method, loop, by_local, scan);
    state.specialization = &choice;
    const Instruction *const code = state.movie.instructions.begin() + state.method.first;
    register_index_inputs(state, code, first, original.exit);
    if (!lower_register_flow(state, code, first, original.exit, true, true) || !register_index_exits(loop) ||
        !stable_register_inputs(state))
    {
        return;
    }
    RegisterLoopGate gate = RegisterLoopGate();
    /* EN: These variants share the general leaf's route actions.
     * RU: Варианты используют переходы общего машинного участка. */
    actions = std::max(actions, original.resumes + 1);
    emit_register_region(state, parent, gate, first, original.exit, actions, code_left);
    if (!gate.exit)
    {
        return;
    }
    FVM_JitCode *const version = parent.blocks.back().code;
    const size_t bytes = original.resumes * sizeof(unsigned int);
    if (gate.resumes != original.resumes || (bytes &&
        std::memcmp(parent.source.end() - bytes, version->source.end() - bytes, bytes) != 0))
    {
        delete version;
        parent.blocks.pop_back();
    }
}


/* EN: Find linked subclasses that change at least one guarded public binding.
 * RU: Найти связанные подклассы, меняющие хотя бы одну проверяемую открытую привязку. */
size_t register_class_candidates(const RegisterLowering &state, RegisterClassChoice *choices, size_t &scan)
{
    const FVM_AVM2Movie &movie = state.movie;
    size_t count = 0;
    for (size_t i = 0; i < state.loop.calls.size(); ++i)
    {
        const RegisterCall &call = state.loop.calls[i];
        if (call.klass == FVM_AVM2_NO_CLASS || movie.classes[call.klass].final_class)
        {
            continue;
        }
        for (size_t klass = 0; klass < movie.classes.size(); ++klass)
        {
            const Class &derived = movie.classes[klass];
            const size_t cost = 1 + 2 * static_cast<size_t>(derived.hierarchy_depth);
            if (count == RegisterClassCandidates || cost > scan)
            {
                return count;
            }
            scan -= cost;
            if (derived.hierarchy_depth <= movie.classes[call.klass].hierarchy_depth ||
                !is_subclass(movie, klass, call.klass))
            {
                continue;
            }
            const ClassMember *const member = register_public_member(movie, klass, call.lexical, call.property, false);
            if (!member || member->binding != (call.getter ? GetterBinding : MethodBinding) || member->target == call.callee)
            {
                continue;
            }
            size_t previous = 0;
            while (previous < count && (choices[previous].local != call.receiver || choices[previous].klass != klass))
            {
                ++previous;
            }
            if (previous == count)
            {
                const RegisterClassChoice choice = {call.receiver, klass};
                choices[count++] = choice;
            }
        }
    }
    return count;
}


/* EN: Try paired versions first so each matching exact class contributes
 * to the same entry. Keep scan capacity for the rest of the original method.
 * RU: Сначала выпустить парные варианты, чтобы один вход учитывал оба класса.
 * Оставить бюджет анализа для остальных частей исходного метода. */
void compile_register_versions(RegisterLowering &state, FVM_JitCode &parent, const RegisterLoopGate &gate,
                               size_t first, size_t actions, size_t &code_left)
{
    const size_t allowance = state.scan_left / RegisterClassCandidates;
    size_t scan = allowance;
    RegisterClassChoice choices[RegisterClassCandidates];
    const size_t count = register_class_candidates(state, choices, scan);
    size_t pairs = 0;
    for (size_t i = 0; i < count && pairs < RegisterClassCandidates; ++i)
    {
        for (size_t j = i + 1; j < count && pairs < RegisterClassCandidates; ++j)
        {
            if (choices[i].local != choices[j].local)
            {
                const RegisterClassVersion version = {{choices[i], choices[j]}, 2};
                compile_register_version(state, parent, gate, version, first, actions, scan, code_left);
                ++pairs;
            }
        }
    }
    for (size_t i = 0; i < count; ++i)
    {
        const RegisterClassVersion version = {{choices[i], choices[i]}, 1};
        compile_register_version(state, parent, gate, version, first, actions, scan, code_left);
    }
    state.scan_left -= allowance - scan;
}

}
