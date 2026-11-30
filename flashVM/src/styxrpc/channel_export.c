/* Copyright (c) 2026 bhgv
 * EN: Issue native UniBus FIFO and rendezvous channels from a FlashVM initializer.
 * RU: Выдача нативных каналов UniBus FIFO и rendezvous из инициализатора FlashVM.
 */
#include "object_handlers.h"
#include "channel_private.h"
#include "managed_values.h"
#include "graph_refs.h"
#include "flashvm/avm1.h"
#include "flashvm/exception.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_single_channel_result(const StyxRpcSchema *schema)
{
    const char *end;
    return schema->result[1] == 'c' &&
        (end = fvm_styxrpc_type_end(schema->result + 1)) && !strcmp(end, ")");
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_updates(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const StyxRpcSchema *schema, const FVM_SRecord *arguments, StyxRpcChannelOutput *output)
{
    unsigned char *bytes;
    size_t used;
    if (!refs->originals)
    {
        return 1;
    }
    bytes = malloc(STYXRPC_MANAGED_LIMIT);
    if (!bytes || !fvm_styxrpc_graph_updates(context, roots, refs, schema, arguments, refs->originals,
        bytes, STYXRPC_MANAGED_LIMIT, &used))
    {
        free(bytes);
        return 0;
    }
    output->updates = bytes;
    output->update_size = used;
    return 1;
}


/* [GC:] [ASINC] EN: Run the initializer under GC roots and transfer the exact resource on success.
 * RU: Выполнить инициализатор под корнями GC и передать ресурс при успехе. */
StyxRpcStatus fvm_styxrpc_run_channel(const FVM_StyxRpcChannelExport *binding, FVM_Object *receiver,
    const StyxRpcChannelCall *call, StyxRpcChannelOutput *output)
{
    FVM_Context *context = binding->context;
    FVM_GCRootScope *roots;
    FVM_StyxRefs refs = {0};
    FVM_Value args[FVM_STYXRPC_LIST_ITEMS], seed;
    unsigned count;
    int ok;
    if (fvm_exception_get(context, &seed) != FVM_NOT_FOUND ||
        fvm_gc_roots_begin(context, &roots) != FVM_OK)
    {
        return STYXRPC_REMOTE_ERROR;
    }
    refs.graph = 1;
    ok = ((!strpbrk(binding->schema.arguments, "rh") && !strpbrk(binding->schema.result, "rh")) ||
            fvm_styxrpc_graph_init(&refs)) &&
        fvm_styxrpc_values_decode(context, roots, &refs, binding->schema.arguments, &call->arguments,
            args, FVM_STYXRPC_LIST_ITEMS, &count);
    refs.originals = refs.count;
    ok = ok && (receiver ? fvm_object_call(context, receiver, binding->initializer, count, args, &seed) :
            fvm_avm1_call(context, binding->initializer, NULL, count, args, &seed)) == FVM_OK &&
        fvm_gc_roots_add(roots, &seed) == FVM_OK &&
        fvm_styxrpc_channel_output(context, roots, &refs, &binding->schema, binding->capacity, &seed, call->live_refs, output) &&
        fvm_styxrpc_channel_updates(context, roots, &refs, &binding->schema, &call->arguments, output);
    fvm_styxrpc_graph_clear(&refs);
    fvm_gc_roots_end(roots);
    if (!ok)
    {
        fvm_exception_clear(context);
    }
    return ok ? STYXRPC_OK : STYXRPC_REMOTE_ERROR;
}


/* [ASINC] EN: Adapt the ordinary global binding to the shared export callback.
 * RU: Передать глобальную привязку общему экспортному колбэку. */
static StyxRpcStatus begin(void *state, const StyxRpcChannelCall *call, StyxRpcChannelOutput *output)
{
    return fvm_styxrpc_run_channel(state, NULL, call, output);
}


/* [GC:] EN/RU: See flashvm/styxrpc_channel.h. / См. flashvm/styxrpc_channel.h. */
FVM_Result fvm_styxrpc_channel_export(FVM_StyxRpcChannelExport *binding,
    const char *name, uint32_t signature, StyxRpcChannelExport *exported)
{
    size_t size;
    unsigned char offer[STYXRPC_MANAGED_PROFILE_BYTES];
    if (!binding || !binding->context || !binding->initializer || !*binding->initializer || !exported ||
        binding->capacity > FVM_STYXRPC_CHANNEL_QUEUE_SLOTS || !fvm_styxrpc_channel_supported(&binding->schema) ||
        !strchr(binding->schema.result, 'c') ||
        styxrpc_channel_profile(name, signature, &binding->schema, offer, sizeof(offer), &size) != STYXRPC_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    exported->name = name;
    exported->signature = signature;
    exported->schema = binding->schema;
    exported->begin = begin;
    exported->context = binding;
    return FVM_OK;
}
