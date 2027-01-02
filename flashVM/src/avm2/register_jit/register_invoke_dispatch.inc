/* Copyright (c) 2027 bhgv
 * [GC:] EN: Dispatch a verified call or property read with rooted arguments.
 * RU: Выполнять проверенный вызов или чтение свойства с удерживаемыми аргументами.
 */

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::invoke_at(Invocation &state, size_t pc, const FVM_Value &receiver,
                                         const FVM_Value &key, const FVM_Value *args, FVM_Value &result)
{
    Activation &activation = state.activation;
    const Instruction &op = state.operations[pc];
    const FVM_Result charged = invoke_charge(state, pc, activation.script_.work);
    if (charged != FVM_OK)
    {
        return charged;
    }
    state.context->gc_background.frame = 0;
    fvm_value_undefined(&result);
    switch (op.opcode)
    {
    case GetProperty:
        return activation.read_property(receiver, activation.script_.movie.properties[op.index], result);
    case GetPublicLate:
        return activation.public_property(op, receiver, key, 0, result);
    case CallPublicLate: case CallPublicLateVoid:
        return activation.call_late_property(receiver, key, op.arguments, args, result);
    case CallStatic:
        return activation.call_script(op.index, receiver, op.arguments, args, result, true);
    default:
        return activation.call_property(op, receiver, args, result);
    }
}
