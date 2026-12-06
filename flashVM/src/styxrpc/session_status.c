/* Copyright (c) 2026 bhgv
 * EN: Expose the local state of the attached Styx session.
 * RU: Состояние подключённой сессии Styx по локальным данным.
 */
#include "session_methods.h"
#include "client.h"


/* [GC:] EN: Return a snapshot of the borrowed attachment without a network request.
 * Accept no arguments. out receives a new object owned by the caller's context.
 * RU: Вернуть снимок заимствованного подключения без сетевого запроса.
 * Аргументов нет. out получает новый объект в контексте вызывающего. */
static FVM_Result status(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    const FVM_StyxRpcSession *binding = state;
    FVM_GCRootScope *roots;
    FVM_Value object, value;
    FVM_Result result;
    int connected;
    (void)self;
    (void)args;
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    connected = binding->client && styxclientalive(binding->client);
    result = fvm_gc_roots_begin(context, &roots);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_undefined(&object);
    result = fvm_object_create(context, &object.object);
    if (result == FVM_OK)
    {
        object.type = FVM_VALUE_OBJECT;
        result = fvm_gc_roots_add(roots, &object);
    }
    if (result == FVM_OK)
    {
        fvm_value_boolean(&value, connected);
        result = fvm_object_set(context, object.object, "connected", &value);
    }
    if (result == FVM_OK)
    {
        fvm_value_string(&value, connected ? "open" : "closed");
        result = fvm_object_set(context, object.object, "channel", &value);
    }
    if (result == FVM_OK)
    {
        *out = object;
    }
    fvm_gc_roots_end(roots);
    return result;
}


/* EN/RU: See session_methods.h. / См. session_methods.h. */
FVM_Result fvm_styxrpc_status_member(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding)
{
    return fvm_object_define_method_rooted(context, object, "status", status, binding, NULL);
}
