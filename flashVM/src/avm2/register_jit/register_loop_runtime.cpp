/* Copyright (c) 2026 bhgv
 * [GC:] EN: Admit exact scalar inputs and synchronize the rooted AVM2 frame at a native loop exit.
 * RU: Проверить точные скалярные входы и синхронизировать удерживаемый кадр AVM2 при выходе из цикла.
 */
#include "register_lowering.hpp"
#include "register_members.hpp"
#include "register_checkpoint.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../core_members.hpp"
#include "../loader.hpp"
#include "../dictionary_index.hpp"
#include "../numeric_index.hpp"
#include "../vector_value.hpp"
#include "../../avm1/encoding_constants.h"
#include "../../core/sampler_state.hpp"
#include "../../core/string_internal.hpp"
#include "../../gc/background/interactive.h"
#include <algorithm>
#include <cstring>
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
    /* [GC:] EN: Verify receivers and borrow live fields for this native entry.
     * RU: Проверить получателей и заимствовать живые поля для текущего входа. */
    static bool admit(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                      RegisterBoundField *fields);

    /* [GC:] EN: Prepare rooted ASCII views and cap a complete passage by the remaining guest work.
     * RU: Подготовить удерживаемые буферы ASCII и проверить бюджет на целый проход. */
    static bool admit_text(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                           RegisterTextView *views, unsigned long remaining, unsigned long &work);

    /* [GC:] EN: Execute complete iterations and publish the resulting locals.
     * RU: Выполнить целые итерации и опубликовать результат в локальных слотах. */
    template <class Cell>
    static void run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                    unsigned long remaining, bool observed);

    /* [GC:] EN: Execute complete iterations using a prepared cell buffer.
     * RU: Выполнить целые итерации с подготовленным буфером ячеек. */
    template <class Cell>
    static void execute(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                        Cell *words, const RegisterBoundField *fields, const RegisterTextView *texts,
                        unsigned long budget, unsigned long text_work, size_t required);
};

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
bool RegisterLoopFrame::admit(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                              RegisterBoundField *fields)
{
    const Activation &activation = state.activation;
    const FVM_AVM2Movie &movie = activation.script_.movie;
    if (header.calls && (state.context->avm2_trace_level || fvm_sampler_active(*state.context) ||
        activation.depth_ + header.inline_depth >= FVM_AVM1_MAX_SCRIPT_DEPTH || activation.method_.entry != activation.script_.index ||
        movie.state_bytes > activation.available_ || header.inline_bytes > activation.available_ - movie.state_bytes))
    {
        return false;
    }
    return header.deferred_calls || bind_register_members(activation.script_, activation.locals_.begin(),
        child.source.begin() + sizeof(header), header, fields);
}

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
bool RegisterLoopFrame::admit_text(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                                   RegisterTextView *views, unsigned long remaining, unsigned long &work)
{
    const unsigned char *cursor = child.source.begin() + sizeof(header) + header.homes * sizeof(RegisterHome) +
        header.fields * sizeof(RegisterField) + header.field_uses * sizeof(RegisterFieldUse) + header.calls * sizeof(RegisterCall) +
        header.borrows * sizeof(RegisterBorrow);
    unsigned long room = remaining - header.maximum_work.fixed;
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
                               Cell *words, const RegisterBoundField *fields, const RegisterTextView *texts,
                               unsigned long budget, unsigned long text_work, size_t required)
{
    fvm_detail::vector<FVM_Value> &locals = state.activation.locals_;
    FVM_GCValueBuffer &stack = state.activation.stack_;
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
        if (home.source == DirectFieldSource)
        {
            FVM_Value *const field = fields[home.slot].value;
            if (sizeof(Cell) != sizeof(field))
            {
                return;
            }
            std::memcpy(words + i + 1, &field, sizeof(field));
            continue;
        }
        if (home.source == InlineSource || !home.read_before_write)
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
            const FVM_Value *base = vector->elements.begin();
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
        const FVM_Value &value = home.source == FieldSource ? *fields[home.slot].value : locals[home.slot];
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

    typedef unsigned long (*LoopLeaf)(Cell *, unsigned long, const RegisterTextView *, size_t);
    LoopLeaf leaf;
    std::memcpy(&leaf, &child.memory, sizeof(leaf));
    words[0] = 0;
    const unsigned long left = leaf(words, budget, texts, required);
    if (left == budget)
    {
        /* EN: First-key rejection leaves every local and work counter untouched.
         * RU: Отказ на первом ключе сохраняет все локальные слоты и счётчики работы. */
        return;
    }
    const unsigned long consumed = budget - left;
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
    /* [GC:] EN: Pure forward execution has changed only scratch cells. If a
     * call ran, validate its dispatch before publishing locals or work.
     * RU: Прямой числовой участок изменил только временные ячейки. Если был
     * вызов, проверить привязку до публикации локальных и учёта работы. */
    if (inline_work && header.deferred_calls &&
        !bind_register_members(state.activation.script_, locals.begin(), homes, header, 0))
    {
        return;
    }
    FVM_ExecutionModeState &mode = state.context->execution_mode;
    ++mode.stats.native_entries;
    mode.abc_register_regions += header.once;
    uint32_t outcome;
    std::memcpy(&outcome, words, sizeof(outcome)); /* Zero for suspension, one for exit, or a resume PC plus two. */
    if (header.math && outcome == 1)
    {
        stack.pop_back();
    }
    const size_t writebacks = header.returns ? 0 : header.homes;
    for (size_t i = 0; i < writebacks; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
        if (home.written && home.source != DirectFieldSource && home.source != InlineSource)
        {
            if (home.source == TrueLocalSource || home.source == FalseLocalSource)
            {
                unsigned int cell;
                unsigned char predicate;
                std::memcpy(&cell, child.source.begin() + header.write_guards + i * sizeof(cell), sizeof(cell));
                std::memcpy(&predicate, words + cell, sizeof(predicate));
                const RegisterBoolean required = home.source == TrueLocalSource ? RegisterBooleanTrue : RegisterBooleanFalse;
                if (predicate != required)
                {
                    continue;
                }
            }
            FVM_Value value;
            if (home.source == BooleanSource)
            {
                unsigned char predicate;
                std::memcpy(&predicate, words + i + 1, sizeof(predicate));
                if (predicate == RegisterBooleanUnwritten)
                {
                    continue;
                }
                fvm_value_boolean(&value, predicate == RegisterBooleanTrue);
            }
            else if (home.word)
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
            else if (home.source == FieldSource)
            {
                *fields[home.slot].value = value;
            }
            else
            {
                fvm_gc_store_ref(state.activation.local_references_, home.slot, locals[home.slot], value);
            }
        }
    }
    const unsigned long work = header.branching ? consumed : consumed * (header.maximum_work.fixed + text_work);
    state.context->avm1_steps += work;
    state.steps += work - inline_work - consumed * text_work;
    if (header.returns)
    {
        if (header.return_cell)
        {
            RegisterHome output;
            std::memcpy(&output, homes + (header.return_cell - 1) * sizeof(output), sizeof(output));
            if (output.word)
            {
                int32_t result;
                std::memcpy(&result, words + header.return_cell, sizeof(result));
                fvm_value_number(&state.result, result);
            }
            else
            {
                fvm_value_number(&state.result, static_cast<double>(words[header.return_cell]));
            }
        }
        state.returned = true;
    }
    state.condition = outcome == 1;
    if (state.condition)
    {
        state.next = header.exit;
    }
    else if (outcome > 1)
    {
        state.next = outcome - 2;
    }
}

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
void RegisterLoopFrame::run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                           unsigned long remaining, bool observed)
{
    Cell words[RegisterLoopInlineWords];
    RegisterBoundField inline_fields[RegisterLoopInlineFields];
    RegisterTextView inline_texts[RegisterLoopInlineTexts];
    size_t required = header.maximum_work.fixed;
    if (header.maximum_work.expression &&
        (!resolve_register_work(state.activation.locals_.begin(), child.source.begin(), header, required) ||
         required > remaining))
    {
        return;
    }
    const unsigned long quantum = FVM_AVM2_REGISTER_POLL_WORK;
    if ((header.returns || (observed && header.inline_cycles)) && required > quantum)
    {
        /* EN: Leave long counts to ordinary loop entry gates with their own checkpoints.
         * RU: Длинные циклы передать обычным входам с собственными контрольными точками. */
        return;
    }
    try
    {
        fvm_detail::vector<RegisterBoundField> expanded_fields(header.fields > RegisterLoopInlineFields ? header.fields : 0);
        RegisterBoundField *fields = expanded_fields.empty() ? inline_fields : expanded_fields.begin();
        if ((header.fields || header.calls || header.borrows) && !admit(state, child, header, fields))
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
        const unsigned long iteration = header.branching ? required : header.maximum_work.fixed + text_work;
        const unsigned long slice = observed ? std::min(remaining, std::max(quantum, iteration)) : remaining;
        const unsigned long budget = header.branching ? slice : header.once ? 1 : slice / iteration;
        if (header.words <= sizeof(words) / sizeof(*words))
        {
            execute(state, child, header, words, fields, texts, budget, text_work, required);
        }
        else
        {
            fvm_detail::vector<Cell> expanded(header.words);
            execute(state, child, header, expanded.begin(), fields, texts, budget, text_work, required);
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
    const FVM_JitBlock &block = state.code->blocks[child_index];
    state.next = block.offset;
    const FVM_JitCode &child = *block.code;
    RegisterLoopHeader header;
    std::memcpy(&header, child.source.begin(), sizeof(header));
    const void *const gc_frame = register_gc_frame(state, header);
    if (!gc_frame)
    {
        context->gc_background.frame = 0;
    }
    const bool external_poll = state.diagnostic || context->execution_mode.breakpoint_probe || context->worker;
    FVM_Result status = FVM_OK;
    if ((external_poll || !fvm_gc_background_slice_allowed(context)) &&
        register_slice_allowed(state, header, block.offset))
    {
        status = register_slice_checkpoint(state, block.offset, gc_frame);
    }
    while (status == FVM_OK && register_slice_allowed(state, header, block.offset))
    {
        const bool observed = external_poll || !fvm_gc_background_slice_allowed(context);
        const unsigned long limit = context->runtime->config.instruction_limit;
        const unsigned long ceiling = limit ? limit : std::numeric_limits<unsigned long>::max();
        const unsigned long previous = context->avm1_steps;
        const unsigned long remaining = previous < ceiling ? ceiling - previous : 0;
        if (!remaining || remaining < header.maximum_work.fixed)
        {
            break;
        }
        if (header.binary64)
        {
            RegisterLoopFrame::run<double>(state, child, header, remaining, observed);
        }
        else
        {
            RegisterLoopFrame::run<int32_t>(state, child, header, remaining, observed);
        }
        if (state.returned)
        {
            return context->worker ? register_slice_checkpoint(state, state.next, gc_frame) : FVM_OK;
        }
        if (!observed || previous == context->avm1_steps)
        {
            break;
        }
        status = register_slice_checkpoint(state, state.next, gc_frame);
        if (state.condition || state.next != block.offset)
        {
            break;
        }
    }
    return status;
}
}
#endif
