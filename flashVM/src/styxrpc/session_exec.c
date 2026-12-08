/* Copyright (c) 2026 bhgv
 * EN: Invoke a peer's executable VFS node with a copied AS byte array.
 * RU: Вызвать исполняемый узел другой стороны со снимком массива байтов AS.
 */
#include "session_methods.h"
#include "managed_values.h"
#include "wire_wait.h"
#include "flashvm/execution.h"
#include "styxrpc/nodes.h"
#include <stdlib.h>
#include <string.h>


/* EN: Reserve a larger reply capacity in native bytes. The fixed-size Styx
 * execute slot still receives the full zero-filled request.
 * RU: Увеличить ёмкость ответа в нативных байтах. Слот выполнения Styx
 * по-прежнему получает полный запрос, дополненный нулями. */
static FVM_Result reserve_execute(unsigned char **bytes, size_t *size, const FVM_Value *capacity)
{
    size_t reserved;
    if (capacity->type != FVM_VALUE_NUMBER ||
        !(capacity->number >= (double)*size && capacity->number <= STYXRPC_NODE_BUFFER_MAX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    reserved = (size_t)capacity->number;
    if ((double)reserved != capacity->number)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (reserved > *size)
    {
        unsigned char *padded = realloc(*bytes, reserved);
        if (!padded)
        {
            return FVM_OUT_OF_MEMORY;
        }
        memset(padded + *size, 0, reserved - *size);
        *bytes = padded;
        *size = reserved;
    }
    return FVM_OK;
}


/* EN: Copy a UTF-8 string or the existing byte Array before waiting on Styx.
 * RU: Скопировать строку UTF-8 или массив байтов до ожидания Styx. */
static FVM_Result capture_execute(FVM_Context *context, const FVM_Value *input,
    unsigned char **bytes, size_t *size)
{
    if (input->type != FVM_VALUE_STRING)
    {
        return fvm_styxrpc_alloc_bytes(context, input, STYXRPC_NODE_BUFFER_MAX, bytes, size);
    }
    *size = fvm_value_string_size(input);
    if (*size > STYXRPC_NODE_BUFFER_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (*size)
    {
        *bytes = malloc(*size);
        if (!*bytes)
        {
            return FVM_OUT_OF_MEMORY;
        }
        memcpy(*bytes, input->string, *size);
    }
    return FVM_OK;
}


/* [ASINC] [GC:] EN: Resolve args against this binding and return a new byte Array.
 * The optional input and reply capacity are borrowed. Wait on this thread and honour
 * the stop flag when it is a detached worker.
 * RU: Разрешить args в этой сессии и вернуть новый Array. Вход заимствуется.
 * Дождаться ответа в потоке контекста и учитывать отмену отделённой задачи. */
static FVM_Result exec_node(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *result, void *state)
{
    const FVM_StyxRpcSession *binding = state;
    char path[FVM_STYXRPC_ABSOLUTE_PATH];
    unsigned char *bytes = NULL;
    FVM_Worker *worker = NULL;
    FVM_Result status;
    StyxRpcIoOutcome outcome;
    size_t size = 0;
    size_t used, i;
    (void)self;
    if (!argc || argc > 3 || !fvm_styxrpc_resolve_path(binding, args, path) || !path[1])
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (argc >= 2 && args[1].type != FVM_VALUE_UNDEFINED)
    {
        status = capture_execute(context, args + 1, &bytes, &size);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (argc == 3)
    {
        status = reserve_execute(&bytes, &size, args + 2);
        if (status != FVM_OK)
        {
            free(bytes);
            return status;
        }
    }
    fvm_worker_current(context, &worker);
    outcome = styxrpc_node_exec_until(binding->client, path + 1, bytes, size, &used,
        worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    if (outcome == STYXRPC_IO_OK)
    {
        FVM_Value *values = used ? malloc(used * sizeof(*values)) : NULL;
        if (used && !values)
        {
            free(bytes);
            return FVM_OUT_OF_MEMORY;
        }
        for (i = 0; i < used; ++i)
        {
            fvm_value_number(values + i, bytes[i]);
        }
        status = fvm_exec_literal_array(context, (unsigned)used, values, result);
        free(values);
    }
    else
    {
        const char *message = outcome == STYXRPC_IO_UNCERTAIN ? "VFS execute outcome is uncertain" :
            outcome == STYXRPC_IO_CANCELLED ? "VFS execute cancelled" :
            outcome == STYXRPC_IO_NOT_OPEN ? "VFS execute service is unavailable" : "VFS execute failed";
        status = fvm_styxrpc_managed_fail(context, message);
    }
    free(bytes);
    return status;
}


/* EN/RU: See session_methods.h. / См. session_methods.h. */
FVM_Result fvm_styxrpc_exec_member(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding)
{
    return fvm_object_define_method_rooted(context, object, "exec", exec_node, binding, NULL);
}
