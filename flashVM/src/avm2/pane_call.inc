/* Copyright (c) 2027 bhgv
 * EN: Adapt a dynamically dispatched pane method to its typed implementation.
 * RU: Переводить динамический вызов метода панели в типизированный.
 */


/* EN/RU: See pane_call.h. / См. pane_call.h. */
extern "C" FVM_Result fvm_avm2_pane_adapter(FVM_Context *context, FVM_Object *, unsigned int count,
                                            const FVM_Value *args, FVM_Value *out, void *data)
{
    const FVM_PaneBinding *binding = static_cast<const FVM_PaneBinding *>(data);
    if (!binding || !binding->operation || binding->arity != count ||
        (count != FVM_PANE_OBJECT_ARGS && count != FVM_PANE_REVISION_ARGS) ||
        !args || !out || args[0].type != FVM_VALUE_OBJECT ||
        (count == FVM_PANE_REVISION_ARGS && args[1].type != FVM_VALUE_NUMBER))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double revision = count == FVM_PANE_REVISION_ARGS ? args[1].number : 0;
    FVM_Object *metadata = count == FVM_PANE_REVISION_ARGS ? args[1].metatable : 0;
    const FVM_PaneReply reply = binding->operation(context, binding->view, args[0].object, revision, metadata);
    if (reply.accepted == FVM_PANE_VOID)
    {
        fvm_value_undefined(out);
    }
    else
    {
        fvm_value_boolean(out, reply.accepted);
    }
    return reply.status;
}
