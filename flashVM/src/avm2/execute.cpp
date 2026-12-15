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
#include "loader.hpp"
#include "scalar_classes.hpp"
#include "xml_value.hpp"
#include "flashvm/exception.h"
#include "../avm1/encoding_constants.h"
#include "../gc/background/background.h"

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
Activation::Activation(Script &script, Method &method, const FVM_Value *outer, size_t outer_count,
                       size_t available, unsigned int depth)
    : script_(script), method_(method), outer_(outer), outer_count_(outer_count), available_(available), depth_(depth), initial_receiver_(0), locals_(method.locals),
      local_roots_(script.context, locals_), operand_roots_(script.context, stack_), scope_roots_(script.context, scopes_),
      enum_roots_(script.context, enumeration_roots_)
{
    stack_.reserve(method.stack);
    scopes_.reserve(method.scopes);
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
        scopes_.pop_back();
        break;
    case PushWith:
    {
        const FVM_Value &receiver = stack_.back();
        if (receiver.type == FVM_VALUE_NULL || receiver.type == FVM_VALUE_UNDEFINED)
        {
            return raise_error(script_.context, NativeTypeError, "Invalid with receiver",
                receiver.type == FVM_VALUE_NULL ? FVM_AVM2_NULL_PROPERTY_ERROR : FVM_AVM2_UNDEFINED_PROPERTY_ERROR);
        }
        if (with_scopes_.size() >= available_ / sizeof(size_t))
        {
            return FVM_OUT_OF_MEMORY;
        }
        with_scopes_.push_back(scopes_.size() + 1);
        scopes_.push_back(receiver);
        stack_.pop_back();
        break;
    }
    case PushScope:
        if (!script_.scope_receiver(stack_.back()))
        {
            return FVM_UNSUPPORTED;
        }
        scopes_.push_back(stack_.back());
        stack_.pop_back();
        break;
    case Pop:
        stack_.pop_back();
        break;
    case Dup:
        stack_.push_back(stack_.back());
        break;
    case Swap:
        value = stack_.back();
        stack_.back() = stack_[stack_.size() - 2];
        stack_[stack_.size() - 2] = value;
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
        return fvm_value_string(&stack_.back(),
            xml_value(script_.context, stack_.back()) ? "xml" : value_type_name(stack_.back()));
    case CheckFilter:
        return xml_value(script_.context, stack_.back()) ? FVM_OK :
            raise_error(script_.context, NativeTypeError, "E4X filter requires XML or XMLList", FVM_AVM2_XML_FILTER_TYPE_ERROR);
    case EscapeXmlElement:
    case EscapeXmlAttribute:
    {
        const FVM_Result result = XmlOperation(*this).escape(stack_.back(), ins.opcode == EscapeXmlAttribute, value);
        if (result == FVM_OK)
        {
            stack_.back() = value;
        }
        return result;
    }
    case GetLocal:
        stack_.push_back(locals_[ins.index]);
        break;
    case Kill:
        fvm_value_undefined(&locals_[ins.index]);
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
        stack_.push_back(scope_at(ins.index));
        break;
    case SetLocal:
        locals_[ins.index] = stack_.back();
        stack_.pop_back();
        break;
    default:
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::checkpoint(bool poll)
{
    const FVM_Result result = script_.work.step();
    return result == FVM_OK && poll ? fvm_gc_background_step(script_.context, 0) : result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::convert(const Instruction &ins)
{
    if (ins.opcode == Not)
    {
        const FVM_Result result = coerce(script_.context, stack_.back(), BooleanType);
        if (result == FVM_OK)
        {
            fvm_value_boolean(&stack_.back(), !stack_.back().boolean);
        }
        return result;
    }
    if (ins.opcode == ConvertObject)
    {
        const FVM_ValueType kind = stack_.back().type;
        if (kind == FVM_VALUE_NULL)
        {
            return raise_error(script_.context, NativeTypeError, "Cannot access a null object", FVM_AVM2_NULL_PROPERTY_ERROR);
        }
        if (kind == FVM_VALUE_UNDEFINED)
        {
            return raise_error(script_.context, NativeTypeError, "Cannot access an undefined object", FVM_AVM2_UNDEFINED_PROPERTY_ERROR);
        }
        return FVM_OK;
    }
    if (ins.opcode == ConvertString)
    {
        return coerce_operand(stack_.back(), StringType, FVM_AVM2_NO_CLASS, true);
    }
    if (ins.opcode == Coerce)
    {
        return coerce_operand(stack_.back(), static_cast<Type>(ins.index), ins.arguments);
    }
    if (ins.opcode == InstanceOf)
    {
        bool matches;
        const FVM_Result result = prototype_membership(script_.movie, stack_[stack_.size() - 2],
            stack_.back(), script_.work, matches);
        if (result == FVM_OK)
        {
            stack_.pop_back();
            fvm_value_boolean(&stack_.back(), matches);
        }
        return result;
    }
    size_t klass = ins.arguments;
    Type type = static_cast<Type>(ins.index);
    FVM_AVM2Movie *domain = &script_.movie;
    if (type == ApplicationClassType)
    {
        const FVM_Result result = resolve_application_class(script_, klass, available_, depth_ + 1, domain, klass);
        if (result != FVM_OK)
        {
            return result;
        }
        type = ClassInstanceType;
    }
    if (ins.opcode == IsTypeLate || ins.opcode == AsTypeLate)
    {
        const FVM_Value &target = stack_.back();
        FVM_AVM2Movie *declaring = fvm_avm2_class_domain(script_.context, target);
        klass = declaring ? class_index(*declaring, target) : FVM_AVM2_NO_CLASS;
        type = ClassInstanceType;
        if (klass == FVM_AVM2_NO_CLASS)
        {
            const GlobalNative builtin = builtin_class_id(script_.context, target);
            type = core_class_type(builtin);
            if (builtin == NoNative && target.type == FVM_VALUE_OBJECT)
            {
                type = extension_class_type(installed_extension_class(script_.context, target.object));
            }
            if (type == AnyType)
            {
                return FVM_UNSUPPORTED;
            }
        }
        domain = declaring ? declaring : domain;
        stack_.pop_back();
    }
    FVM_Value &value = stack_.back();
    const bool compatible = matches_type(*domain, value, type, klass);
    if (ins.opcode == IsType || ins.opcode == IsTypeLate)
    {
        fvm_value_boolean(&value, compatible);
    }
    else if (!compatible)
    {
        default_value(ObjectType, value);
    }
    return FVM_OK;
}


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
        fvm_value_undefined(&state.result);
        state.returned = true;
        return FVM_OK;
    case ReturnValue:
    {
        const FVM_Result result = coerce_operand(stack_.back(), method_.result, method_.result_class);
        if (result == FVM_OK)
        {
            state.result = stack_.back();
            state.returned = true;
        }
        return result;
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
    if (method.klass != FVM_AVM2_NO_CLASS)
    {
        // EN: Flex can overstate the initial scope depth of methods with an activation.
        // RU: Flex может завышать начальную глубину области в методах с активацией.
        const size_t captured = script.movie.classes[method.klass].scope.size();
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
    Activation activation(script, method, enclosing, outer_count, available, depth);
    if (active && active->resource_result_valid && active->resource_result.type == FVM_VALUE_STRING)
    {
        activation.default_xml_uri_ = fvm_detail::string(active->resource_result.string,
            fvm_value_string_size(&active->resource_result));
    }
    activation.initial_receiver_ = receiver.type == FVM_VALUE_OBJECT ? receiver.object : 0;
    activation.locals_[0] = receiver;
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
        const FVM_Result result = activation.copy_arguments(extra, extra ? args + method.parameter_count : 0,
            activation.locals_[1 + method.parameter_count]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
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
        result = call_script(ins.index, receiver, ins.arguments, args, value);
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
