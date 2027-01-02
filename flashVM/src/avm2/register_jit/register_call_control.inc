/* Copyright (c) 2027 bhgv
 * EN: Account for admitted instructions and complete a register call's return.
 * RU: Учитывать допущенные инструкции и завершать возврат из регистрового вызова.
 */

/* EN: Charge an admitted interval ending at last, inclusive. Publish the
 * original PC before running code that may raise an exception.
 * RU: Учесть проверенный интервал до last включительно. Установить исходную
 * позицию перед выполнением кода, который может выдать исключение. */
static FVM_Result invoke_charge(Invocation &state, size_t last, FVM_ExecutionWorkScope &work)
{
    const size_t count = last + 1 - state.next;
    if (state.diagnostic)
    {
        state.diagnostic->locate(state.operations[last]);
    }
    state.next = last + 1;
    state.steps += count;
    return work.step(count);
}


/* [GC:] EN: Allow only returns whose coercion cannot call guest code.
 * The ordinary operand path handles all other return conversions.
 * RU: Разрешить только возвраты без вызова скрипта при приведении.
 * Для остальных приведений сохранить штатный путь через операнд. */
static bool invoke_return_value(Type type, const FVM_Value &value)
{
    return type == AnyType || (!value.metatable &&
        ((type == BooleanType && value.type == FVM_VALUE_BOOLEAN) ||
         (type == NumberType && value.type == FVM_VALUE_NUMBER)));
}


/* [GC:] EN: Admit a terminal continuation once for an already compatible value.
 * Boolean conversion is fused only for a plain Boolean and never invokes script.
 * RU: Проверить конечное продолжение для уже совместимого значения.
 * Приведение объединяется только для простого Boolean и не вызывает скрипт. */
static bool admit_invoke_return(const Invocation &state, size_t pc, Type type, const FVM_Value &value)
{
    return invoke_return_value(type, value) &&
        (pc == state.next || (value.type == FVM_VALUE_BOOLEAN && !value.metatable)) &&
        direct_interval(state, pc + 1 - state.next);
}


/* [GC:] EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::invoke_return(Invocation &state, size_t pc, FVM_Value &value)
{
    Activation &activation = state.activation;
    const Type type = activation.method_.result;
    const bool boolean = type == BooleanType || pc != state.next;
    const FVM_Result status = invoke_charge(state, pc, activation.script_.work);
    if (status == FVM_OK)
    {
        if (boolean)
        {
            fvm_value_boolean(&state.result, value.boolean);
        }
        else if (type == NumberType)
        {
            fvm_value_number(&state.result, value.number);
        }
        else
        {
            state.result = value;
        }
        state.returned = true;
    }
    return status;
}
