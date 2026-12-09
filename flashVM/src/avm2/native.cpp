/* Copyright (c) 2026 bhgv
 * EN: Lower verified AVM2 methods through the common native call-plan backend.
 * RU: Преобразовать проверенные методы AVM2 через общий нативный генератор.
 */
#include "handlers.hpp"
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


/* EN/RU: See handlers.hpp. / См. handlers.hpp. */
FVM_Result lower_native(const Instruction *operations, size_t count, FVM_JitCode &code)
{
    if (!count || count > FVM_JIT_MAX_ACTIONS)
    {
        return FVM_UNSUPPORTED;
    }
    code.actions.resize(count);
    for (size_t i = 0; i < count; ++i)
    {
        const Instruction &ins = operations[i];
        FVM_JitAction &action = code.actions[i];
        action.offset = i;
        action.calls.push_back(FVM_JitCall(instruction_handler(ins.opcode), (unsigned int)i));
        switch (ins.opcode)
        {
        case Jump:
            action.branch = FVM_JIT_JUMP;
            action.target = ins.index;
            break;
        case IfTrue:
        case IfFalse:
            action.branch = FVM_JIT_CONDITIONAL;
            action.target = ins.index;
            break;
        case ReturnVoid:
        case ReturnValue:
        case Throw:
            action.branch = FVM_JIT_EXIT;
            break;
        default:
            break;
        }
    }
    return FVM_OK;
}

namespace
{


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
        result = lower_native(operations, method.length, *code);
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
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::run(FVM_Value &out)
{
    FVM_Context *context = script_.context;
    const Instruction *operations = script_.movie.instructions.begin() + method_.first;
    Invocation state(*this, context, operations);
    FVM_ExecutionStats &stats = context->execution_mode.stats;
    if (fvm_execution_effective_mode(context) == FVM_EXECUTION_JIT)
    {
        const FVM_Result selected = select_native(script_.movie, method_, operations, context);
        if (selected != FVM_OK)
        {
            return selected;
        }
        if (method_.native)
        {
            typedef FVM_Result (*EntryPoint)(FVM_JitInvocation *);
            EntryPoint entry;
            std::memcpy(&entry, &method_.native->memory, sizeof(entry));
            ++stats.native_entries;
            const FVM_Result result = entry(&state);
            if (result == FVM_OK)
            {
                out = state.result;
            }
            return result;
        }
        ++stats.fallbacks;
    }
    ++stats.interpreter_entries;
    while (!state.returned)
    {
        const size_t pc = state.next;
        const FVM_Result result = instruction_handler(operations[pc].opcode)(&state, (unsigned int)pc);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    out = state.result;
    return FVM_OK;
}
}
