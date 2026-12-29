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
#include "../dictionary_index.hpp"
#include "../numeric_index.hpp"
#include "../vector_value.hpp"
#include "../../avm1/encoding_constants.h"
#include "../../core/sampler_state.hpp"
#include "../../core/string_internal.hpp"
#include <algorithm>
#include <cstring>
#include <functional>
#include <limits>
#include <new>

namespace fvm_avm2
{

const size_t RegisterLoopInlineWords = 64; /* Small scalar frames keep their transfer buffer on the host stack. */
const size_t RegisterLoopInlineFields = 8; /* Small field sets keep borrowed pointers on the host stack. */
const size_t RegisterLoopInlineTexts = 4; /* Larger text sets use an allocated scratch slice. */

/* [GC:] EN: Read the validated length of a string held by the current activation.
 * RU: Прочитать проверенную длину строки, которую удерживает текущая активация. */
bool capture_text(FVM_Context *context, const FVM_Value &value, size_t &bytes, size_t &units)
{
    if (value.type != FVM_VALUE_STRING || value.metatable || !value.string)
    {
        return false;
    }
    bytes = fvm_string_size(value);
    return fvm_context_string_length(context, value, bytes, units) == FVM_OK;
}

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

    /* [GC:] EN: Prepare rooted ASCII views and cap a complete passage by the remaining guest work.
     * RU: Подготовить удерживаемые буферы ASCII и проверить бюджет на целый проход. */
    static bool admit_text(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                           RegisterTextView *views, unsigned long remaining, unsigned long &work);

    /* [GC:] EN: Execute complete iterations and publish the resulting locals.
     * RU: Выполнить целые итерации и опубликовать результат в локальных слотах. */
    template <class Cell>
    static void run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                    unsigned long remaining);

    /* [GC:] EN: Execute complete iterations using a prepared cell buffer.
     * RU: Выполнить целые итерации с подготовленным буфером ячеек. */
    template <class Cell>
    static void execute(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                        Cell *words, FVM_Value *const *fields, const RegisterTextView *texts,
                        unsigned long budget, unsigned long text_work);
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
bool RegisterLoopFrame::admit_text(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                                   RegisterTextView *views, unsigned long remaining, unsigned long &work)
{
    const unsigned char *cursor = child.source.begin() + sizeof(header) + header.homes * sizeof(RegisterHome) +
        header.fields * sizeof(RegisterField) + header.calls * sizeof(RegisterCall);
    unsigned long room = remaining - header.maximum_work;
    for (size_t i = 0; i < header.texts; ++i)
    {
        RegisterText text;
        std::memcpy(&text, cursor, sizeof(text));
        cursor += sizeof(text);
        const FVM_Value &value = state.activation.locals_[text.local];
        size_t bytes, units;
        if (!capture_text(state.context, value, bytes, units) || bytes != units ||
            bytes > state.activation.available_ / sizeof(unsigned int) || bytes > room / text.reads)
        {
            return false;
        }
        const RegisterTextView view = {value.string, bytes};
        views[i] = view;
        const unsigned long cost = static_cast<unsigned long>(bytes * text.reads);
        work += cost;
        room -= cost;
    }
    return true;
}

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
void RegisterLoopFrame::execute(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                               Cell *words, FVM_Value *const *fields, const RegisterTextView *texts,
                               unsigned long budget, unsigned long text_work)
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
        if (home.source == DenseKeySource)
        {
            const FVM_Value &receiver = locals[home.slot];
            VectorValue *vector = vector_value(state.context, receiver);
            if (!vector || vector->type != VectorNumberType || receiver.metatable || receiver.object->metatable ||
                sizeof(Cell) != sizeof(FVM_Value *) || sizeof(Cell) != sizeof(size_t))
            {
                return;
            }
            FVM_Value *base = vector->elements.begin();
            const size_t count = vector->elements.size();
            std::memcpy(words + i + 1, &base, sizeof(base));
            std::memcpy(words + i + 2, &count, sizeof(count));
            ++i; /* DenseSizeSource is paired with this pointer. */
            continue;
        }
        if (home.source == MovingKeySource || home.source == StoreKeySource)
        {
            const FVM_Value &receiver = locals[home.slot];
            if (sizeof(Cell) != sizeof(receiver.object) ||
                (!numeric_sequence(state.context, receiver) &&
                 (home.source == StoreKeySource || !dictionary_value(state.context, receiver) ||
                  receiver.metatable || receiver.object->metatable || !DictionaryIndex::get(*receiver.object, true))))
            {
                return;
            }
            std::memcpy(words + i + 1, &receiver.object, sizeof(receiver.object));
            continue;
        }
        if (home.source == FixedKeySource)
        {
            const Instruction *read = state.operations + home.slot;
            const FVM_Value &receiver = locals[read[0].index];
            const FVM_Value &key = read[1].opcode == GetLocal ? locals[read[1].index] : read[1].literal;
            if (numeric_sequence(state.context, receiver) && key.type == FVM_VALUE_NUMBER && !key.metatable)
            {
                const double *number = sequence_read(receiver.object, key.number);
                if (!number || sizeof(Cell) != sizeof(*number))
                {
                    return;
                }
                std::memcpy(words + i + 1, number, sizeof(*number));
            }
            else
            {
                FVM_Value result;
                bool present = false;
                if (!dictionary_value(state.context, receiver) || receiver.metatable || receiver.object->metatable ||
                    dictionary_read(*receiver.object, key, result, present) != FVM_OK || !present ||
                    !capture_number(result, words[i + 1]))
                {
                    return;
                }
            }
            continue;
        }
        const FVM_Value &value = home.source == FieldSource ? *fields[home.slot] : locals[home.slot];
        if (home.source == LengthSource)
        {
            size_t bytes, units;
            if (!capture_text(state.context, value, bytes, units))
            {
                return;
            }
            words[i + 1] = static_cast<Cell>(units);
        }
        else if (home.word)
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

    typedef unsigned long (*LoopLeaf)(Cell *, unsigned long, const RegisterTextView *);
    LoopLeaf leaf;
    std::memcpy(&leaf, &child.memory, sizeof(leaf));
    words[0] = 0;
    const unsigned long left = leaf(words, budget, texts);
    if (left == budget)
    {
        /* EN: First-key rejection leaves every local and work counter untouched.
         * RU: Отказ на первом ключе сохраняет все локальные слоты и счётчики работы. */
        return;
    }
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
                (home.source == FieldSource ? *fields[home.slot] : locals[home.slot]) = value;
            }
        }
    }
    const unsigned long consumed = budget - left;
    const unsigned long work = header.branching ? consumed : consumed * (header.maximum_work + text_work);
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
    state.steps += work - inline_work - consumed * text_work;
    state.condition = completed != 0;
    if (state.condition)
    {
        state.next = header.exit;
    }
}

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
void RegisterLoopFrame::run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                           unsigned long remaining)
{
    Cell words[RegisterLoopInlineWords];
    FVM_Value *inline_fields[RegisterLoopInlineFields];
    RegisterTextView inline_texts[RegisterLoopInlineTexts];
    try
    {
        fvm_detail::vector<FVM_Value *> expanded_fields(header.fields > RegisterLoopInlineFields ? header.fields : 0);
        FVM_Value **fields = expanded_fields.empty() ? inline_fields : expanded_fields.begin();
        if ((header.fields || header.calls) && !admit(state, child, header, fields))
        {
            return;
        }
        fvm_detail::vector<RegisterTextView> expanded_texts(header.texts > RegisterLoopInlineTexts ? header.texts : 0);
        RegisterTextView *texts = expanded_texts.empty() ? inline_texts : expanded_texts.begin();
        unsigned long text_work = 0;
        if (header.texts && !admit_text(state, child, header, texts, remaining, text_work))
        {
            return;
        }
        const unsigned long budget = header.once ? 1 :
            header.branching ? remaining : remaining / (header.maximum_work + text_work);
        if (header.words <= sizeof(words) / sizeof(*words))
        {
            execute(state, child, header, words, fields, texts, budget, text_work);
        }
        else
        {
            fvm_detail::vector<Cell> expanded(header.words);
            execute(state, child, header, expanded.begin(), fields, texts, budget, text_work);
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
    if (header.binary64)
    {
        RegisterLoopFrame::run<double>(state, child, header, remaining);
    }
    else
    {
        RegisterLoopFrame::run<int32_t>(state, child, header, remaining);
    }
    return FVM_OK;
}
}
#endif
