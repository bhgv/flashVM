/* Copyright (c) 2026 bhgv
 * EN: Perform native UniBus operations for one ActionScript capability.
 * RU: Выполняет штатные операции UniBus для одного полномочия ActionScript.
 */
#include "channel_private.h"
#include "channel_carrier.h"
#include "../capi/channel_options.h"
#include "managed_values.h"
#include "graph_refs.h"
#include "wire_wait.h"
#include "flashvm/userdata.h"
#include <stdlib.h>
#include <string.h>

#define CHANNEL_BUFFERS 5U /* Element payload, element, guard scratch, request and reply. */

typedef struct RemoteMethod
{
    const char *name;         /* Script member name. */
    unsigned argc;           /* Required operands, one for send. */
} RemoteMethod;

static const RemoteMethod methods[] = {
    {"send", 1},
    {"recv", 0}
}; /* Shared immutable methods bound to the actual receiver. */


/* EN/RU: See channel_private.h. / См. channel_private.h. */
void fvm_styxrpc_channel_disarm(FVM_StyxRemoteChannel *channel, int deferred)
{
    FVM_StyxChannelSet *set = channel ? channel->set : NULL;
    if (set)
    {
        channel->set = NULL;
        set->objects[channel->index] = NULL;
        fvm_styxrpc_channel_set_release(set, deferred);
    }
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
void fvm_styxrpc_channel_release(void *state)
{
    fvm_styxrpc_channel_disarm(state, 1);
    free(state);
}


/* EN: Disarm the object, including every reference to this same script identity.
 * RU: Отозвать объект, включая все ссылки на тот же объект сценария. */
static FVM_Result close_channel(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_StyxRemoteChannel *channel = fvm_styxrpc_channel_lookup(context, self);
    (void)args;
    (void)state;
    if (!channel || argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_styxrpc_channel_disarm(channel, 0);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* EN: Allocate a per-element identity table only for shapes which use it.
 * RU: Выделить таблицу идентификаторов элемента только для использующих её схем. */
static int stage_channel_graph(FVM_StyxRefs **refs, FVM_StyxRefs *staging, const char *shape)
{
    if (!strpbrk(shape, "rh") || (*refs && (*refs)->definitions))
    {
        return 0;
    }
    memset(staging, 0, sizeof(*staging));
    if (*refs)
    {
        *staging = **refs;
    }
    if (!fvm_styxrpc_graph_init(staging))
    {
        return -1;
    }
    *refs = staging;
    return 1;
}


/* [GC:] EN: Encode one copied or routed operand with int or typed-element framing.
 * RU: Закодировать значение или маршруты в форме int либо типизированного элемента. */
int fvm_styxrpc_channel_pack_refs(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs, const char *shape,
    const FVM_Value *value, unsigned char *payload, unsigned char *element, StyxRpcGuard *guard)
{
    size_t size;
    unsigned position = refs ? refs->element_position : STYXRPC_REF_NAMES_NONE;
    FVM_StyxRefs stage;
    int temporary = stage_channel_graph(&refs, &stage, shape);
    int valid = temporary >= 0 && fvm_styxrpc_values_encode_at(context, roots, refs, shape, position, value, 1,
        payload, STYXRPC_MANAGED_LIMIT, &size);
    if (temporary > 0)
    {
        fvm_styxrpc_graph_clear(&stage);
    }
    if (!valid)
    {
        return 0;
    }
    if (!strcmp(shape, "(i)"))
    {
        guard->value = payload;
        guard->size = size;
        return 1;
    }
    guard->value = element;
    return fvm_srecord_write(STYXRPC_CHANNEL_ELEMENT_TAG, payload, size, element,
        STYXRPC_MANAGED_LIMIT, &guard->size) == FVM_S_OK;
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_pack(FVM_Context *context, FVM_GCRootScope *roots, const char *shape,
    const FVM_Value *value, unsigned char *payload, unsigned char *element, StyxRpcGuard *guard)
{
    return fvm_styxrpc_channel_pack_refs(context, roots, NULL, shape, value, payload, element, guard);
}


/* [GC:] EN: Return one confirmed received element and preserve nil and idle separately.
 * RU: Вернуть подтверждённый элемент и различать nil и отсутствие готовой ветки. */
int fvm_styxrpc_channel_unpack_refs(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs, const char *shape,
    const StyxRpcChannelResult *result, FVM_Value *out)
{
    FVM_SRecord record;
    unsigned count;
    size_t used;
    unsigned position = refs ? refs->element_position : STYXRPC_REF_NAMES_NONE;
    FVM_StyxRefs stage;
    int temporary, valid;
    if (!result->selected)
    {
        fvm_value_undefined(out);
        return 1;
    }
    if (!strcmp(shape, "(i)"))
    {
        fvm_value_number(out, result->integer);
        return 1;
    }
    temporary = stage_channel_graph(&refs, &stage, shape);
    valid = temporary >= 0 && fvm_srecord_read(result->value, result->size, STYXRPC_MANAGED_LIMIT, &record, &used) == FVM_S_OK &&
        record.tag == STYXRPC_CHANNEL_ELEMENT_TAG && used == result->size &&
        fvm_styxrpc_values_decode_at(context, roots, refs, shape, position, &record, out, 1, &count) && count == 1;
    if (temporary > 0)
    {
        fvm_styxrpc_graph_clear(&stage);
    }
    return valid;
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_unpack(FVM_Context *context, FVM_GCRootScope *roots, const char *shape,
    const StyxRpcChannelResult *result, FVM_Value *out)
{
    return fvm_styxrpc_channel_unpack_refs(context, roots, NULL, shape, result, out);
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_unpack_remote(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRemoteChannel *channel,
    const StyxRpcChannelResult *result, FVM_Value *out)
{
    FVM_StyxChannelSet *set = channel->set;
    FVM_StyxChannelDecode decode = {0};
    FVM_StyxRefs refs = {0};
    int ok;
    if (!set->pid_mailbox && result->selected && strchr(channel->grant.shape, 'c') &&
        (set->lease ? styxrpc_channel_lease_import_element(set->lease, channel->index, result->value, result->size) :
            styxrpc_channel_import_element(set->call, channel->grant.key, result->value, result->size)) != STYXRPC_OK)
    {
        return 0;
    }
    decode.set = set;
    decode.parent = channel->index;
    refs.graph = 1;
    refs.names = set->names;
    refs.element_position = channel->element_position;
    refs.decode_channel = fvm_styxrpc_channel_decode;
    refs.decode_live = fvm_styxrpc_channel_live_decode;
    refs.channel_context = &decode;
    ++set->references;
    ok = fvm_styxrpc_channel_unpack_refs(context, roots, &refs, channel->grant.shape, result, out);
    fvm_styxrpc_channel_set_release(set, 0);
    return ok;
}


typedef struct ChannelExchange
{
    FVM_StyxChannelSet *set; /* Owner-pinned for the duration of the call. */
    size_t index; /* Channel's exact route under the set. */
    const StyxRpcSelection *selection; /* Borrowed guard buffers through the join. */
    unsigned char *buffers; /* Guard, request and reply regions. */
    StyxRpcChannelResult *result; /* Confirmed result, borrowed by the caller. */
    StyxRpcStatus status; /* Transport status written once. */
} ChannelExchange;


/* EN: Execute the existing selection on the wire thread without touching the VM.
 * RU: Выполнить существующий выбор в потоке транспорта без доступа к VM. */
static void run_channel(void *state, FVM_Worker *worker)
{
    ChannelExchange *call = state;
    FVM_StyxChannelSet *set = call->set;
    unsigned char *buffers = call->buffers;
    unsigned char *request = buffers + STYXRPC_MANAGED_LIMIT;
    unsigned char *reply = request + STYXRPC_MANAGED_LIMIT;
    StyxRpcCallStop stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    if (set->pid_mailbox)
    {
        call->status = styxrpc_channel_pid_exchange_until(set->reverse, &set->pid_routes, call->index, call->selection,
            set->wait_ms, buffers, STYXRPC_MANAGED_LIMIT, request, STYXRPC_MANAGED_LIMIT,
            reply, STYXRPC_MANAGED_LIMIT, call->result, stop, worker);
    }
    else if (set->lease)
    {
        call->status = styxrpc_channel_lease_exchange_until(set->lease, call->index, call->selection,
            set->wait_ms, buffers, STYXRPC_MANAGED_LIMIT, request, STYXRPC_MANAGED_LIMIT,
            reply, STYXRPC_MANAGED_LIMIT, call->result, stop, worker);
    }
    else
    {
        call->status = styxrpc_channel_exchange_until(set->reverse, set->call, call->selection,
            set->wait_ms, buffers, STYXRPC_MANAGED_LIMIT, request, STYXRPC_MANAGED_LIMIT,
            reply, STYXRPC_MANAGED_LIMIT, call->result, stop, worker);
    }
}


/* EN/RU: See channel_private.h. / См. channel_private.h. */
const char *fvm_styxrpc_channel_run(FVM_Context *context, const FVM_StyxRemoteChannel *anchor,
    const StyxRpcSelection *selection, unsigned char *buffers, StyxRpcChannelResult *result)
{
    FVM_StyxChannelSet *set = anchor->set;
    ChannelExchange call = {0};
    StyxRpcStatus status;
    if (!set || (set->pid_mailbox && !styxrpc_channel_mailbox_active(set->pid_mailbox)))
    {
        return "Styx RPC channel is closed";
    }
    call.set = set;
    call.index = anchor->index;
    call.selection = selection;
    call.buffers = buffers;
    call.result = result;
    call.status = STYXRPC_INVALID;
    if (!fvm_styxrpc_wire_wait(context, set->publisher, run_channel, &call))
    {
        return "Styx RPC channel operation was not sent";
    }
    status = call.status;
    switch (status)
    {
    case STYXRPC_OK:
        return NULL;
    case STYXRPC_MORE:
        return "Styx RPC channel operation timed out";
    case STYXRPC_REMOTE_ERROR:
        return "Styx RPC channel operation was refused";
    case STYXRPC_CANCELLED:
        return "Styx RPC channel operation cancelled before submission";
    case STYXRPC_CANCELLED_UNCERTAIN:
        return "Styx RPC channel operation cancelled; remote outcome is uncertain";
    default:
        return "Styx RPC channel outcome is uncertain";
    }
}


/* [GC:] EN: Use one fresh operation fid and translate its checked outcome without replay.
 * RU: Выполнить операцию на новом fid и обработать проверенный исход без повтора. */
static FVM_Result operate(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    const RemoteMethod *method = state;
    FVM_StyxRemoteChannel *channel = fvm_styxrpc_channel_lookup(context, self);
    FVM_StyxChannelSet *set;
    FVM_GCRootScope *roots;
    unsigned char *buffers;
    StyxRpcSelection selection = {0};
    FVM_StyxRefs refs = {0};
    FVM_StyxChannelSend send = {0};
    StyxRpcChannelPolicy policy;
    StyxRpcChannelResult result;
    FVM_Result status;
    const char *error = NULL;
    FVM_StyxCarrier held = {0};
    FVM_Value packet;
    const int carrier = channel && fvm_styxrpc_carrier_active(context, channel->grant.shape);
    const unsigned allowed = FVM_CHANNEL_NOWAIT | (carrier ?
        FVM_CHANNEL_RECORD_MASK | (method->argc ? FVM_CHANNEL_COPY : 0) : 0);
    const int flags = fvm_channel_as_flags(argc, args, method->argc, allowed);
    if (!channel || flags < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!channel->set || (channel->set->pid_mailbox && !styxrpc_channel_mailbox_active(channel->set->pid_mailbox)))
    {
        return fvm_styxrpc_managed_fail(context, "Styx RPC channel is closed");
    }
    buffers = malloc(CHANNEL_BUFFERS * STYXRPC_MANAGED_LIMIT);
    if (!buffers)
    {
        return FVM_OUT_OF_MEMORY;
    }
    set = channel->set;
    ++set->references;
    status = fvm_gc_roots_begin(context, &roots);
    if (status == FVM_OK)
    {
        selection.mode = flags & FVM_CHANNEL_NOWAIT ? STYXRPC_CHANNEL_TRY : STYXRPC_CHANNEL_ONE;
        selection.count = 1;
        selection.guards[0].key = channel->grant.key;
        selection.guards[0].recv = !method->argc;
        refs.graph = 1;
        refs.names = set->names;
        refs.element_position = channel->element_position;
        refs.encode_channel = fvm_styxrpc_channel_encode;
        refs.encode_live = fvm_styxrpc_channel_live_encode;
        send.receiver = channel;
        policy.allow = fvm_styxrpc_channel_send_allow;
        policy.context = &send;
        refs.channel_context = &send;
        if (method->argc && carrier)
        {
            status = fvm_styxrpc_carrier_pack(context, args, (unsigned)flags, &held, &packet);
            if (status == FVM_OK)
            {
                status = fvm_gc_roots_add(roots, &packet);
                args = &packet;
            }
        }
        if (status != FVM_OK)
        {
            fvm_styxrpc_carrier_discard(&held);
        }
        else if (method->argc && !fvm_styxrpc_channel_pack_refs(context, roots, &refs, channel->grant.shape, args,
            buffers, buffers + STYXRPC_MANAGED_LIMIT, selection.guards))
        {
            fvm_styxrpc_carrier_discard(&held);
            fvm_styxrpc_channel_finish_send(&send, 0);
            error = "Styx RPC channel value does not fit the schema";
        }
        else
        {
            selection.policy = send.delegated.count ? &policy : NULL;
            error = fvm_styxrpc_channel_run(context, channel, &selection,
                buffers + 2U * STYXRPC_MANAGED_LIMIT, &result);
            fvm_styxrpc_channel_finish_send(&send, error || result.selected ? 1U : 0U);
            if (!error && method->argc)
            {
                if (!result.selected)
                {
                    fvm_styxrpc_carrier_discard(&held);
                }
                fvm_value_boolean(out, result.selected != 0);
            }
            else if (!error && !fvm_styxrpc_channel_unpack_remote(context, roots, channel, &result, out))
            {
                error = "Styx RPC channel result could not be decoded";
            }
            else if (!error && carrier)
            {
                status = fvm_styxrpc_carrier_unpack(context, out, (unsigned)flags, out);
            }
        }
        fvm_gc_roots_end(roots);
    }
    free(buffers);
    fvm_styxrpc_channel_set_release(set, 0);
    return error ? fvm_styxrpc_managed_fail(context, error) : status;
}


/* [GC:] EN: Define the methods and attach one owned wrapper to the family on success.
 * RU: Определить методы и при успехе добавить собственную обёртку в семейство. */
static FVM_Result create_object(FVM_Context *context, FVM_StyxChannelSet *set,
    const StyxRpcChannelGrant *grant, size_t index, unsigned element_position, FVM_Value *out)
{
    FVM_StyxRemoteChannel *channel = calloc(1, sizeof(*channel));
    FVM_GCRootScope *roots;
    FVM_Object *owner;
    FVM_Value value;
    FVM_Result status;
    unsigned i;
    if (!channel)
    {
        return FVM_OUT_OF_MEMORY;
    }
    channel->grant = *grant;
    channel->index = index;
    channel->element_position = element_position;
    status = fvm_gc_roots_begin(context, &roots);
    if (status == FVM_OK)
    {
        status = fvm_object_create(context, &owner);
        if (status == FVM_OK)
        {
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_OBJECT;
            value.object = owner;
            status = fvm_gc_roots_add(roots, &value);
        }
        for (i = 0; status == FVM_OK && i < sizeof(methods) / sizeof(*methods); ++i)
        {
            status = fvm_object_define_method_rooted(context, owner, methods[i].name,
                operate, (void *)(methods + i), NULL);
        }
        if (status == FVM_OK)
        {
            status = fvm_styxrpc_channel_install_select(context, owner);
        }
        if (status == FVM_OK)
        {
            status = fvm_object_define_method_rooted(context, owner, "close", close_channel, NULL, NULL);
        }
        if (status == FVM_OK)
        {
            status = fvm_userdata_attach(context, owner, channel, fvm_styxrpc_channel_release);
        }
        if (status == FVM_OK)
        {
            set->objects[index] = owner;
            ++set->references;
            channel->set = set;
            *out = value;
        }
        fvm_gc_roots_end(roots);
    }
    if (status != FVM_OK)
    {
        free(channel);
    }
    return status;
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_materialize(FVM_Context *context, FVM_GCRootScope *roots,
    FVM_StyxChannelSet *set, size_t index, const StyxRpcChannelGrant *grant, unsigned element_position, FVM_Value *value)
{
    FVM_Object *existing = set->objects[index];
    if (existing)
    {
        const FVM_StyxRemoteChannel *channel = fvm_styxrpc_channel_lookup(context, existing);
        if (!channel || (element_position != STYXRPC_REF_NAMES_NONE &&
            channel->element_position != STYXRPC_REF_NAMES_NONE &&
            !styxrpc_ref_names_same(set->names, element_position + 1U, channel->element_position + 1U,
                strlen(grant->shape) - 2U)))
        {
            return 0;
        }
        fvm_value_undefined(value);
        value->type = FVM_VALUE_OBJECT;
        value->object = existing;
    }
    else
    {
        unsigned slot = 1U << index;
        FVM_Result status;
        if (set->staging & slot)
        {
            return 0;
        }
        set->staging |= slot;
        status = create_object(context, set, grant, index, element_position, value);
        set->staging &= ~slot;
        if (status != FVM_OK)
        {
            return 0;
        }
    }
    if (fvm_gc_roots_add(roots, value) != FVM_OK)
    {
        if (!existing)
        {
            fvm_styxrpc_channel_disarm(fvm_styxrpc_channel_lookup(context, value->object), 0);
        }
        return 0;
    }
    return 1;
}
