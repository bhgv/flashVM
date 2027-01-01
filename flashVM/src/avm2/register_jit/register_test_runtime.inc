/* Copyright (c) 2027 bhgv
 * [GC:] EN: Carry the decision in a native Boolean across aliases, negation
 * and control flow. Publication uses the live frame's ordinary root barriers.
 * RU: Сохранить решение в нативном флаге через копии, отрицание и переход.
 * Для публикации использовать обычные барьеры корней активного кадра.
 */


/* EN: For loose equality accept only operands without XML, user conversion
 * or cross-type numeric coercion. Strict comparison uses the common method
 * identity rules. The two inputs remain rooted in the calling frame.
 * RU: Для нестрогого равенства исключить XML, пользовательские конверсии
 * и приведение разных типов к числу. Строгое сравнение сохраняет штатное
 * равенство методов. Оба аргумента удерживаются вызывающим кадром. */
static bool pure_test(FVM_Context *context, Opcode opcode, const FVM_Value &a, const FVM_Value &b)
{
    if (a.metatable || b.metatable)
    {
        return false;
    }
    return opcode == StrictEquals || ((!xml_value(context, a) && !xml_value(context, b)) &&
        (a.type == b.type || a.type == FVM_VALUE_NULL || a.type == FVM_VALUE_UNDEFINED ||
         b.type == FVM_VALUE_NULL || b.type == FVM_VALUE_UNDEFINED));
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::test(Invocation &state, size_t first, unsigned int flags)
{
    state.next = first;
    const bool compare = (flags & FVM_TEST_EQUAL) != 0;
    const bool invert = (flags & FVM_TEST_NOT) != 0;
    const bool convert = invert || (flags & FVM_TEST_BOOLEAN);
    const bool copy = (flags & FVM_TEST_COPY) != 0;
    const size_t count = 2 + (compare ? 4 : 0) + (convert ? 3 : 0) + (copy ? 2 : 0);
    if (!direct_interval(state, count))
    {
        return FVM_OK;
    }
    Activation &activation = state.activation;
    const Instruction *code = state.operations + first;
    const FVM_Value &input = activation.locals_[code[0].index];
    FVM_Value result;
    if (compare)
    {
        const FVM_Value &second = activation.locals_[code[1].index];
        if (!pure_test(state.context, code[2].opcode, input, second) ||
            activation.scalar_pair(code[2].opcode, input, second, result) != FVM_OK)
        {
            return FVM_OK;
        }
    }
    else
    {
        result = input;
        if (input.metatable || (input.type != FVM_VALUE_BOOLEAN &&
            coerce(state.context, result, BooleanType) != FVM_OK))
        {
            return FVM_OK;
        }
    }
    const Instruction &branch = code[count - 1];
    if (state.diagnostic)
    {
        state.diagnostic->locate(branch);
    }
    const FVM_Result charged = activation.script_.work.step(count);
    if (charged != FVM_OK)
    {
        return charged;
    }
    size_t cursor = 1;
    if (compare)
    {
        activation.store_local(code[3].index, result);
        cursor += 4;
    }
    if (convert)
    {
        if (invert)
        {
            fvm_value_boolean(&result, !result.boolean);
        }
        activation.store_local(code[cursor + 1].index, result);
        cursor += 3;
    }
    if (copy)
    {
        activation.store_local(code[cursor].index, compare || convert ? result : input);
    }
    state.steps += count;
    state.condition = (result.boolean != 0) == (branch.opcode == IfTrue);
    state.next = state.condition ? branch.index : first + count;
    return FVM_OK;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_test(FVM_JitInvocation *frame, unsigned int plan)
{
    return RegisterLoopFrame::test(*static_cast<Invocation *>(frame), plan % FVM_JIT_MAX_ACTIONS,
        plan / FVM_JIT_MAX_ACTIONS);
}
