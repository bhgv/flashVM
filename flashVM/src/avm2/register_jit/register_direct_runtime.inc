/* Copyright (c) 2027 bhgv
 * [GC:] EN: Borrow live locals across a typed drawing call and publish only its final result.
 * RU: Удерживать локальные при типизированном вызове и записывать только конечный результат.
 */


/* [GC:] EN: Admit count ABC instructions in state without skipping an
 * observable poll. A rooted call chain may span an input poll because GC
 * activation returns immediately in that turn. Each guest effect requires
 * the caller to check eligibility again before advancing the frame.
 * RU: Допустить count команд ABC в state без пропуска наблюдаемого опроса.
 * Цепочка с корнями в кадре может пройти опрос при вводе: активация GC
 * в этом проходе сразу возвращается. После каждого эффекта нужно повторно
 * проверить допуск, прежде чем менять состояние кадра. */
static bool direct_interval(const Invocation &state, size_t count, bool rooted_chain = false)
{
    const FVM_Context &context = *state.context;
    const unsigned long phase = state.steps & FVM_JIT_POLL_MASK;
    const bool within_poll = phase && count <= FVM_JIT_POLL_MASK + 1 - phase;
    return (within_poll || (rooted_chain && context.gc_background.input)) &&
        !context.worker && !context.exception_pending && !context.fault_pending &&
        !context.execution_mode.breakpoint_busy && !context.execution_mode.replay_depth &&
        !context.execution_mode.breakpoint_step && !context.crash.source_step.armed &&
        !context.execution_mode.breakpoint_handler && !context.execution_mode.breakpoint_probe &&
        register_work_left(context) >= count;
}


#include "register_test_runtime.inc"
#include "register_read_runtime.inc"
#include "register_compare_runtime.inc"

extern "C" FVM_Result fvm_abc_stack(FVM_JitInvocation *, unsigned int); /* Ordinary GetLocal fallback. */


/* [GC:] EN: A native input turn suppresses collection at its first ABC poll.
 * Preserve both work units and the scope root. A passive crash frame may
 * record both PCs when their source is the same. Active observers use the ordinary load.
 * RU: На первом опросе ABC при нативном вводе сборка отложена. Учесть обе
 * команды и удержать корень области. Пассивный кадр ошибки записывает обе
 * позиции одного источника. Активным наблюдателям доступны обычные команды. */
FVM_Result RegisterLoopFrame::scope_entry(Invocation &state)
{
    FVM_Context &context = *state.context;
    Activation &activation = state.activation;
    const FVM_Value &receiver = activation.locals_[0];
    if (!context.gc_background.input || state.steps || context.worker ||
        (state.diagnostic && state.operations[0].source != state.operations[1].source) ||
        context.execution_mode.breakpoint_probe || context.execution_mode.breakpoint_handler ||
        context.execution_mode.replay_depth || context.execution_mode.breakpoint_busy ||
        context.execution_mode.breakpoint_step || context.crash.source_step.armed ||
        receiver.type == FVM_VALUE_NULL || receiver.type == FVM_VALUE_UNDEFINED ||
        register_work_left(context) < 2)
    {
        return fvm_abc_stack(&state, 0);
    }
    if (state.diagnostic)
    {
        state.next = 1;
        state.diagnostic->locate(state.operations[0]);
    }
    const FVM_Result charged = activation.script_.work.step(2);
    if (charged != FVM_OK)
    {
        return charged;
    }
    if (state.diagnostic)
    {
        state.diagnostic->locate(state.operations[1]);
    }
    activation.scopes_.push_back(receiver);
    state.steps += 2;
    state.next = 2;
    ++context.execution_mode.stats.native_entries;
    ++context.execution_mode.abc_register_regions;
    return FVM_OK;
}


/* [GC:] EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_scope(FVM_JitInvocation *frame, unsigned int)
{
    return RegisterLoopFrame::scope_entry(*static_cast<Invocation *>(frame));
}


/* [GC:] EN: Admit and execute a standalone interval of local copies.
 * RU: Проверить и выполнить самостоятельный участок локальных копий. */
FVM_Result RegisterLoopFrame::moves(Invocation &state, size_t first, size_t count)
{
    state.next = first;
    return direct_interval(state, count) ? admitted_moves(state, first, count) : FVM_OK;
}


/* [GC:] EN: Write through the activation's reference projection even when
 * the source and destination are the same local.
 * RU: Обновить отображение ссылок кадра, даже если исходный и записываемый слоты совпадают. */
void RegisterLoopFrame::copy_local(Activation &activation, const Instruction &load, size_t target)
{
    if (load.opcode == PushNull || load.opcode == PushFalse || load.opcode == PushTrue)
    {
        FVM_Value literal;
        if (load.opcode == PushNull)
        {
            default_value(ObjectType, literal);
        }
        else
        {
            fvm_value_boolean(&literal, load.opcode == PushTrue);
        }
        activation.store_local(target, literal);
    }
    else
    {
        activation.store_local(target, load.opcode == GetLocal ? activation.locals_[load.index] : load.literal);
    }
}


/* [GC:] EN: Publish an optional call result, then copy rooted locals in ABC
 * order. Charge the admitted interval once before its stores.
 * RU: Записать необязательный результат вызова, затем удерживаемые слоты
 * в порядке ABC. Учесть уже проверенный интервал один раз перед записью. */
FVM_Result RegisterLoopFrame::admitted_moves(Invocation &state, size_t first, size_t count, const FVM_Value *result)
{
    Activation &activation = state.activation;
    const size_t exit = first + count;
    if (state.diagnostic)
    {
        state.diagnostic->locate(state.operations[exit - 1]);
    }
    const FVM_Result status = activation.script_.work.step(count);
    if (status != FVM_OK)
    {
        return status;
    }
    if (result)
    {
        activation.store_local(state.operations[first++].index, *result);
    }
    for (size_t pc = first; pc < exit; pc += 2)
    {
        copy_local(activation, state.operations[pc], state.operations[pc + 1].index);
    }
    state.steps += count;
    state.next = exit;
    return FVM_OK;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_moves(FVM_JitInvocation *frame, unsigned int span)
{
    return RegisterLoopFrame::moves(*static_cast<Invocation *>(frame), span / FVM_AVM2_MOVE_MAX_PAIRS,
        2 * (1 + span % FVM_AVM2_MOVE_MAX_PAIRS));
}


/* [GC:] EN: Charge before mutating locals and preserve the original stack,
 * branch destination and final source position. Tight budgets, polls and
 * active observers enter at the original ABC instruction.
 * RU: Списать работу до записи локальных и сохранить стек, цель перехода и
 * последнюю позицию источника. При малом бюджете, опросе или наблюдении
 * перейти к исходной команде ABC. */
FVM_Result RegisterLoopFrame::move_trace(Invocation &state, size_t first, size_t count)
{
    state.next = first;
    if (!direct_interval(state, count))
    {
        return FVM_OK;
    }
    const FVM_Result status = state.activation.script_.work.step(count);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t pc = first, last = first;
    for (size_t remaining = count; remaining;)
    {
        const Instruction &operation = state.operations[pc];
        if (operation.opcode == Jump)
        {
            last = pc;
            pc = operation.index;
            --remaining;
        }
        else
        {
            last = pc + 1;
            copy_local(state.activation, operation, state.operations[last].index);
            pc += 2;
            remaining -= 2;
        }
    }
    if (state.diagnostic)
    {
        state.diagnostic->locate(state.operations[last]);
    }
    state.steps += count;
    state.next = pc;
    ++state.context->execution_mode.stats.native_entries;
    ++state.context->execution_mode.abc_register_regions;
    return FVM_OK;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_move_trace(FVM_JitInvocation *frame, unsigned int span)
{
    return RegisterLoopFrame::move_trace(*static_cast<Invocation *>(frame), span / FVM_AVM2_MOVE_TRACE_WORK,
        1 + span % FVM_AVM2_MOVE_TRACE_WORK);
}


/* [GC:] EN: Recheck the real terminal and its visible own adapter on each
 * entry. Never cache a host pointer in generated code. Refuse inherited,
 * shadowed, collector-aware and foreign bindings before the call.
 * RU: Каждый раз проверять сам терминал и его собственный видимый адаптер.
 * Не хранить указатель хоста в машинном коде. Отказать до вызова при
 * наследовании, подмене, чужой привязке или специальном режиме сборщика. */
static const FVM_PaneBinding *pane_binding(FVM_Context *context, FVM_Object *port,
                                           const FVM_Value &name, size_t arity)
{
    if (port->resource_kind != FVM_RESOURCE_PLAIN_OBJECT || port->owner != context || port->metatable)
    {
        return 0;
    }
    const FVM_Value *terminal = context->global->properties.get("styxTerminal");
    if (!terminal || terminal->type != FVM_VALUE_OBJECT || terminal->object != port)
    {
        return 0;
    }
    const fvm_detail::string key(name.string, fvm_string_size(name));
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator method = port->methods.find(key);
    if (method == port->methods.end() || method->second.callback != fvm_avm2_pane_adapter ||
        method->second.root || method->second.collector_entry || !fvm_property_available(context, port, key) ||
        fvm_property_data(context, port->properties, key) ||
        fvm_property_find(context, port->accessors, key) != port->accessors.end())
    {
        return 0;
    }
    const FVM_PaneBinding *binding = static_cast<const FVM_PaneBinding *>(method->second.userdata);
    return binding && binding->arity == arity && binding->operation ? binding : 0;
}


/* EN: Charge the original loads and call before entering native code.
 * The consumer is charged separately because the operation can use work.
 * RU: Учесть чтения и вызов перед входом в нативную функцию. Потребитель
 * учитывается отдельно, поскольку сама операция может потратить бюджет. */
static FVM_Result begin_draw(Invocation &state, size_t call, FVM_ExecutionWorkScope &work)
{
    const size_t count = call + 1 - state.next;
    if (state.diagnostic)
    {
        state.diagnostic->locate(state.operations[call]);
    }
    state.steps += count;
    state.next = call + 1;
    const FVM_Result status = work.step(count);
    if (status == FVM_OK)
    {
        state.context->gc_background.frame = 0;
        ++state.context->execution_mode.stats.native_entries;
        ++state.context->execution_mode.abc_register_regions;
    }
    return status;
}


/* EN: Consume the raw decision in a forward branch, discard it, or
 * materialize a visible local. No operand stack result is needed.
 * RU: Использовать ответ в прямом переходе, отбросить или записать в
 * видимую локальную переменную. Промежуточный операнд в стеке не нужен. */
static FVM_Result finish_draw(Invocation &state, int accepted)
{
    const Instruction &sink = state.operations[state.next++];
    if (state.diagnostic)
    {
        state.diagnostic->locate(sink);
    }
    ++state.steps;
    FVM_Result status = state.activation.checkpoint(false, 0);
    if (status == FVM_OK && state.diagnostic)
    {
        status = fvm_debug_breakpoint_poll(state.context, 0);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (sink.opcode == SetLocal)
    {
        FVM_Value value;
        if (accepted == FVM_PANE_VOID)
        {
            fvm_value_undefined(&value);
        }
        else
        {
            fvm_value_boolean(&value, accepted);
        }
        state.activation.store_local(sink.index, value);
    }
    else if (sink.opcode != Pop)
    {
        const bool truth = accepted != FVM_PANE_VOID && accepted != 0;
        state.condition = truth == (sink.opcode == IfTrue);
        if (state.condition)
        {
            state.next = sink.index;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Borrow local arguments until the callback returns. No lookup
 * or fallback is permitted after the first native effect. Exceptions see
 * the call's original PC, even when the callback replaces the binding.
 * RU: Удерживать аргументы до возврата функции. После начала операции
 * нельзя повторять поиск и вызов. Для исключений сохраняется исходная
 * позиция вызова, даже если операция заменила привязку. */
FVM_Result RegisterLoopFrame::draw(Invocation &state, size_t descriptor, const void *cells)
{
    typedef int (*DrawNumbers)(const FVM_Value *, RegisterDrawOutput *, const void *);
    DrawNumbers evaluate = 0;
    RegisterDrawLeaf plan;
    if (descriptor & FVM_DRAW_LEAF_MARK)
    {
        const FVM_JitCode &group = *state.code->blocks.back().code;
        std::memcpy(&plan, group.source.begin() + (descriptor & ~FVM_DRAW_LEAF_MARK), sizeof(plan));
        const unsigned char *entry = static_cast<const unsigned char *>(group.memory) + plan.entry;
        std::memcpy(&evaluate, &entry, sizeof(evaluate));
    }
    const size_t pc = evaluate ? plan.call : descriptor / fvm_pen::OperationCount;
    const fvm_pen::Operation pen = static_cast<fvm_pen::Operation>(
        evaluate ? plan.pen : descriptor % fvm_pen::OperationCount);
    Activation &activation = state.activation;
    FVM_Context *context = state.context;
    const Instruction *code = state.operations;
    const Instruction &call = code[pc];
    const size_t first = evaluate ? plan.first : pc - call.arguments - 1;
    const bool consume = call.opcode == CallProperty;
    state.next = first;
    if (!direct_interval(state, pc + 1 - first + consume))
    {
        return FVM_OK;
    }
    const FVM_Value *locals = activation.locals_.begin();
    const size_t source = evaluate ? plan.receiver : first;
    const FVM_Value &receiver = locals[code[source].index];
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.metatable)
    {
        return FVM_OK;
    }
    if (pen != fvm_pen::None)
    {
        FVM_Object *clip = evaluate && code[source + 1].opcode == GetProperty ?
            cached_display_graphics(activation.script_, receiver) : graphics_owner(context, receiver);
        if (!clip || clip->owner != context)
        {
            return FVM_OK;
        }
        RegisterDrawOutput output;
        double (&v)[FVM_GRAPHICS_NUMERIC_SLOTS] = output.arguments;
        std::memset(v, 0, sizeof(v));
        if (evaluate)
        {
            if (!evaluate(locals, &output, cells))
            {
                return FVM_OK;
            }
        }
        else
        {
            for (size_t i = 0; i < call.arguments; ++i)
            {
                const Instruction &load = code[first + i + 1];
                if (!capture_number(load.opcode == GetLocal ? locals[load.index] : load.literal, v[i]))
                {
                    return FVM_OK;
                }
            }
        }
        if (!prepare_graphics(*clip, pen, call.arguments, v))
        {
            return FVM_OK;
        }
        const FVM_Result started = begin_draw(state, pc, activation.script_.work);
        if (started != FVM_OK)
        {
            return started;
        }
        if (evaluate)
        {
            for (unsigned int i = 0; i < plan.stores; ++i)
            {
                FVM_Value value;
                fvm_value_number(&value, output.locals[i]);
                activation.store_local(plan.targets[i], value);
            }
        }
        const FVM_Result status = numeric_graphics(*clip, pen, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
        return status == FVM_OK && consume ? finish_draw(state, FVM_PANE_VOID) : status;
    }
    const FVM_Value &name = activation.script_.movie.properties[call.index].member;
    const FVM_Value &request = locals[code[first + 1].index];
    if (request.type != FVM_VALUE_OBJECT || !request.object || request.object->owner != context || request.metatable)
    {
        return FVM_OK;
    }
    double revision = 0;
    if (call.arguments == FVM_PANE_REVISION_ARGS && !capture_number(locals[code[first + 2].index], revision))
    {
        return FVM_OK;
    }
    FVM_Object *port = receiver.object;
    const FVM_PaneBinding *binding = pane_binding(context, port, name, call.arguments);
    if (!binding)
    {
        return FVM_OK;
    }
    const FVM_Result started = begin_draw(state, pc, activation.script_.work);
    if (started != FVM_OK)
    {
        return started;
    }
    FVM_PaneReply reply;
    {
        fvm_resource_fault_begin(context);
        FVM_NativeCallGuard guard(context);
        reply = binding->operation(context, binding->view, request.object, revision, 0);
        reply.status = fvm_exception_complete(context, port, reply.status);
    }
    return reply.status == FVM_OK && consume ? finish_draw(state, reply.accepted) : reply.status;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_draw(FVM_JitInvocation *frame, unsigned int call)
{
    return RegisterLoopFrame::draw(*static_cast<Invocation *>(frame), call);
}
