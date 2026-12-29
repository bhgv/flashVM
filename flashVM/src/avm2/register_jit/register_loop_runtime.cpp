/* Copyright (c) 2026 bhgv
 * [GC:] EN: Admit exact scalar inputs and synchronize the rooted AVM2 frame at a native loop exit.
 * RU: Проверить точные скалярные входы и синхронизировать удерживаемый кадр AVM2 при выходе из цикла.
 */
#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../core_members.hpp"
#include "../debug_frame.hpp"
#include "../host_bindings.hpp"
#include "../instance.hpp"
#include "../loader.hpp"
#include "../../avm1/encoding_constants.h"
#include "../../core/sampler_state.hpp"
#include <algorithm>
#include <cstring>
#include <functional>
#include <limits>
#include <new>

namespace fvm_avm2
{

const size_t RegisterLoopInlineWords = 64; /* Small scalar frames keep their transfer buffer on the host stack. */
const size_t RegisterLoopInlineFields = 8; /* Small field sets keep borrowed pointers on the host stack. */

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
    /* [GC:] EN: Verify exact receivers and borrow distinct live fields for this native entry.
     * RU: Проверить точных получателей и заимствовать разные живые поля для текущего входа. */
    static bool admit(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                      FVM_Value **fields);

    /* [GC:] EN: Execute complete iterations and publish the resulting locals.
     * RU: Выполнить целые итерации и опубликовать результат в локальных слотах. */
    template <class Cell>
    static void run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                    unsigned long budget);

    /* [GC:] EN: Execute complete iterations using a prepared cell buffer.
     * RU: Выполнить целые итерации с подготовленным буфером ячеек. */
    template <class Cell>
    static void execute(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                        Cell *words, FVM_Value *const *fields, unsigned long budget);
};

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
bool RegisterLoopFrame::admit(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                              FVM_Value **fields)
{
    const Activation &activation = state.activation;
    const FVM_AVM2Movie &movie = activation.script_.movie;
    const unsigned char *cursor = child.source.begin() + sizeof(header) + header.homes * sizeof(RegisterHome);
    for (size_t i = 0; i < header.fields; ++i)
    {
        RegisterField field;
        std::memcpy(&field, cursor, sizeof(field));
        cursor += sizeof(field);
        const FVM_Value &value = activation.locals_[field.receiver];
        const Instance target = register_instance(movie, value, field.klass);
        if (!target.storage)
        {
            return false;
        }
        bool synthetic;
        if (field.property != NoRegisterValue && (activation.script_.owns(value) ||
            extension_method_arity(state.context, value.object, movie.properties[field.property].member, synthetic) !=
                FVM_AVM2_NO_METHOD))
        {
            return false;
        }
        fields[i] = stored_number_field(*target.storage, field.slot);
        if (!fields[i])
        {
            return false;
        }
        if (header.fields <= RegisterLoopInlineFields && std::find(fields, fields + i, fields[i]) != fields + i)
        {
            return false;
        }
    }
    if (header.fields > RegisterLoopInlineFields)
    {
        fvm_detail::vector<FVM_Value *> ordered(header.fields);
        std::copy(fields, fields + header.fields, ordered.begin());
        std::sort(ordered.begin(), ordered.end(), std::less<FVM_Value *>());
        if (std::adjacent_find(ordered.begin(), ordered.end()) != ordered.end())
        {
            return false;
        }
    }
    if (header.calls && (state.context->avm2_trace_level || fvm_sampler_active(*state.context) ||
        activation.depth_ + 1 >= FVM_AVM1_MAX_SCRIPT_DEPTH || activation.method_.entry != activation.script_.index ||
        movie.state_bytes > activation.available_ || sizeof(Activation) > activation.available_ - movie.state_bytes ||
        header.inline_slots > (activation.available_ - movie.state_bytes - sizeof(Activation)) / sizeof(FVM_Value)))
    {
        return false;
    }
    for (size_t i = 0; i < header.calls; ++i)
    {
        RegisterCall call;
        std::memcpy(&call, cursor, sizeof(call));
        cursor += sizeof(call);
        const FVM_Value &value = activation.locals_[call.receiver];
        const Instance target = register_instance(movie, value, call.klass);
        const Method &callee = movie.methods[call.callee];
        const Class &declaring = movie.classes[callee.klass];
        FVM_Object *const token = target.storage ? instance_class_token(movie, target, callee.klass) : 0;
        if (!token || activation.script_.owns(value) || declaring.scope.empty() ||
            call.callee == declaring.static_init || call.callee == declaring.instance_init ||
            token != declaring.scope.back().object)
        {
            return false;
        }
    }
    return true;
}

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
void RegisterLoopFrame::execute(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                               Cell *words, FVM_Value *const *fields, unsigned long budget)
{
    fvm_detail::vector<FVM_Value> &locals = state.activation.locals_;
    fvm_detail::vector<FVM_Value> &stack = state.activation.stack_;
    const unsigned char *const homes = child.source.begin() + sizeof(header);
    if (header.math && (stack.empty() || !intrinsic_receiver(state.context, stack.back()) ||
        builtin_class_id(state.context, stack.back()) != NativeMath))
    {
        return;
    }
    for (size_t i = 0; i < header.homes; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
        words[i + 1] = 0;
        if (!home.read_before_write)
        {
            continue;
        }
        const FVM_Value &value = home.field ? *fields[home.slot] : locals[home.slot];
        if (home.word)
        {
            int32_t input;
            if (!register_word(value, input))
            {
                return;
            }
            std::memcpy(words + i + 1, &input, sizeof(input));
        }
        else if (!capture_number(value, words[i + 1]))
        {
            return;
        }
    }

    typedef unsigned long (*LoopLeaf)(Cell *, unsigned long);
    LoopLeaf leaf;
    std::memcpy(&leaf, &child.memory, sizeof(leaf));
    words[0] = 0;
    const unsigned long left = leaf(words, budget);
    FVM_ExecutionModeState &mode = state.context->execution_mode;
    ++mode.stats.native_entries;
    mode.abc_register_regions += header.once;
    int32_t completed;
    std::memcpy(&completed, words, sizeof(completed)); /* Both leaves write the low 32 bits of cell zero. */
    if (header.math && completed)
    {
        stack.pop_back();
    }
    for (size_t i = 0; i < header.homes; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
        if (home.written)
        {
            FVM_Value value;
            if (home.word)
            {
                int32_t output;
                std::memcpy(&output, words + i + 1, sizeof(output));
                fvm_value_number(&value, output);
            }
            else
            {
                fvm_value_number(&value, static_cast<double>(words[i + 1]));
            }
            if (home.slot == NoRegisterValue)
            {
                stack.push_back(value);
            }
            else
            {
                (home.field ? *fields[home.slot] : locals[home.slot]) = value;
            }
        }
    }
    const unsigned long consumed = budget - left;
    const unsigned long work = header.branching ? consumed : consumed * header.maximum_work;
    unsigned long inline_work = 0;
    if (header.inline_work)
    {
        if (header.branching)
        {
            std::memcpy(&inline_work, words + header.words - sizeof(inline_work) / sizeof(*words), sizeof(inline_work));
        }
        else
        {
            inline_work = consumed * header.inline_work;
        }
    }
    state.context->avm1_steps += work;
    state.steps += work - inline_work;
    state.condition = completed != 0;
    if (state.condition)
    {
        state.next = header.exit;
    }
}

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
void RegisterLoopFrame::run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                           unsigned long budget)
{
    Cell words[RegisterLoopInlineWords];
    FVM_Value *inline_fields[RegisterLoopInlineFields];
    try
    {
        fvm_detail::vector<FVM_Value *> expanded_fields(header.fields > RegisterLoopInlineFields ? header.fields : 0);
        FVM_Value **fields = expanded_fields.empty() ? inline_fields : expanded_fields.begin();
        if ((header.fields || header.calls) && !admit(state, child, header, fields))
        {
            return;
        }
        if (header.words <= sizeof(words) / sizeof(*words))
        {
            execute(state, child, header, words, fields, budget);
        }
        else
        {
            fvm_detail::vector<Cell> expanded(header.words);
            execute(state, child, header, expanded.begin(), fields, budget);
        }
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
        context->exception_pending || context->fault_pending ||
        context->worker || !fvm_gc_background_idle(context))
    {
        return FVM_OK;
    }
    const FVM_JitCode &child = *state.code->blocks[child_index].code;
    RegisterLoopHeader header;
    std::memcpy(&header, child.source.begin(), sizeof(header));
    const unsigned long limit = context->runtime->config.instruction_limit;
    const unsigned long ceiling = limit ? limit : std::numeric_limits<unsigned long>::max();
    const unsigned long remaining = context->avm1_steps < ceiling ? ceiling - context->avm1_steps : 0;
    if (remaining < header.maximum_work)
    {
        return FVM_OK;
    }
    const unsigned long budget = header.once ? 1 : header.branching ? remaining : remaining / header.maximum_work;
    if (header.binary64)
    {
        RegisterLoopFrame::run<double>(state, child, header, budget);
    }
    else
    {
        RegisterLoopFrame::run<int32_t>(state, child, header, budget);
    }
    return FVM_OK;
}
}
#endif
