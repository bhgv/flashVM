/* Copyright (c) 2027 bhgv
 * [GC:] EN: Admit and execute a specialized resumed loop over live stack operands.
 * RU: Допускать и исполнять специализированный цикл с живыми операндами стека.
 */

namespace
{

/* [GC:] EN: Describe patchable Number lanes and invariant receiver aliases.
 * A leading bit encodes the depth. Zero declines an unsupported layout.
 * RU: Описать числовые позиции и неизменяемые ссылки на получателя.
 * Старший бит задаёт глубину, ноль означает неподдерживаемый стек. */
unsigned int register_stack_shape(const FVM_GCValueBuffer &stack, const FVM_Value &receiver)
{
    if (stack.empty() || stack.size() > FVM_AVM2_REGISTER_STACK_LIMIT)
    {
        return 0;
    }
    unsigned int shape = 1U << stack.size();
    for (size_t i = 0; i < stack.size(); ++i)
    {
        const FVM_Value &value = stack[i];
        if (value.type == FVM_VALUE_OBJECT && value.object && receiver.type == FVM_VALUE_OBJECT &&
            value.object == receiver.object && !value.metatable && !receiver.metatable)
        {
            shape |= 1U << i;
        }
        else if (value.type != FVM_VALUE_NUMBER || value.metatable)
        {
            return 0;
        }
    }
    return shape;
}


/* EN: Find or compile this PC and layout in the method's bounded cache.
 * A failed compile is cached with a null child. Allocation failure can retry.
 * RU: Найти или собрать позицию и раскладку в ограниченном кэше метода.
 * Отказ компиляции хранится без дочернего кода. При нехватке памяти возможен повтор. */
const FVM_JitCode *select_stack_loop(FVM_AVM2Movie &movie, Method &method, Invocation &state,
                                      size_t depth, unsigned int shape)
try
{
    FVM_JitCode *&cache = method.register_stack_native;
    const size_t key = (state.next << (FVM_AVM2_REGISTER_STACK_LIMIT + 1)) | shape;
    if (cache)
    {
        for (size_t i = 0; i < cache->blocks.size(); ++i)
        {
            if (cache->blocks[i].offset == key)
            {
                return cache->blocks[i].code;
            }
        }
        if (cache->blocks.size() >= FVM_AVM2_REGISTER_STACK_PLANS)
        {
            return 0;
        }
    }
    if (movie.native_bytes >= FVM_JIT_CACHE_BYTES || !fvm_jit_available())
    {
        return 0;
    }
    const size_t available = FVM_JIT_CACHE_BYTES - movie.native_bytes;
    FVM_JitCode staged;
    compile_register_stack(movie, method, state.operations, staged, state.next, depth, shape ^ (1U << depth),
        std::min<size_t>(available, FVM_JIT_MAX_CODE_BYTES));
    if (!cache)
    {
        cache = new FVM_JitCode;
    }
    cache->blocks.push_back(FVM_JitBlock(0, key));
    if (staged.blocks.empty())
    {
        return 0;
    }
    FVM_JitCode *const code = staged.blocks.back().code;
    staged.blocks.back().code = 0;
    cache->blocks.back().code = code;
    movie.native_bytes += code->bytes;
    ++state.context->execution_mode.stats.compiled_bodies;
    return code;
}
catch (const std::bad_alloc &)
{
    return 0;
}

}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::resume_stack(Invocation &state)
{
    FVM_Context &context = *state.context;
    Activation &activation = state.activation;
    const size_t first = state.next;
    const unsigned int shape = register_stack_shape(activation.stack_, activation.locals_[0]);
    if (!shape || activation.method_.length > FVM_JIT_MAX_ACTIONS ||
        fvm_execution_effective_mode(&context) != FVM_EXECUTION_JIT || context.execution_mode.mode == FVM_EXECUTION_LEGACY_JIT)
    {
        return FVM_OK;
    }
    const FVM_JitCode *const code = select_stack_loop(activation.script_.movie, activation.method_, state,
                                                     activation.stack_.size(), shape);
    if (!code)
    {
        return FVM_OK;
    }
    RegisterLoopHeader header;
    std::memcpy(&header, code->source.begin(), sizeof(header));
    while (register_slice_allowed(state, header, first) &&
           register_stack_shape(activation.stack_, activation.locals_[0]) == shape &&
           fvm_execution_effective_mode(&context) == FVM_EXECUTION_JIT && context.execution_mode.mode != FVM_EXECUTION_LEGACY_JIT)
    {
        const unsigned long before = context.avm1_steps;
        const unsigned long remaining = register_work_left(context);
        if (remaining < header.maximum_work.fixed)
        {
            break;
        }
        const FVM_Result result = run<double>(state, *code, header, remaining, true);
        if (result != FVM_OK || context.avm1_steps == before)
        {
            return result;
        }
        ++context.execution_mode.abc_register_regions;
        const FVM_Result checkpoint = register_slice_checkpoint(state, state.next, register_gc_frame(state, header));
        if (checkpoint != FVM_OK || state.next != first)
        {
            return checkpoint;
        }
    }
    return FVM_OK;
}


/* EN/RU: See register_checkpoint.hpp. / См. register_checkpoint.hpp. */
FVM_Result resume_register_stack(Invocation &state)
{
    return RegisterLoopFrame::resume_stack(state);
}
