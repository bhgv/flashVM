/* Copyright (c) 2026 bhgv
 * EN: Resolve same-domain typed fields and pure virtual callees before native loop emission.
 * RU: Разрешать типизированные поля текущего домена и простые виртуальные вызовы до генерации цикла.
 */
#include "register_lowering.hpp"
#include "register_checkpoint.hpp"
#include "register_budget.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../class_layout.hpp"
#include "../core_members.hpp"
#include "../instance.hpp"
#include "../object_properties.hpp"
#include "../../avm1/encoding_constants.h"
#include <algorithm>

namespace fvm_avm2
{

#include "register_receiver_choices.inc"

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
unsigned long hash_key(const RegisterFieldKey &key)
{
    return fvm_detail::hash_key(static_cast<unsigned long>(key.receiver)) +
        fvm_detail::hash_key(static_cast<unsigned long>(key.slot));
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
unsigned long hash_key(const RegisterFieldUse &use)
{
    return fvm_detail::hash_key(static_cast<unsigned long>(use.field)) +
        fvm_detail::hash_key(static_cast<unsigned long>(use.operand + use.access)) +
        fvm_detail::hash_key(static_cast<unsigned long>(use.lexical));
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
size_t register_receiver_class(const FVM_AVM2Movie &movie, const Method &method, size_t receiver)
{
    if (!receiver)
    {
        return method.static_member ? FVM_AVM2_NO_CLASS : method.klass;
    }
    if (receiver <= method.parameter_count)
    {
        const Parameter &parameter = movie.parameters[method.parameters + receiver - 1];
        if (parameter.type == ClassInstanceType)
        {
            return parameter.klass;
        }
    }
    return FVM_AVM2_NO_CLASS;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
Instance register_instance(const FVM_AVM2Movie &movie, const FVM_Value &value, size_t klass)
{
    const Instance absent = {0, FVM_AVM2_NO_CLASS};
    if (value.type != FVM_VALUE_OBJECT || value.metatable || !value.object || value.object->metatable)
    {
        return absent;
    }
    const GlobalNative base = movie.classes[klass].base;
    const bool ordinary = base == NativeObject && value.object->resource_kind == FVM_RESOURCE_AVM2_INSTANCE;
    const bool display = (base == NativeSprite || base == NativeMovieClip) &&
        value.object->resource_kind == FVM_RESOURCE_MOVIECLIP && instance_domain(movie.owner, value) == &movie;
    if (!ordinary && !display)
    {
        return absent;
    }
    const Instance actual = instance(movie, value);
    return actual.storage && is_subclass(movie, actual.index, klass) &&
        ((ordinary && actual.storage == value.object && !intrinsic_receiver(movie.owner, value)) ||
         (display && !actual.storage->metatable)) ? actual : absent;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool register_public_binding(const FVM_AVM2Movie &movie, const Property &binding)
{
    return binding.entry == FVM_AVM2_NO_ENTRY && binding.binding == NoBinding && binding.native == NoNative &&
        binding.member.type == FVM_VALUE_STRING && binding.name_count == 1 && !binding.as3_member &&
        !binding.xml_only && !binding.xml_attribute && !binding.runtime_namespace && !binding.runtime_name &&
        movie.member_names[binding.names].space == movie.public_namespace &&
        object_property_arity(binding.member) == FVM_AVM2_NO_METHOD;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
const ClassMember *register_public_member(const FVM_AVM2Movie &movie, size_t klass, size_t lexical,
                                          size_t property, bool write)
{
    const Property &binding = movie.properties[property];
    const ClassMember *member = 0;
    if (register_public_binding(movie, binding) &&
        find_member(movie, klass, lexical, binding, write ? WriteMember : ReadMember, member) == FVM_OK &&
        member && member->domain == &movie && member->visibility == PublicMember)
    {
        return member;
    }
    return 0;
}

namespace
{


/* EN: Admit exact numeric coercions only. / RU: Допустить только точные числовые приведения. */
bool numeric(Type type)
{
    return type == NumberType || type == IntType || type == UIntType;
}

/* EN: Check whether this leaf can be evaluated with numeric operands and isolated SSA locals.
 * RU: Проверить возможность вычислить метод с числовыми операндами и отдельными слотами SSA. */
bool leaf(const Method &callee, const Method &caller, size_t argc, bool discard)
{
    return callee.length && callee.klass != FVM_AVM2_NO_CLASS && !callee.static_member &&
        callee.entry == caller.entry && callee.enclosing == FVM_AVM2_NO_METHOD && !callee.outer_required &&
        !callee.handler_count && !callee.rest && !callee.arguments_object && !callee.sets_dxns &&
        argc == callee.parameter_count && (numeric(callee.result) || callee.result == AnyType ||
        callee.result == StringType || callee.result == ClassInstanceType || (discard && callee.result == VoidType));
}
}

#include "register_selected_members.inc"


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool coerce_register_operand(RegisterLowering &state, RegisterOperand &operand, Type type, size_t klass)
{
    if (operand.word != NoRegisterValue)
    {
        if (!numeric(type) && type != AnyType)
        {
            return false;
        }
        /* EN: A signed word producer already has the representation required by int.
         * RU: Результат знаковой операции уже имеет представление int. */
        if (type == IntType && !state.loop.instructions.empty())
        {
            const RegisterInstruction &last = state.loop.instructions.back();
            if (last.output == operand.word && register_word_result(last))
            {
                return true;
            }
        }
        operand.word = register_coerce(state.loop, operand.word, type);
        return true;
    }
    if (operand.receiver == NoRegisterValue)
    {
        return false;
    }
    if (type == AnyType)
    {
        return true;
    }
    if ((type == StringType && !operand.text) || (type == ClassInstanceType && operand.text) ||
        (type != StringType && type != ClassInstanceType))
    {
        return false;
    }
    const fvm_detail::vector<size_t> *const roots = selected_roots(state, operand);
    const size_t count = roots ? roots->size() : 1;
    fvm_detail::vector<RegisterBorrow> &borrows = state.loop.borrows;
    for (size_t choice = 0; choice < count; ++choice)
    {
        if (roots)
        {
            if (borrows.size() >= state.scan_left)
            {
                return false;
            }
            state.scan_left -= borrows.size() + 1;
        }
        const RegisterBorrow borrow = {roots ? (*roots)[choice] : operand.receiver, type, klass};
        size_t i = 0;
        for (; i < borrows.size(); ++i)
        {
            if (borrows[i].local == borrow.local && borrows[i].type == type && borrows[i].klass == klass)
            {
                break;
            }
        }
        if (i == borrows.size())
        {
            borrows.push_back(borrow);
        }
    }
    return true;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_call(RegisterLowering &state, const Instruction &ins)
{
    const bool discard = ins.opcode == CallPropVoid;
    const bool getter = ins.opcode == GetProperty;
    const size_t arguments = getter ? 0 : ins.arguments;
    if (arguments >= state.stack.size())
    {
        return false;
    }
    const size_t base = state.stack.size() - arguments - 1;
    const RegisterOperand receiver = state.stack[base];
    const fvm_detail::vector<size_t> *const roots = selected_roots(state, receiver);
    const bool exact = ins.opcode == CallStatic;
    size_t klass = FVM_AVM2_NO_CLASS, lexical = FVM_AVM2_NO_CLASS, target = ins.index;
    if (exact)
    {
        /* EN: A pure nested call can reuse the checked receiver of its caller.
         * RU: Чистый вложенный вызов может использовать проверенный this вызывающего. */
        const Method &callee = state.movie.methods[target];
        if ((!state.loop.bounded_calls && !state.forward_receivers) || receiver.receiver == NoRegisterValue || roots ||
            (state.frame && receiver.receiver != state.frame->locals[0].receiver) ||
            callee.klass != FVM_AVM2_NO_CLASS || callee.entry != state.method.entry ||
            callee.outer || callee.outer_required || callee.handler_count || callee.rest ||
            callee.arguments_object || callee.sets_dxns || arguments != callee.parameter_count ||
            (!numeric(callee.result) && callee.result != AnyType))
        {
            return false;
        }
    }
    else
    {
        klass = member_class(state, receiver, roots);
        if (klass == FVM_AVM2_NO_CLASS || state.movie.classes[klass].base != NativeObject)
        {
            return false;
        }
        lexical = state.frame ? state.frame->method.lexical_class : state.method.lexical_class;
        const ClassMember *member = register_public_member(state.movie, klass, lexical, ins.index, false);
        if (!member || member->binding != (getter ? GetterBinding : MethodBinding) ||
            !leaf(state.movie.methods[member->target], state.method, arguments, discard))
        {
            return false;
        }
        target = member->target;
    }
    const Method &callee = state.movie.methods[target];
    if (!callee.length || callee.length > state.scan_left || (exact && callee.length > FVM_AVM2_REGISTER_POLL_WORK))
    {
        return false;
    }
    for (const RegisterInlineFrame *frame = state.frame; frame; frame = frame->parent)
    {
        if (&frame->method == &callee || frame->depth + 1 >= FVM_AVM1_MAX_SCRIPT_DEPTH)
        {
            return false;
        }
    }
    if (&callee == &state.method)
    {
        return false;
    }
    state.scan_left -= callee.length;
    const Instruction *code = state.movie.instructions.begin() + callee.first;
    const Opcode terminal = code[callee.length - 1].opcode;
    bool branching = false;
    for (size_t i = 0; i + 1 < callee.length && !branching; ++i)
    {
        branching = is_relative_branch(code[i].opcode) || code[i].opcode == ReturnValue ||
            code[i].opcode == ReturnVoid;
    }
    if (!branching && terminal != ReturnValue && !(terminal == ReturnVoid && discard &&
        (callee.result == VoidType || callee.result == AnyType)))
    {
        return false;
    }
    const bool bounded = state.loop.bounded_calls;
    RegisterInlineFrame frame(callee, state.frame, bounded || branching);
    frame.locals[0] = state.stack[base];
    for (size_t i = 0; i < arguments; ++i)
    {
        const Parameter &parameter = state.movie.parameters[callee.parameters + i];
        frame.locals[i + 1] = state.stack[base + 1 + i];
        if (!coerce_register_operand(state, frame.locals[i + 1], parameter.type, parameter.klass))
        {
            return false;
        }
    }
    state.stack.resize(base);
    fvm_detail::vector<RegisterOperand> outer;
    outer.swap(state.stack);
    state.frame = &frame;
    size_t start = 0;
    if (callee.length > 2 && code[0].opcode == GetLocal && !code[0].index && code[1].opcode == PushScope)
    {
        start = 2;
    }
    RegisterOperand result;
    bool accepted = true;
    if (bounded && !branching)
    {
        register_inline_control(state.loop, RegisterInlineDebit, callee.length);
    }
    if (branching)
    {
        accepted = lower_inline_graph(state, code, start, discard, result);
    }
    else
    {
        for (size_t i = start; i + 1 < callee.length && accepted; ++i)
        {
            accepted = lower_register_operation(state, code[i]);
        }
        accepted = accepted && (terminal == ReturnVoid ? state.stack.empty() : state.stack.size() == 1);
        if (accepted && terminal == ReturnValue)
        {
            result = state.stack.back();
            accepted = (discard && callee.result == VoidType) ||
                coerce_register_operand(state, result, callee.result, callee.result_class);
        }
    }
    state.frame = frame.parent;
    outer.swap(state.stack);
    if (accepted)
    {
        if (!exact || state.loop.result_count || state.forward_receivers)
        {
            const size_t choices = roots ? roots->size() : 1;
            for (size_t i = 0; i < choices; ++i)
            {
                const RegisterCall call = {roots ? (*roots)[i] : receiver.receiver, klass, target, ins.index, lexical, getter};
                state.loop.calls.push_back(call);
            }
        }
        if (!branching && !bounded)
        {
            if (frame.routed)
            {
                register_inline_control(state.loop, RegisterInlineDebit, callee.length);
                const RegisterWork work = {callee.length, 0};
                if (!combine_register_work(state.loop, WorkAdd, state.loop.routed_work, work))
                {
                    return false;
                }
            }
            else
            {
                state.loop.inline_work += callee.length;
            }
        }
        state.loop.inline_bytes = std::max(state.loop.inline_bytes, frame.bytes);
        state.loop.inline_depth = std::max(state.loop.inline_depth, frame.depth);
        if (!discard)
        {
            state.stack.push_back(result);
        }
    }
    return accepted;
}
}
#endif
