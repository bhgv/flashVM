/* Copyright (c) 2026 bhgv
 * EN: Lower verified AVM2 methods through the common native call-plan backend.
 * RU: Преобразовать проверенные методы AVM2 через общий нативный генератор.
 */
#include "handlers.hpp"
#include "debug_frame.hpp"
#include "register_jit/register_loop.hpp"
#include "../jit/mode_internal.hpp"
#include <cstring>
#include <new>
#include "pane_call.h"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "core_members.hpp"
#include "register_jit/register_direct.hpp"
#include "register_jit/register_checkpoint.hpp"
#include "register_jit/register_x64.hpp"
#include "register_jit/register_lowering.hpp"
#include <algorithm>
#endif

#include "pane_call.inc"


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_AVM2Movie::~FVM_AVM2Movie()
{
    for (size_t i = 0; i < methods.size(); ++i)
    {
        delete methods[i].native;
        delete methods[i].register_native;
        delete methods[i].register_stack_native;
    }
}

namespace fvm_avm2
{


namespace
{
typedef FVM_Result (*EntryPoint)(FVM_JitInvocation *); /* Shared native call-plan entry. */


/* EN: Test a continuation entry without executing any preceding ABC instruction.
 * RU: Проверить точку продолжения без выполнения предшествующих команд ABC. */
extern "C" FVM_Result fvm_abc_resume(FVM_JitInvocation *frame, unsigned int target)
{
    frame->condition = static_cast<Invocation *>(frame)->next == target;
    return FVM_OK;
}


#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "register_jit/register_direct_plan.inc"

/* EN: Route a fresh entry, exception or switch directly by its verified PC.
 * RU: Направить обычный вход, исключение или switch прямо по проверенной позиции. */
void native_resume(FVM_JitAction &action, size_t index, size_t pc, size_t target)
{
    action.offset = index;
    action.branch = FVM_JIT_REGISTER_ROUTE;
    action.target = target;
    action.register_pc = static_cast<unsigned int>(pc);
}
#endif


/* EN: Lower a verified method and its resume entries through the shared call-plan backend.
 * RU: Перенести проверенный метод и точки продолжения в общий нативный генератор. */
FVM_Result lower_native(const FVM_AVM2Movie &movie, const Method &method,
                         const Instruction *operations, FVM_JitCode &code, bool registers, bool input)
{
    fvm_detail::vector<unsigned char> resume(method.length);
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
    const bool scope_entry = registers && input && method.length > 2 && operations[0].opcode == GetLocal &&
        operations[0].index == 0 && operations[1].opcode == PushScope;
    bool register_loops = false;
    bool register_regions = false;
#endif
    for (size_t i = method.handlers; i < method.handlers + method.handler_count; ++i)
    {
        resume[movie.handlers[i].target] = 1;
    }
    for (size_t i = 0; i < method.length; ++i)
    {
        const Instruction &ins = operations[i];
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
        if (registers && i + 1 < method.length)
        {
            const bool backward = i && is_relative_branch(ins.opcode) && ins.index < i;
            register_loops = register_loops || backward;
            if (backward && ins.index > 1 && method.klass != FVM_AVM2_NO_CLASS)
            {
                resume[ins.index] = 1;
            }
            register_regions = register_regions || register_region_candidate(movie, ins);
        }
#endif
        if (ins.opcode == LookUpSwitch)
        {
            for (size_t j = ins.index; j < ins.index + ins.arguments; ++j)
            {
                resume[movie.switch_targets[j]] = 1;
            }
        }
    }
    size_t prefix = 0;
    for (size_t i = 1; i < resume.size(); ++i)
    {
        prefix += resume[i];
    }
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
    const bool fresh_entry = registers && prefix && prefix < FVM_JIT_MAX_ACTIONS - method.length;
    prefix += fresh_entry; /* Check fresh invocations before the cold routes when there is room. */
#endif
    if (prefix > FVM_JIT_MAX_ACTIONS - method.length)
    {
        return FVM_UNSUPPORTED;
    }
    size_t actions = prefix + method.length;
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
    fvm_detail::vector<RegisterLoopGate> gates(register_loops || register_regions ? method.length : 0);
    size_t available = FVM_JIT_MAX_ACTIONS - actions;
    if (register_loops)
    {
        compile_register_loops(movie, method, operations, code, gates, available);
    }
    if (register_regions && available)
    {
        compile_register_regions(movie, method, operations, code, gates, available);
    }
    actions = FVM_JIT_MAX_ACTIONS - available;
    fvm_detail::vector<RegisterDirectSite> sites;
    if (registers)
    {
        if (!plan_direct_sites(movie, method, operations, gates, sites, actions, code))
        {
            return FVM_UNSUPPORTED;
        }
    }
    size_t direct = 0;
#else
    (void)registers;
    (void)input;
#endif
    code.actions.resize(actions);
    fvm_detail::vector<size_t> labels(method.length);
    size_t body = prefix;
    for (size_t i = 0; i < method.length; ++i)
    {
        labels[i] = body++;
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
        if (!gates.empty() && gates[i].exit)
        {
            body += 1 + gates[i].resumes;
        }
        while (direct < sites.size() && sites[direct].first == i)
        {
            body += sites[direct].routes();
            ++direct;
        }
#endif
    }
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
    direct = 0;
#endif
    size_t next = 0;
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
    if (fresh_entry)
    {
        native_resume(code.actions[next], next, 0, labels[0]);
        ++next;
    }
#endif
    for (size_t i = 1; i < resume.size(); ++i)
    {
        if (resume[i])
        {
            FVM_JitAction &action = code.actions[next];
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
            if (registers)
            {
                native_resume(action, next, i, labels[i]);
            }
            else
#endif
            {
                action.offset = next;
                action.calls.push_back(FVM_JitCall(fvm_abc_resume, static_cast<unsigned int>(i)));
                action.branch = FVM_JIT_CONDITIONAL;
                action.target = labels[i];
            }
            ++next;
        }
    }
    for (size_t i = 0; i < method.length; ++i)
    {
        const Instruction &ins = operations[i];
        size_t index = labels[i];
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
        /* EN: Let a call that covers the scalar gate try the larger interval
         * first. A guard miss falls through to the original gate at this PC.
         * RU: Сначала пробовать вызов, включающий скалярный участок целиком.
         * При отказе доступен исходный скалярный вход в той же позиции. */
        while (!gates.empty() && gates[i].exit && direct < sites.size() && sites[direct].first == i &&
               sites[direct].arguments && gates[i].exit <= sites[direct].call)
        {
            emit_direct_site(sites[direct++], code, labels, index);
        }
        if (!gates.empty() && gates[i].exit)
        {
            FVM_JitAction &gate = code.actions[index];
            gate.offset = index++;
            gate.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_loop>, static_cast<unsigned int>(gates[i].child)));
            const bool returns = gates[i].exit == method.length;
            gate.branch = returns || gates[i].resumes ? FVM_JIT_REGISTER_ROUTE : FVM_JIT_CONDITIONAL;
            gate.target = returns ? FVM_JIT_EXIT_LABEL : labels[gates[i].exit];
            gate.register_pc = static_cast<unsigned int>(gates[i].exit);
            if (gates[i].resumes)
            {
                const FVM_JitCode &child = *code.blocks[gates[i].child].code;
                const unsigned char *targets = child.source.end() - gates[i].resumes * sizeof(unsigned int);
                for (size_t resume = 0; resume < gates[i].resumes; ++resume)
                {
                    unsigned int target;
                    std::memcpy(&target, targets + resume * sizeof(target), sizeof(target));
                    FVM_JitAction &route = code.actions[index];
                    route.offset = index++;
                    route.branch = FVM_JIT_REGISTER_ROUTE;
                    route.target = labels[target];
                    route.register_pc = target;
                }
            }
        }
        while (direct < sites.size() && sites[direct].first == i)
        {
            emit_direct_site(sites[direct++], code, labels, index);
        }
#endif
        FVM_JitAction &action = code.actions[index];
        action.offset = index;
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
        if (scope_entry && i == 0)
        {
            action.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_scope>, 0));
            action.branch = FVM_JIT_REGISTER_ROUTE;
            action.target = labels[2];
            action.register_pc = 2;
            continue;
        }
#endif
        action.calls.push_back(FVM_JitCall(instruction_handler(ins.opcode), static_cast<unsigned int>(i)));
        if (is_relative_branch(ins.opcode))
        {
            action.branch = ins.opcode == Jump ? FVM_JIT_JUMP : FVM_JIT_CONDITIONAL;
            action.target = labels[ins.index];
        }
        else if (ins.opcode == ReturnVoid || ins.opcode == ReturnValue || ins.opcode == Throw ||
                 ins.opcode == LookUpSwitch)
        {
            action.branch = FVM_JIT_EXIT;
        }
    }
    return FVM_OK;
}


/* EN: Cache code for one method. A null result allows fallback before execution.
 * RU: Кэшировать код метода. Пустой результат разрешает интерпретацию до начала исполнения. */
FVM_Result select_native(FVM_AVM2Movie &movie, Method &method, const Instruction *operations, FVM_Context *context,
                         bool registers, FVM_JitCode *&out)
{
    FVM_ExecutionStats &stats = context->execution_mode.stats;
    FVM_JitCode *&cached = registers ? method.register_native : method.native;
    bool &attempted = registers ? method.register_jit_attempted : method.jit_attempted;
    out = cached;
    if (attempted)
    {
        ++stats.cache_hits;
        return FVM_OK;
    }
    if (!fvm_jit_available() || method.length > FVM_JIT_MAX_ACTIONS || movie.native_bytes >= FVM_JIT_CACHE_BYTES)
    {
        attempted = true;
        return FVM_OK;
    }
    FVM_JitCode *code = 0;
    FVM_Result result;
    try
    {
        code = new FVM_JitCode;
        result = lower_native(movie, method, operations, *code, registers,
            context->gc_background.input || context->gc_background.wake);
        if (result == FVM_OK)
        {
            result = fvm_jit_emit(*code);
        }
    }
    catch (const std::bad_alloc &)
    {
        delete code;
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        delete code;
        return FVM_ERROR;
    }
    const size_t retained = result == FVM_OK ? fvm_jit_retained_bytes(code) : 0;
    if (result == FVM_OK && retained <= FVM_JIT_MAX_CODE_BYTES && retained <= FVM_JIT_CACHE_BYTES - movie.native_bytes)
    {
        fvm_detail::vector<FVM_JitAction> empty;
        code->actions.swap(empty);
        out = cached = code;
        movie.native_bytes += retained;
        ++stats.compiled_bodies;
    }
    else
    {
        delete code;
    }
    attempted = result != FVM_OUT_OF_MEMORY;
    return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
}


/* [GC:] EN: Execute or resume a single rooted invocation using its selected engine.
 * RU: Выполнить или продолжить один кадр с корнями в выбранном режиме. */
FVM_Result run_body(Invocation &state, EntryPoint entry, FVM_Value &out, bool stack_resume)
{
    FVM_ExecutionStats &stats = state.context->execution_mode.stats;
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
    if (stack_resume)
    {
        const FVM_Result resumed = resume_register_stack(state);
        if (resumed != FVM_OK)
        {
            if (state.diagnostic)
            {
                fvm_crash_failure(state.context, resumed);
            }
            return resumed;
        }
    }
#else
    (void)stack_resume;
#endif
    if (!entry)
    {
        ++stats.interpreter_entries;
    }
    while (!state.returned)
    {
        const size_t pc = state.next;
        FVM_Result result;
        if (entry)
        {
            ++stats.native_entries;
            result = entry(&state);
        }
        else
        {
            result = instruction_handler(state.operations[pc].opcode)(&state, static_cast<unsigned int>(pc));
        }
        if (result == FVM_EXCEPTION)
        {
            result = state.activation.handle_exception(state);
        }
        if (result != FVM_OK)
        {
            if (state.diagnostic)
            {
                fvm_crash_failure(state.context, result);
            }
            return result;
        }
    }
    out = state.result;
    return FVM_OK;
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::run(FVM_Value &out, unsigned int argc, const FVM_Value *argv, const InlineContinuation *resume)
{
    FVM_Context *context = script_.context;
    const Instruction *operations = script_.movie.instructions.begin() + method_.first;
    Invocation state(*this, context, operations);
    const InlineContinuation *const child = resume ? resume->child : 0;
    if (resume)
    {
        state.next = resume->pc;
        state.steps = resume->steps;
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
        if (child)
        {
            /* [GC:] EN: Keep this caller and its operand stack rooted while
             * the inner frame reaches its checkpoint and completes.
             * RU: Удерживать вызывающий кадр и его стек, пока вложенный
             * кадр проходит контрольную точку и завершает исполнение. */
            FVM_Value value;
            const Method &callee = script_.movie.methods[child->method];
            const FVM_Result status = invoke(script_, child->method, child->locals[0], callee.parameter_count,
                child->locals + 1, available_, depth_ + 1, value, 0, 0, child);
            if (status != FVM_OK)
            {
                return status;
            }
            if (!child->discard)
            {
                stack_.push_back(value);
            }
        }
        else
        {
            const FVM_Result checkpoint = register_slice_checkpoint(state, state.next, 0);
            if (checkpoint != FVM_OK)
            {
                return checkpoint;
            }
        }
#endif
    }
    FVM_ExecutionStats &stats = context->execution_mode.stats;
    EntryPoint entry = 0;
    if ((!resume || (resume->at_header && !resume->operand_count)) &&
        fvm_execution_effective_mode(context) == FVM_EXECUTION_JIT)
    {
        bool registers = false;
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
        registers = context->execution_mode.mode != FVM_EXECUTION_LEGACY_JIT;
#endif
        FVM_Result selected = FVM_OK;
        if (!resume || registers)
        {
            selected = select_native(script_.movie, method_, operations, context, registers, state.code);
        }
        if (selected == FVM_OK && registers && !state.code && !resume)
        {
            selected = select_native(script_.movie, method_, operations, context, false, state.code);
        }
        if (selected != FVM_OK)
        {
            return selected;
        }
        if (state.code)
        {
            std::memcpy(&entry, &state.code->memory, sizeof(entry));
        }
        else
        {
            ++stats.fallbacks;
        }
    }
    const bool stack_resume = resume && resume->at_header && resume->operand_count;
    if (!DebugFrame::enabled(context))
    {
        return run_body(state, entry, out, stack_resume);
    }
    DebugFrame diagnostic(context, script_.movie, method_, locals_.begin(), argc, argv, state.code);
    state.diagnostic = diagnostic.active() ? &diagnostic : 0;
    return run_body(state, entry, out, stack_resume);
}
}
