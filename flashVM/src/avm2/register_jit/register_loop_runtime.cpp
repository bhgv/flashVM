/* Copyright (c) 2026 bhgv
 * [GC:] EN: Admit exact scalar inputs and synchronize the rooted AVM2 frame at a native loop exit.
 * RU: Проверить точные скалярные входы и синхронизировать удерживаемый кадр AVM2 при выходе из цикла.
 */
#include "register_loop.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../debug_frame.hpp"
#include <cstring>
#include <limits>
#include <new>

namespace fvm_avm2
{

const size_t RegisterLoopInlineWords = 64; /* Small scalar frames keep their transfer buffer on the host stack. */

/* [GC:] EN: Transfer locals only while this callback-free leaf owns the active frame.
 * RU: Переносить локальные значения, пока текущим кадром владеет блок без обратных вызовов. */
struct RegisterLoopFrame
{
    /* [GC:] EN: Execute complete iterations and publish the resulting locals.
     * RU: Выполнить целые итерации и опубликовать результат в локальных слотах. */
    static void run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                    int32_t *words, unsigned long iterations);
};

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
void RegisterLoopFrame::run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                           int32_t *words, unsigned long iterations)
{
    fvm_detail::vector<FVM_Value> &locals = state.activation.locals_;
    const unsigned char *const homes = child.source.begin() + sizeof(header);
    for (size_t i = 0; i < header.homes; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
        words[i + 1] = 0;
        if (home.read_before_write && !register_word(locals[home.slot], words[i + 1]))
        {
            return;
        }
    }

    typedef unsigned long (*LoopLeaf)(int32_t *, unsigned long);
    LoopLeaf leaf;
    std::memcpy(&leaf, &child.memory, sizeof(leaf));
    words[0] = 0;
    const unsigned long left = leaf(words, iterations);
    ++state.context->execution_mode.stats.native_entries;
    for (size_t i = 0; i < header.homes; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
        if (home.written)
        {
            fvm_value_number(&locals[home.slot], static_cast<double>(words[i + 1]));
        }
    }
    const unsigned long work = (iterations - left) * header.work_per_iteration;
    state.context->avm1_steps += work;
    state.steps += work;
    state.condition = words[0] != 0;
    if (state.condition)
    {
        state.next = header.exit;
    }
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
FVM_Result enter_register_loop(FVM_JitInvocation *frame, unsigned int child_index)
{
    Invocation &state = *static_cast<Invocation *>(frame);
    FVM_Context *context = state.context;
    state.condition = false;
    if (state.diagnostic || DebugFrame::enabled(context) || context->execution_mode.breakpoint_probe ||
        context->worker || !fvm_gc_background_idle(context))
    {
        return FVM_OK;
    }
    const FVM_JitCode &child = *state.code->blocks[child_index].code;
    RegisterLoopHeader header;
    std::memcpy(&header, child.source.begin(), sizeof(header));
    const unsigned long limit = context->runtime->config.instruction_limit;
    const unsigned long ceiling = limit ? limit : std::numeric_limits<unsigned long>::max();
    const unsigned long iterations = context->avm1_steps < ceiling ?
        (ceiling - context->avm1_steps) / header.work_per_iteration : 0;
    if (!iterations)
    {
        return FVM_OK;
    }
    int32_t words[RegisterLoopInlineWords];
    if (header.words <= sizeof(words) / sizeof(*words))
    {
        RegisterLoopFrame::run(state, child, header, words, iterations);
    }
    else
    {
        try
        {
            fvm_detail::vector<int32_t> expanded(header.words);
            RegisterLoopFrame::run(state, child, header, expanded.begin(), iterations);
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OK; /* The original instruction path needs no register scratch. */
        }
    }
    return FVM_OK;
}
}
#endif
