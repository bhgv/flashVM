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


/* [GC:] EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::invoke_return(Invocation &state, size_t pc, FVM_Value &value)
{
    Activation &activation = state.activation;
    FVM_Result status = invoke_charge(state, pc, activation.script_.work);
    if (status == FVM_OK)
    {
        status = activation.coerce_operand(value, activation.method_.result, activation.method_.result_class);
        if (status == FVM_OK)
        {
            state.result = value;
            state.returned = true;
        }
    }
    return status;
}
