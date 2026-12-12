/* Copyright (c) 2026 bhgv
 * EN: Lower verified AVM2 methods through the common native call-plan backend.
 * RU: Преобразовать проверенные методы AVM2 через общий нативный генератор.
 */
#include "handlers.hpp"
#include "debug_frame.hpp"
#include "../jit/mode_internal.hpp"
#include <cstring>
#include <new>


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_AVM2Movie::~FVM_AVM2Movie()
{
    for (size_t i = 0; i < methods.size(); ++i)
    {
        delete methods[i].native;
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


/* EN: Lower a verified method and its resume entries through the shared call-plan backend.
 * RU: Перенести проверенный метод и точки продолжения в общий нативный генератор. */
FVM_Result lower_native(const FVM_AVM2Movie &movie, const Method &method,
                         const Instruction *operations, FVM_JitCode &code)
{
    fvm_detail::vector<unsigned char> resume(method.length);
    for (size_t i = method.handlers; i < method.handlers + method.handler_count; ++i)
    {
        resume[movie.handlers[i].target] = 1;
    }
    for (size_t i = 0; i < method.length; ++i)
    {
        const Instruction &ins = operations[i];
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
    if (prefix > FVM_JIT_MAX_ACTIONS - method.length)
    {
        return FVM_UNSUPPORTED;
    }
    code.actions.resize(prefix + method.length);
    size_t next = 0;
    for (size_t i = 1; i < resume.size(); ++i)
    {
        if (resume[i])
        {
            FVM_JitAction &action = code.actions[next];
            action.offset = next++;
            action.calls.push_back(FVM_JitCall(fvm_abc_resume, static_cast<unsigned int>(i)));
            action.branch = FVM_JIT_CONDITIONAL;
            action.target = prefix + i;
        }
    }
    for (size_t i = 0; i < method.length; ++i)
    {
        const Instruction &ins = operations[i];
        FVM_JitAction &action = code.actions[prefix + i];
        action.offset = prefix + i;
        action.calls.push_back(FVM_JitCall(instruction_handler(ins.opcode), static_cast<unsigned int>(i)));
        if (is_relative_branch(ins.opcode))
        {
            action.branch = ins.opcode == Jump ? FVM_JIT_JUMP : FVM_JIT_CONDITIONAL;
            action.target = prefix + ins.index;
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
FVM_Result select_native(FVM_AVM2Movie &movie, Method &method, const Instruction *operations, FVM_Context *context)
{
    FVM_ExecutionStats &stats = context->execution_mode.stats;
    if (method.jit_attempted)
    {
        ++stats.cache_hits;
        return FVM_OK;
    }
    if (!fvm_jit_available() || movie.native_methods >= FVM_JIT_CACHE_ENTRIES ||
        method.length > FVM_JIT_MAX_ACTIONS || movie.native_bytes >= FVM_JIT_CACHE_BYTES)
    {
        method.jit_attempted = true;
        return FVM_OK;
    }
    FVM_JitCode *code = 0;
    FVM_Result result;
    try
    {
        code = new FVM_JitCode;
        result = lower_native(movie, method, operations, *code);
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
    if (result == FVM_OK && code->bytes <= FVM_JIT_CACHE_BYTES - movie.native_bytes)
    {
        fvm_detail::vector<FVM_JitAction> empty;
        code->actions.swap(empty);
        method.native = code;
        movie.native_bytes += code->bytes;
        ++movie.native_methods;
        ++stats.compiled_bodies;
    }
    else
    {
        delete code;
    }
    method.jit_attempted = result != FVM_OUT_OF_MEMORY;
    return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
}


/* [GC:] EN: Execute or resume a single rooted invocation using its selected engine.
 * RU: Выполнить или продолжить один кадр с корнями в выбранном режиме. */
FVM_Result run_body(Invocation &state, EntryPoint entry, FVM_Value &out)
{
    FVM_ExecutionStats &stats = state.context->execution_mode.stats;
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
FVM_Result Activation::run(FVM_Value &out, unsigned int argc, const FVM_Value *argv)
{
    FVM_Context *context = script_.context;
    const Instruction *operations = script_.movie.instructions.begin() + method_.first;
    Invocation state(*this, context, operations);
    FVM_ExecutionStats &stats = context->execution_mode.stats;
    EntryPoint entry = 0;
    if (fvm_execution_effective_mode(context) == FVM_EXECUTION_JIT)
    {
        const FVM_Result selected = select_native(script_.movie, method_, operations, context);
        if (selected != FVM_OK)
        {
            return selected;
        }
        if (method_.native)
        {
            std::memcpy(&entry, &method_.native->memory, sizeof(entry));
        }
        else
        {
            ++stats.fallbacks;
        }
    }
    if (!DebugFrame::enabled(context))
    {
        return run_body(state, entry, out);
    }
    DebugFrame diagnostic(context, script_.movie, method_, locals_.begin(), argc, argv, entry ? method_.native : 0);
    state.diagnostic = diagnostic.active() ? &diagnostic : 0;
    return run_body(state, entry, out);
}
}
