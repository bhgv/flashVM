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

/* EN: Borrow an exact Number, including signed zero and NaN.
 * RU: Заимствовать точное значение Number, включая знаковый ноль и NaN. */
bool capture_number(const FVM_Value &value, double &word)
{
    if (value.type != FVM_VALUE_NUMBER || value.metatable)
    {
        return false;
    }
    word = value.number;
    return true;
}

/* EN: Borrow a checked Int32 from a Number. / RU: Заимствовать проверенный Int32 из Number. */
bool capture_number(const FVM_Value &value, int32_t &word)
{
    return register_word(value, word);
}

/* [GC:] EN: Transfer locals only while this callback-free leaf owns the active frame.
 * RU: Переносить локальные значения, пока текущим кадром владеет блок без обратных вызовов. */
struct RegisterLoopFrame
{
    /* [GC:] EN: Execute complete iterations and publish the resulting locals.
     * RU: Выполнить целые итерации и опубликовать результат в локальных слотах. */
    template <class Cell>
    static void run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                    unsigned long iterations);

    /* [GC:] EN: Execute complete iterations using a prepared cell buffer.
     * RU: Выполнить целые итерации с подготовленным буфером ячеек. */
    template <class Cell>
    static void execute(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                        Cell *words, unsigned long iterations);
};

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
void RegisterLoopFrame::execute(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                               Cell *words, unsigned long iterations)
{
    fvm_detail::vector<FVM_Value> &locals = state.activation.locals_;
    const unsigned char *const homes = child.source.begin() + sizeof(header);
    for (size_t i = 0; i < header.homes; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
        words[i + 1] = 0;
        if (!home.read_before_write)
        {
            continue;
        }
        if (home.word)
        {
            int32_t input;
            if (!register_word(locals[home.slot], input))
            {
                return;
            }
            std::memcpy(words + i + 1, &input, sizeof(input));
        }
        else if (!capture_number(locals[home.slot], words[i + 1]))
        {
            return;
        }
    }

    typedef unsigned long (*LoopLeaf)(Cell *, unsigned long);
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
            if (home.word)
            {
                int32_t output;
                std::memcpy(&output, words + i + 1, sizeof(output));
                fvm_value_number(&locals[home.slot], output);
            }
            else
            {
                fvm_value_number(&locals[home.slot], static_cast<double>(words[i + 1]));
            }
        }
    }
    const unsigned long work = (iterations - left) * header.work_per_iteration;
    state.context->avm1_steps += work;
    state.steps += work;
    int32_t completed;
    std::memcpy(&completed, words, sizeof(completed)); /* Both leaves write the low 32 bits of cell zero. */
    state.condition = completed != 0;
    if (state.condition)
    {
        state.next = header.exit;
    }
}

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
void RegisterLoopFrame::run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                           unsigned long iterations)
{
    Cell words[RegisterLoopInlineWords];
    if (header.words <= sizeof(words) / sizeof(*words))
    {
        execute(state, child, header, words, iterations);
        return;
    }
    try
    {
        fvm_detail::vector<Cell> expanded(header.words);
        execute(state, child, header, expanded.begin(), iterations);
    }
    catch (const std::bad_alloc &)
    {
        /* EN: The original handlers remain available after scratch allocation failure.
         * RU: При нехватке памяти для буфера остаются доступны штатные обработчики. */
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
    if (header.binary64)
    {
        RegisterLoopFrame::run<double>(state, child, header, iterations);
    }
    else
    {
        RegisterLoopFrame::run<int32_t>(state, child, header, iterations);
    }
    return FVM_OK;
}
}
#endif
