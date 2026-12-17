/* Copyright (c) 2026 bhgv
 * [GC:] EN: Connect Player 9 diagnostic controls to the owner debugger and entry trace.
 * RU: Связать диагностику Player 9 с отладчиком и трассой входов владельца.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "timer.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/sampler_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/array_generic.hpp"
#include "flashvm/debug.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char TraceListener[] = "__avm2_trace_listener"; /* Context-global, traced Function root. */
const char ImeEnabled[] = "_avm2IMEEnabled"; /* Requested IME state even if the host lacks a converter. */
const char ImeConstructOK[] = "_avm2IMEConstructOK"; /* Internal IME construction preference. */


#include "library_accessibility.inc"


/* EN: Prevent recursive trace delivery while a listener or its callees execute.
 * RU: Исключить рекурсивную доставку трассы из обработчика и его вызовов. */
class TraceGuard
{
    FVM_Context &context_; /* Owner of the trace callback. */

  public:

    /* EN: Mark entry into the listener. / RU: Отметить начало вызова обработчика. */
    explicit TraceGuard(FVM_Context &context) : context_(context) { context_.avm2_trace_active = true; }

    /* EN: Restore delivery on all exits. / RU: Восстановить доставку при любом выходе. */
    ~TraceGuard() { context_.avm2_trace_active = false; }
};


/* EN: Return the stable Player 9 Trace constants.
 * RU: Вернуть константы Trace из Player 9. */
FVM_Result trace_constant(const FVM_Value &name, FVM_Value &out)
{
    const char *const keys[] = {"OFF", "METHODS", "METHODS_WITH_ARGS", "METHODS_AND_LINES",
        "METHODS_AND_LINES_WITH_ARGS", "FILE", "LISTENER"};
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        if (core_name(name, keys[i]))
        {
            out = number(i >= 5 ? i - 4 : i);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}
}


/* [GC:] EN: Deliver a method entry to the optional owner-local listener.
 * RU: Доставить вход в метод необязательному обработчику владельца. */
FVM_Result trace_service_entry(Script &script, const Method &method, size_t available, unsigned int depth)
{
    FVM_Context *context = script.context;
    FVM_Object *listener = 0;
    if (context->avm2_trace_level == 0 || context->avm2_trace_active ||
        private_object(context->global, TraceListener, listener) != FVM_OK || !listener)
    {
        return FVM_OK;
    }
    const Instruction &first = script.movie.instructions[method.first];
    const SourceLocation *position = first.source ? &script.movie.source_locations[first.source - 1] : 0;
    FVM_Value args[4];
    fvm_value_string(&args[0], "");
    fvm_value_string(&args[2], "<anonymous>");
    fvm_value_string(&args[3], "");
    args[1] = number(position ? position->line : 0);
    if (position)
    {
        args[0] = position->file;
    }
    if (method.name.type == FVM_VALUE_STRING && fvm_value_string_size(&method.name))
    {
        args[2] = method.name;
    }
    FVM_ObjectRootScope root(context, listener);
    TraceGuard guard(*context);
    FVM_Value ignored;
    return invoke_function(context, listener, object(0), 4, args, available, depth, script.work, ignored);
}


/* EN: Read diagnostic state from its native owner, or the instance's sealed field.
 * RU: Прочитать нативное состояние диагностики или закрытое поле экземпляра. */
FVM_Result read_diagnostic(FVM_Context *context, const FVM_Value &receiver, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeTraceClass)
    {
        return trace_constant(name, out);
    }
    if (id == NativeIME)
    {
        if (core_name(name, "enabled"))
        {
            FVM_Value enabled;
            fvm_value_undefined(&enabled);
            field(context->global, ImeEnabled, enabled);
            fvm_value_boolean(&out, enabled.type == FVM_VALUE_BOOLEAN && enabled.boolean);
            return FVM_OK;
        }
        if (core_name(name, "constructOK"))
        {
            fvm_value_undefined(&out);
            field(context->global, ImeConstructOK, out);
            return FVM_OK;
        }
        if (core_name(name, "conversionMode"))
        {
            return fvm_value_string(&out, "UNKNOWN");
        }
    }
    if (id == NativeAccessibilityImplementation)
    {
        if (core_name(name, "errno") || core_name(name, "stub"))
        {
            out = load_slot(receiver.object, core_name(name, "errno") ? LibraryFirst : LibrarySecond);
            return FVM_OK;
        }
    }
    if (id == NativeSetIntervalTimer && core_name(name, "id"))
    {
        out = load_slot(receiver.object, LibraryFirst);
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN: Assign state to a diagnostic instance or reject unavailable IME changes.
 * RU: Записать состояние экземпляра диагностики или отклонить недоступное изменение IME. */
FVM_Result write_diagnostic(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
                           const FVM_Value &name, const FVM_Value &value)
{
    if (id == NativeAccessibilityImplementation && (core_name(name, "errno") || core_name(name, "stub")))
    {
        const bool error = core_name(name, "errno");
        FVM_Value converted = value;
        const FVM_Result result = coerce(context, converted, error ? UIntType : BooleanType);
        if (result == FVM_OK)
        {
            receiver.object->indexed[error ? LibraryFirst : LibrarySecond] = converted;
        }
        return result;
    }
    if (id == NativeIME && (core_name(name, "enabled") || core_name(name, "constructOK")))
    {
        FVM_Value active = value;
        const FVM_Result result = coerce(context, active, BooleanType);
        if (result == FVM_OK)
        {
            context->global->properties[core_name(name, "enabled") ? ImeEnabled : ImeConstructOK] = active;
        }
        return result;
    }
    if (id == NativeIME && core_name(name, "conversionMode"))
    {
        if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
        {
            return raise_error(context, NativeTypeError, "IME conversion mode is null", 2007);
        }
        return raise_error(context, NativeError, "IME input is unavailable in this owner", 2063);
    }
    return FVM_NOT_FOUND;
}


/* EN: Recognize diagnostic and internal timer methods. / RU: Распознать методы диагностики и таймера. */
size_t diagnostic_arity(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeIME && (core_name(name, "doConversion") || core_name(name, "setCompositionString")))
    {
        return core_name(name, "doConversion") ? 0 : 1;
    }
    if (id == NativeAccessibilityImplementation)
    {
        const AccessibilityMethod *method = accessibility_method(name);
        return method ? method->arity : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeTraceClass)
    {
        if (core_name(name, "getListener"))
        {
            return 0;
        }
        if (core_name(name, "getLevel") || core_name(name, "setListener") || core_name(name, "setLevel"))
        {
            return 1;
        }
    }
    if (id == NativeSetIntervalTimer && core_name(name, "clearInterval"))
    {
        return 1;
    }
    return FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Create a timer facade or a base accessibility implementation.
 * RU: Создать представление таймера или базовую реализацию доступности. */
FVM_Result ServiceOperation::construct_diagnostic(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    if ((id == NativeAccessibilityImplementation && !count) || (id == NativeSetIntervalTimer && count == 4))
    {
        FVM_Result result = new_library_value(context, id, out);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object &value = *out.object;
        FVM_ObjectRootScope root(context, &value);
        if (id == NativeAccessibilityImplementation)
        {
            value.indexed[LibraryFirst] = number(0);
            fvm_value_boolean(&value.indexed[LibrarySecond], 0);
            return FVM_OK;
        }
        FVM_Value repeat = args[2];
        result = coerce(context, repeat, BooleanType);
        if (result != FVM_OK || args[3].type != FVM_VALUE_OBJECT || args[3].object->resource_kind != FVM_RESOURCE_ARRAY)
        {
            return raise_error(context, NativeTypeError, "Timer arguments must be an Array", FVM_AVM2_COERCION_ERROR);
        }
        long length = 0;
        result = fvm_array_legacy_length(context, args[3].object, &length);
        if (result != FVM_OK || length < 0 || length > 255)
        {
            return result == FVM_OK ? FVM_UNSUPPORTED : result;
        }
        fvm_detail::vector<FVM_Value> actual;
        FVM_ValueVectorRootScope arguments(context, actual);
        actual.push_back(args[0]);
        actual.push_back(args[1]);
        for (long index = 0; index < length; ++index)
        {
            actual.push_back(load_slot(args[3].object, static_cast<unsigned long>(index)));
        }
        return TimerOperation(frame_).utility(repeat.boolean ? NativeSetInterval : NativeSetTimeout,
                                               actual.size(), actual.begin(), value.indexed[LibraryFirst]);
    }
    return raise_error(context, NativeArgumentError, "Diagnostic class cannot be constructed",
        FVM_AVM2_NONCONSTRUCTIBLE_CLASS_ERROR);
}


/* [GC:] EN: Route context diagnostics through a traced listener and the existing timer state.
 * RU: Вызвать диагностику через удерживаемый обработчик и состояние существующего таймера. */
FVM_Result ServiceOperation::call_diagnostic(GlobalNative id, const FVM_Value &name, size_t count,
                                            const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (id == NativeIME)
    {
        const size_t arity = diagnostic_arity(id, name);
        if (arity == FVM_AVM2_NO_METHOD)
        {
            return FVM_NOT_FOUND;
        }
        if (count != arity)
        {
            return raise_error(context, NativeArgumentError, "Invalid IME arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        return raise_error(context, NativeError, "IME input is unavailable in this owner", 2063);
    }
    if (id == NativeAccessibilityImplementation)
    {
        return call_accessibility(context, name, count, args, out);
    }
    if (id == NativeSetIntervalTimer && core_name(name, "clearInterval"))
    {
        return TimerOperation(frame_).utility(NativeClearInterval, count, args, out);
    }
    if (id != NativeTraceClass)
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_undefined(&out);
    if (core_name(name, "getListener") && !count)
    {
        FVM_Object *listener = 0;
        private_object(context->global, TraceListener, listener);
        out = object(listener);
        return FVM_OK;
    }
    if (core_name(name, "setListener") && count == 1)
    {
        FVM_Value listener = args[0];
        const FVM_Result result = frame_.coerce_operand(listener, FunctionType, FVM_AVM2_NO_CLASS);
        if (result == FVM_OK)
        {
            context->global->properties[TraceListener] = listener;
        }
        return result;
    }
    const bool set = core_name(name, "setLevel");
    if ((!set && !core_name(name, "getLevel")) || count > (set ? 2U : 1U) || (set && !count))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Value target = count > (set ? 1U : 0U) ? args[set ? 1 : 0] : number(2);
    FVM_Result result = coerce(context, target, IntType);
    if (result != FVM_OK)
    {
        return result;
    }
    if (target.number != 2)
    {
        if (!set)
        {
            out = number(0);
            return FVM_OK;
        }
        return FVM_UNSUPPORTED;
    }
    if (!set)
    {
        out = number(context->avm2_trace_level);
        return FVM_OK;
    }
    FVM_Value level = args[0];
    result = coerce(context, level, IntType);
    if (result == FVM_OK && (level.number == 0 || level.number == 1))
    {
        context->avm2_trace_level = static_cast<unsigned int>(level.number);
        return FVM_OK;
    }
    return result == FVM_OK ? FVM_UNSUPPORTED : result;
}
}
