/* Copyright (c) 2026 bhgv
 * [GC:] EN: Admit exact scalar inputs and synchronize the rooted AVM2 frame at a native loop exit.
 * RU: Проверить точные скалярные входы и синхронизировать удерживаемый кадр AVM2 при выходе из цикла.
 */
#include "register_lowering.hpp"
#include "register_members.hpp"
#include "register_checkpoint.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "register_direct.hpp"
#include "../array_instance.hpp"
#include "../graphics.hpp"
#include "../debug_frame.hpp"
#include "../pane_call.h"
#include "../xml_value.hpp"
#include "../../jit/mode_internal.hpp"
#include "../../core/exception_internal.hpp"
#include "../../core/native_call_guard.hpp"
#include "../../core/object_root_scope.hpp"
#include "../../core/property_lookup.hpp"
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
    /* [GC:] EN: Publish the entry receiver as a scope without a stack copy.
     * RU: Опубликовать получателя в области видимости без копии в стек. */
    static FVM_Result scope_entry(Invocation &state);

    /* [GC:] EN: Transfer count verified instructions from first through rooted stores in state.
     * RU: Выполнить count проверенных команд от first с записью корней в state. */
    static FVM_Result moves(Invocation &state, size_t first, size_t count);

    /* [GC:] EN: Publish ordered copies after the caller has admitted their ABC interval.
     * RU: Записать копии по порядку после проверки участка команд ABC вызывающим кодом. */
    static FVM_Result admitted_moves(Invocation &state, size_t first, size_t count, const FVM_Value *result = 0);
    static void copy_local(Activation &activation, const Instruction &load, size_t target);
    static FVM_Result move_trace(Invocation &state, size_t first, size_t count);


    /* [GC:] EN: Apply flags at first in state and resume on the selected edge.
     * On a guard miss leave the frame unchanged and resume at first.
     * RU: Применить флаги с позиции first в state и выбрать продолжение.
     * При отказе проверки сохранить кадр и продолжить с first. */
    static FVM_Result test(Invocation &state, size_t first, unsigned int flags);


    /* [GC:] EN: Read at first, optionally copying the result in state. Resume
     * only at the store if a getter spent the budget or armed the debugger.
     * RU: Читать с first, при необходимости копируя результат в state. Если
     * геттер потратил бюджет или включил отладчик, возобновить с записи. */
    static FVM_Result read(Invocation &state, size_t first, unsigned int flags);

    /* [GC:] EN: Admit and commit a typed copy from a local or a completed call.
     * On a guard miss, resume before the first unexecuted instruction.
     * RU: Проверить и записать типизированную копию локальной или результата.
     * При отказе продолжить с первой неисполненной команды. */
    static FVM_Result typed_store(Invocation &state, size_t cast, FVM_Value value, bool load);

    /* [GC:] EN: Copy the rooted local at first through its verified coercion.
     * RU: Скопировать удерживаемый локальный слот first через проверенное приведение. */
    static FVM_Result copy_typed(Invocation &state, size_t first);

    /* [GC:] EN: Read an indexed value and publish its alias and comparison.
     * Resume after the read or its store when the longer passage cannot run.
     * RU: Прочитать значение по индексу и записать копию и сравнение.
     * Продолжить после чтения либо записи, если длинный проход недоступен. */
    static FVM_Result read_index_equal(Invocation &state, size_t first);


    /* [GC:] EN: Commit successful native results from the plan at offset.
     * RU: Записать результаты успешного машинного участка по смещению offset. */
    static FVM_Result compare(Invocation &state, size_t offset);


    /* [GC:] EN: Borrow call operands from state. Plan encodes a PC or a drawing continuation.
     * RU: Заимствовать операнды вызова в state. Plan задаёт позицию либо продолжение рисования. */
    static FVM_Result invoke(Invocation &state, unsigned int plan);

    /* [GC:] EN: Finish a checked primitive or untyped return without an operand stack entry.
     * RU: Завершить проверенный примитивный либо нетипизированный возврат без записи в стек. */
    static FVM_Result invoke_return(Invocation &state, size_t pc, FVM_Value &value);


    /* [GC:] EN: Charge and dispatch the property instruction at pc in state.
     * The owner retains receiver, key and args until result is delivered.
     * RU: Списать работу и выполнить команду свойства в pc кадра state.
     * Владелец удерживает receiver, key и args до получения result. */
    static FVM_Result invoke_at(Invocation &state, size_t pc, const FVM_Value &receiver, const FVM_Value &key,
                                const FVM_Value *args, FVM_Value &result);


    /* [GC:] EN: Evaluate count operands into scratch and publish numeric
     * locals in state. Return false on a guard miss before changing the frame.
     * RU: Вычислить count операндов в scratch и записать числа в кадр state.
     * При отказе проверки вернуть false до изменений кадра. */
    static bool evaluate_arguments(Invocation &state, const RegisterCallArguments &arguments,
                                   size_t count, FVM_Value *scratch);


    /* [GC:] EN: Carry the receiver from its producer to the consuming property operation.
     * RU: Передать вычисленного получателя из источника в операцию-потребитель. */
    static FVM_Result invoke_receiver(Invocation &state, unsigned int plan,
                                      const RegisterCallArguments *arguments = 0, const unsigned char *stages = 0);

    /* [GC:] EN: Call a producer using verified operands borrowed from the active frame.
     * RU: Вызвать источник с проверенными операндами из удерживаемого кадра. */
    static FVM_Result invoke_producer(Invocation &state, size_t pc, size_t first, bool span,
                                      FVM_Value *scratch, FVM_Value &result);


    /* [GC:] EN: Execute a guarded callstatic with its consumer. Only output contains scratch data.
     * RU: Выполнить проверенный callstatic с потребителем. Временные данные находятся в output. */
    static FVM_Result scalar(Invocation &state, const RegisterInvokeDraw &plan,
                             RegisterDrawOutput &output, const FVM_Value &receiver);

    /* EN: Check and run a complete numerical expression before any guest effect.
     * RU: Проверить и выполнить целое числовое выражение до гостевых эффектов. */
    static FVM_Result chain(Invocation &state, const RegisterInvokeDraw &plan);

    /* [GC:] EN: Publish the result after admitting all scalar work and inputs.
     * RU: Опубликовать результат после проверки всей числовой работы и входов. */
    static FVM_Result commit_scalar(Invocation &state, const RegisterInvokeDraw &plan,
                                    RegisterDrawOutput &output, FVM_Object *clip, unsigned long work,
                                    const RegisterInvokeStores *stores = 0);



    /* [GC:] EN: Resolve the typed call descriptor over the rooted activation in state.
     * RU: Разрешить типизированный вызов по descriptor на удерживаемом кадре state. */
    static FVM_Result draw(Invocation &state, size_t descriptor, const void *cells = 0);


    /* [GC:] EN: Verify receivers and borrow live fields for this native entry.
     * RU: Проверить получателей и заимствовать живые поля для текущего входа. */
    static bool admit(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                      RegisterBoundField *fields);

    /* [GC:] EN: Select a version by inspecting the rooted receiver at this entry.
     * RU: Выбрать вариант по удерживаемому получателю текущего входа. */
    static const FVM_JitCode &select(Invocation &state, const FVM_JitCode &general, RegisterLoopHeader &header);

    /* [GC:] EN: Prepare rooted ASCII views and cap a complete passage by the remaining guest work.
     * RU: Подготовить удерживаемые буферы ASCII и проверить бюджет на целый проход. */
    static bool admit_text(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                           RegisterTextView *views, unsigned long remaining, unsigned long &work);

    /* [GC:] EN: Execute complete iterations and publish the resulting locals.
     * RU: Выполнить целые итерации и опубликовать результат в локальных слотах. */
    template <class Cell>
    static FVM_Result run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                    unsigned long remaining, bool observed);

    /* [GC:] EN: Execute bounded passages and publish the frame before each checkpoint.
     * RU: Выполнять ограниченные порции и публиковать кадр до каждой контрольной точки. */
    template <class Cell>
    static FVM_Result run_sliced(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                                 size_t first, const void *gc_frame);

    /* [GC:] EN: Restore one active AVM2 frame before polling and resuming its loop.
     * RU: Восстановить активный кадр AVM2 перед опросом и продолжением его цикла. */
    static FVM_Result resume_nested(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                                    const double *words, size_t index);

    /* [GC:] EN: Resume a loop using the active frame's rooted operand stack.
     * RU: Продолжить цикл со стеком операндов активного кадра под корнями. */
    static FVM_Result resume_stack(Invocation &state);

    /* [GC:] EN: Initialize cells and check inputs. On refresh, reload only
     * container views and fields invalidated by a host checkpoint.
     * RU: Инициализировать ячейки и проверить входы. При refresh обновлять
     * только контейнеры и поля после контрольной точки хоста. */
    template <class Cell>
    static bool capture(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                        Cell *words, const RegisterBoundField *fields, bool refresh = false);

    /* [GC:] EN: Execute with a prepared cell buffer. The last native argument is
     * a reservation for ordinary loops or a resume marker for sliced regions.
     * RU: Исполнить код с готовыми ячейками. Последний машинный аргумент хранит
     * резерв обычного цикла либо метку продолжения метода с порциями. */
    template <class Cell>
    static void execute(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                        Cell *words, const RegisterBoundField *fields, const RegisterTextView *texts,
                        unsigned long budget, unsigned long text_work, size_t admission);
};


/* [GC:] EN: Match the same-domain class without publishing or saving a reference.
 * RU: Сверить класс текущего домена без публикации или сохранения ссылки. */
static bool matching_register_classes(const FVM_AVM2Movie &movie, const FVM_Value *locals,
                                      const RegisterClassVersion &version)
{
    for (size_t i = 0; i < version.count; ++i)
    {
        const RegisterClassChoice &choice = version.receivers[i];
        if (register_instance(movie, locals[choice.local], choice.klass).index != choice.klass)
        {
            return false;
        }
    }
    return true;
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
const FVM_JitCode &RegisterLoopFrame::select(Invocation &state, const FVM_JitCode &general, RegisterLoopHeader &header)
{
    const Activation &activation = state.activation;
    for (size_t i = 0; i < general.blocks.size(); ++i)
    {
        const FVM_JitCode &version = *general.blocks[i].code;
        std::memcpy(&header, version.source.begin(), sizeof(header));
        if (matching_register_classes(activation.script_.movie, activation.locals_.begin(), header.specialization))
        {
            return version;
        }
    }
    std::memcpy(&header, general.source.begin(), sizeof(header));
    return general;
}

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
bool RegisterLoopFrame::admit(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                              RegisterBoundField *fields)
{
    const Activation &activation = state.activation;
    const FVM_AVM2Movie &movie = activation.script_.movie;
    if (!matching_register_classes(movie, activation.locals_.begin(), header.specialization))
    {
        return false;
    }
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
#include "register_loop_execute.inc"

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
FVM_Result RegisterLoopFrame::run(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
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
        return FVM_OK;
    }
    const unsigned long quantum = FVM_AVM2_REGISTER_POLL_WORK;
    if ((header.returns || (observed && header.inline_cycles)) && required > quantum)
    {
        /* EN: Leave long counts to ordinary loop entry gates with their own checkpoints.
         * RU: Длинные циклы передать обычным входам с собственными контрольными точками. */
        return FVM_OK;
    }
    fvm_detail::vector<Cell> expanded;
    Cell *cells = words;
    try
    {
        fvm_detail::vector<RegisterBoundField> expanded_fields(header.fields > RegisterLoopInlineFields ? header.fields : 0);
        RegisterBoundField *fields = expanded_fields.empty() ? inline_fields : expanded_fields.begin();
        if ((header.fields || header.calls || header.borrows) && !admit(state, child, header, fields))
        {
            return FVM_OK;
        }
        fvm_detail::vector<RegisterTextView> expanded_texts(header.texts > RegisterLoopInlineTexts ? header.texts : 0);
        RegisterTextView *texts = expanded_texts.empty() ? inline_texts : expanded_texts.begin();
        unsigned long text_work = 0;
        if (header.texts && !admit_text(state, child, header, texts, remaining, text_work))
        {
            return FVM_OK;
        }
        const unsigned long iteration = header.branching ? required : header.maximum_work.fixed + text_work;
        const unsigned long slice = observed ? std::min(remaining, std::max(quantum, iteration)) : remaining;
        const unsigned long budget = header.branching ? slice : header.once ? 1 : slice / iteration;
        if (header.words > RegisterLoopInlineWords)
        {
            expanded.resize(header.words);
            cells = expanded.begin();
        }
        if (!capture(state, child, header, cells, fields))
        {
            return FVM_OK;
        }
        execute(state, child, header, cells, fields, texts, budget, text_work, required);
    }
    catch (const std::bad_alloc &)
    {
        /* EN: The original handlers remain available after scratch allocation failure.
         * RU: При нехватке памяти для буфера остаются доступны штатные обработчики. */
        return FVM_OK;
    }
    /* [GC:] EN: The frame is now authoritative. Only a complete exit with no
     * intervening checkpoint may consume the numeric cells. Keep native effects
     * outside the speculative allocation handler so an error cannot replay them.
     * RU: Кадр уже обновлён. Читать числа можно только после полного выхода
     * без промежуточного опроса. Нативный вызов вынесен из обработки ошибок
     * подготовки, чтобы отказ не приводил к повтору эффекта. */
    if (header.draw && !observed && state.condition && state.next == header.exit)
    {
        return draw(state, header.draw, cells);
    }
    return FVM_OK;
}


/* EN: Compute the current distance to the guest instruction ceiling.
 * RU: Вычислить текущий остаток до предела гостевых команд. */
static unsigned long register_work_left(const FVM_Context &context)
{
    const unsigned long limit = context.runtime->config.instruction_limit;
    const unsigned long ceiling = limit ? limit : std::numeric_limits<unsigned long>::max();
    return context.avm1_steps < ceiling ? ceiling - context.avm1_steps : 0;
}


#include "register_nested_resume.inc"
#include "register_loop_resume.inc"
#include "register_direct_runtime.inc"
#include "register_invoke_runtime.inc"
#include "register_receiver_runtime.inc"
#include "register_stack_runtime.inc"


/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
FVM_Result enter_register_loop(FVM_JitInvocation *frame, unsigned int child_index)
{
    Invocation &state = *static_cast<Invocation *>(frame);
    FVM_Context *context = state.context;
    state.condition = false;
    const FVM_JitBlock &block = state.code->blocks[child_index];
    state.next = block.offset;
    RegisterLoopHeader header;
    const FVM_JitCode &child = RegisterLoopFrame::select(state, *block.code, header);
    if (header.forward_calls && ((!header.sliced && !direct_interval(state, header.exit - block.offset)) ||
        context->avm2_trace_level || fvm_sampler_active(*context) || !fvm_gc_background_slice_allowed(context)))
    {
        return FVM_OK;
    }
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
    if (header.sliced)
    {
        if (status != FVM_OK)
        {
            return status;
        }
        return header.binary64 ?
            RegisterLoopFrame::run_sliced<double>(state, child, header, block.offset, gc_frame) :
            RegisterLoopFrame::run_sliced<int32_t>(state, child, header, block.offset, gc_frame);
    }
    while (status == FVM_OK && register_slice_allowed(state, header, block.offset))
    {
        const bool observed = external_poll || !fvm_gc_background_slice_allowed(context);
        const unsigned long previous = context->avm1_steps;
        const unsigned long remaining = register_work_left(*context);
        if (!remaining || remaining < header.maximum_work.fixed)
        {
            break;
        }
        if (header.binary64)
        {
            status = RegisterLoopFrame::run<double>(state, child, header, remaining, observed);
        }
        else
        {
            status = RegisterLoopFrame::run<int32_t>(state, child, header, remaining, observed);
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
