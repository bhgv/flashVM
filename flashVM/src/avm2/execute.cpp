/* Copyright (c) 2026 bhgv
 * EN: Execute verified ABC activations with shared FlashVM values and work accounting.
 * RU: Исполнять проверенные активации ABC с общими значениями и бюджетом FlashVM.
 */
#include "library_values.hpp"
#include "library_services.hpp"
#include "../core/sampler_state.hpp"
#include "handlers.hpp"
#include "with_scope.hpp"
#include "abc_ids.h"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "movie_security.hpp"
#include "scalar_classes.hpp"
#include "vector_value.hpp"
#include "xml_value.hpp"
#include "flashvm/exception.h"
#include "../avm1/encoding_constants.h"
#include "../core/worker_context.h"
#include "../gc/background/interactive.h"

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
Activation::Activation(Script &script, Method &method, const FVM_Value *outer, size_t outer_count,
                       size_t available, unsigned int depth)
    : script_(script), method_(method), outer_(outer), outer_count_(outer_count), available_(available), depth_(depth), initial_receiver_(0), locals_(method.locals),
      local_roots_(script.context, locals_), operand_roots_(script.context, stack_.values()), scope_roots_(script.context, scopes_),
      enum_roots_(script.context, enumeration_roots_)
{
    stack_.track_losses(&script.context->gc_background.loss_debt);
    stack_.reserve(method.stack);
    scopes_.reserve(method.scopes);
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
Activation::~Activation()
{
    stack_.release_roots();
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
void Activation::store_local(size_t index, const FVM_Value &value)
{
    fvm_gc_note_loss(script_.context->gc_background.loss_debt, locals_[index], &value);
    fvm_gc_store_ref(local_references_, index, locals_[index], value);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::stack(const Instruction &ins)
{
    FVM_Value value;
    switch (ins.opcode)
    {
    case Nop:
    case Label:
    case CoerceAny:
        break;
    case PopScope:
        if (!with_scopes_.empty() && with_scopes_.back() == scopes_.size())
        {
            with_scopes_.pop_back();
        }
        fvm_gc_note_loss(script_.context->gc_background.loss_debt, scopes_.back(), 0);
        scopes_.pop_back();
        {
            const FVM_GCReferences empty = {0, 0, 0};
            scope_references_.store(scopes_.size(), empty);
        }
        break;
    case PushWith:
    case PushScope:
    {
        const FVM_Value &receiver = stack_.back();
        const bool dynamic_scope = ins.opcode == PushWith;
        if (receiver.type == FVM_VALUE_NULL || receiver.type == FVM_VALUE_UNDEFINED)
        {
            return raise_error(script_.context, NativeTypeError,
                dynamic_scope ? "Invalid with receiver" : "Invalid scope receiver",
                receiver.type == FVM_VALUE_NULL ? FVM_AVM2_NULL_PROPERTY_ERROR : FVM_AVM2_UNDEFINED_PROPERTY_ERROR);
        }
        if (dynamic_scope)
        {
            if (with_scopes_.size() >= available_ / sizeof(size_t))
            {
                return FVM_OUT_OF_MEMORY;
            }
            with_scopes_.push_back(scopes_.size() + 1);
        }
        scopes_.push_back(receiver);
        scope_references_.store(scopes_.size() - 1, fvm_gc_references(receiver));
        stack_.pop_back();
        break;
    }
    case Pop:
        stack_.pop_back();
        break;
    case Dup:
        stack_.push_back(stack_.back());
        break;
    case Swap:
        value = stack_.back();
        stack_.set_back(stack_[stack_.size() - 2]);
        stack_.set(stack_.size() - 2, value);
        break;
    case PushNull:
        default_value(ObjectType, value);
        stack_.push_back(value);
        break;
    case PushUndefined:
    case PushByte:
    case PushShort:
    case PushString:
    case PushInt:
    case PushUInt:
    case PushDouble:
        stack_.push_back(ins.literal);
        break;
    case PushTrue:
    case PushFalse:
        fvm_value_boolean(&value, ins.opcode == PushTrue);
        stack_.push_back(value);
        break;
    case PushNaN:
        default_value(NumberType, value);
        stack_.push_back(value);
        break;
    case TypeOf:
    {
        const FVM_Result result = fvm_value_string(&value,
            xml_value(script_.context, stack_.back()) ? "xml" : value_type_name(stack_.back()));
        if (result == FVM_OK)
        {
            stack_.set_back(value);
        }
        return result;
    }
    case CheckFilter:
        return xml_value(script_.context, stack_.back()) ? FVM_OK :
            raise_error(script_.context, NativeTypeError, "E4X filter requires XML or XMLList", FVM_AVM2_XML_FILTER_TYPE_ERROR);
    case EscapeXmlElement:
    case EscapeXmlAttribute:
    {
        const FVM_Result result = XmlOperation(*this).escape(stack_.back(), ins.opcode == EscapeXmlAttribute, value);
        if (result == FVM_OK)
        {
            stack_.set_back(value);
        }
        return result;
    }
    case GetLocal:
        stack_.push_back(locals_[ins.index]);
        break;
    case Kill:
        fvm_value_undefined(&value);
        store_local(ins.index, value);
        break;
    case GetScopeObject:
        stack_.push_back(scopes_[ins.index]);
        break;
    case GetGlobalScope:
        stack_.push_back(outer_ ? scope_receiver_value(outer_[0]) : scopes_[0]);
        break;
    case NewFunction:
        return new_function(ins);
    case NewActivation:
        return new_activation();
    case NewCatch:
        return new_catch(ins.index);
    case NewObject:
    case NewArray:
        return data_literal(ins);
    case Dxns:
    case DxnsLate:
    case PushNamespace:
        return xml_namespace_instruction(ins);
    case GetQualifiedLate:
    case SetQualifiedLate:
    case DeleteQualifiedLate:
    case DescendantsLate:
    case CallQualifiedLate:
    case CallQualifiedLateVoid:
    case ConstructQualifiedLate:
    case FindQualifiedLate:
    case FindQualifiedStrictLate:
    case GetSuperLate:
    case SetSuperLate:
    case CallSuperLate:
    case CallSuperLateVoid:
        return qualified_property(ins);
    case GetPublicLate:
    case SetPublicLate:
    case DeletePublicLate:
        return late_property(ins);
    case In:
        return contains_property();
    case HasNext:
    case HasNext2:
    case NextName:
    case NextValue:
        return enumerate(ins);
    case GetOuterScope:
    {
        size_t index = ins.index;
        /* EN: A class's implicit script global and its first pushscope can
         * share a position in ABC's outer indices. Keep the recorded capture
         * layout for compiler-generated closures.
         * RU: Неявный глобальный объект и первый pushscope могут иметь общий
         * индекс внешней области класса в ABC. Сохранить записанные позиции
         * захватов замыканий компилятора. */
        if (index && method_.klass != FVM_AVM2_NO_CLASS && outer_count_ > 1 &&
            script_.owns(outer_[0]) && script_.owns(outer_[1]))
        {
            ++index;
        }
        if (index >= outer_count_)
        {
            return FVM_INVALID_ARGUMENT;
        }
        stack_.push_back(scope_at(index));
        break;
    }
    case SetLocal:
        store_local(ins.index, stack_.back());
        stack_.pop_back();
        break;
    default:
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::checkpoint(bool poll, const void *frame)
{
    FVM_Result result = script_.work.step();
    if (result == FVM_OK && poll && script_.context->worker)
    {
        result = fvm_worker_checkpoint(script_.context, script_.context->worker);
    }
    return result == FVM_OK && poll ? fvm_gc_background_activation(script_.context, frame) : result;
}


#include "execute_conversion.inc"


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::control(const Instruction &ins, Invocation &state)
{
    switch (ins.opcode)
    {
    case Jump:
        state.next = ins.index;
        return FVM_OK;
    case LookUpSwitch:
        return select_case(ins, state);
    case ReturnVoid:
    case ReturnValue:
    {
        /* EN: Coerce the rooted operand, or undefined for a bare return. A failed
         * conversion raises the exception while this instruction is still in scope.
         * RU: Привести удерживаемый операнд либо undefined при возврате без значения.
         * Ошибка преобразования возникает в области текущей команды. */
        const bool bare = ins.opcode == ReturnVoid;
        FVM_Value value;
        if (bare)
        {
            fvm_value_undefined(&value);
        }
        else
        {
            value = stack_.back();
        }
        const FVM_Result result = coerce_operand(value, method_.result, method_.result_class);
        if (result == FVM_OK)
        {
            if (!bare)
            {
                stack_.set_back(value);
            }
            state.result = value;
            state.returned = true;
        }
        return result == FVM_ERROR ? raise_error(script_.context, NativeTypeError,
            "Incompatible value for return type", FVM_AVM2_COERCION_ERROR) : result;
    }
    case Throw:
        return fvm_exception_raise(script_.context, &stack_.back());
    default:
        return conditional(ins, state);
    }
}


namespace
{


/* EN: Read a newfunction signature's argument policy from the borrowed movie.
 * Zero-parameter closures ignore surplus arguments. Untyped closures without
 * defaults also accept missing arguments, which start as undefined.
 * RU: Прочитать правила передачи аргументов newfunction из заимствованного фильма.
 * Замыкания без параметров пропускают лишние аргументы. Нетипизированные
 * замыкания без умолчаний также принимают пропуски со значением undefined. */
bool unchecked_function_arity(const FVM_AVM2Movie &movie, const Method &method)
{
    if (method.enclosing == FVM_AVM2_NO_METHOD)
    {
        return false;
    }
    if (!method.parameter_count)
    {
        return true;
    }
    if (method.result != AnyType || method.required != method.parameter_count)
    {
        return false;
    }
    for (size_t i = 0; i < method.parameter_count; ++i)
    {
        if (movie.parameters[method.parameters + i].type != AnyType)
        {
            return false;
        }
    }
    return true;
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::invoke(Script &script, size_t index, const FVM_Value &receiver, size_t count,
                             const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out,
                             const FVM_Value *outer, FVM_Object *active)
{
    if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH || receiver.type == FVM_VALUE_NULL ||
        receiver.type == FVM_VALUE_UNDEFINED)
    {
        return FVM_ERROR;
    }
    Method &method = script.movie.methods[index];
    size_t outer_count = method.outer;
    fvm_detail::vector<FVM_Value> alternate;
    if (method.klass != FVM_AVM2_NO_CLASS)
    {
        // EN: Flex can overstate the initial scope depth of methods with an activation.
        // RU: Flex может завышать начальную глубину области в методах с активацией.
        size_t captured = script.movie.classes[method.klass].scope.size();
        if (!outer)
        {
            outer = class_method_scope(script.movie, index, receiver, alternate, captured);
        }
        if (!captured)
        {
            return FVM_ERROR;
        }
        if (outer_count > captured)
        {
            outer_count = captured;
        }
    }
    const bool wrong_count = count < method.required ||
        (!method.rest && !method.arguments_object && count > method.parameter_count);
    if (wrong_count && !unchecked_function_arity(script.movie, method))
    {
        return raise_error(script.context, NativeArgumentError, "Argument count mismatch", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (method.outer_required > outer_count || (!outer && outer_count > 1))
    {
        return FVM_ERROR;
    }
    const size_t slots = method.locals + method.stack + method.scopes;
    if (script.movie.state_bytes > available || sizeof(Activation) > available - script.movie.state_bytes ||
        slots > (available - script.movie.state_bytes - sizeof(Activation)) / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    available -= sizeof(Activation) + slots * sizeof(FVM_Value);
    const FVM_Value *enclosing = outer_count ? (outer ? outer : &script.global()) : 0;
    MovieSecurityScope security(*script.context, script.movie.resource);
    Activation activation(script, method, enclosing, outer_count, available, depth);
    if (active && active->resource_result_valid && active->resource_result.type == FVM_VALUE_STRING)
    {
        activation.default_xml_uri_ = fvm_detail::string(active->resource_result.string,
            fvm_value_string_size(&active->resource_result));
    }
    activation.initial_receiver_ = receiver.type == FVM_VALUE_OBJECT ? receiver.object : 0;
    activation.store_local(0, receiver);
    for (size_t i = 0; i < method.parameter_count; ++i)
    {
        const Parameter &parameter = script.movie.parameters[method.parameters + i];
        FVM_Value &local = activation.locals_[i + 1];
        local = i < count ? args[i] : parameter.initial;
        FVM_Result result = i >= count && parameter.namespace_initial ? namespace_constant(script.context, local) : FVM_OK;
        if (result == FVM_OK)
        {
            result = activation.coerce_operand(local, parameter.type, parameter.klass);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        activation.local_references_.store(i + 1, fvm_gc_references(local));
    }
    if (method.arguments_object)
    {
        const FVM_Result result = activation.make_arguments(count, args, active);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else if (method.rest)
    {
        const size_t extra = count > method.parameter_count ? count - method.parameter_count : 0;
        const size_t slot = 1 + method.parameter_count;
        const FVM_Result result = activation.copy_arguments(extra, extra ? args + method.parameter_count : 0,
            activation.locals_[slot]);
        if (result != FVM_OK)
        {
            return result;
        }
        activation.local_references_.store(slot, fvm_gc_references(activation.locals_[slot]));
    }
    activation.local_roots_.publish(activation.local_references_);
    activation.operand_roots_.publish(activation.stack_.references());
    activation.scope_roots_.publish(activation.scope_references_);
    if (fvm_sampler_active(*script.context) && method.invocations != static_cast<unsigned long>(-1))
    {
        ++method.invocations;
    }
    if (script.context->avm2_trace_level)
    {
        const FVM_Result result = trace_service_entry(script, method, available, depth + 1);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_SamplerFrame sampled(script.context, method.name);
    return activation.run(out, static_cast<unsigned int>(count), args);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call(const Instruction &ins)
{
    const bool late = ins.opcode == CallPublicLate || ins.opcode == CallPublicLateVoid;
    const size_t receiver_at = stack_.size() - ins.arguments - 1 - static_cast<size_t>(late);
    const size_t first = ins.opcode == Call ? receiver_at - 1 : receiver_at;
    const FVM_Value &receiver = stack_[receiver_at];
    const FVM_Value *args = ins.arguments ? stack_.begin() + receiver_at + 1 + static_cast<size_t>(late) : 0;
    FVM_Value value;
    fvm_value_undefined(&value);
    FVM_Result result;
    if (ins.opcode == Call)
    {
        result = call_value(stack_[first], receiver, ins.arguments, args, value);
    }
    else if (late)
    {
        result = call_late_property(receiver, stack_[receiver_at + 1], ins.arguments, args, value);
    }
    else if (ins.opcode == CallStatic)
    {
        result = call_script(ins.index, receiver, ins.arguments, args, value, true);
    }
    else if (ins.opcode == ApplyType)
    {
        result = apply_vector_type(script_, receiver, ins.arguments, args, value);
    }
    else if (ins.opcode == Construct)
    {
        result = construct(receiver, ins.arguments, args, value);
    }
    else
    {
        result = call_property(ins, receiver, args, value);
    }
    if (result == FVM_OK)
    {
        stack_.resize(first);
        if (ins.opcode != CallPropVoid && ins.opcode != CallSuperVoid && ins.opcode != CallPublicLateVoid)
        {
            stack_.push_back(value);
        }
    }
    return result;
}
}
