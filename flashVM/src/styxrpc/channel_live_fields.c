/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose fields of live ADTs received by ordinary typed channels.
 * RU: Предоставить поля живых ADT, принятых обычными типизированными каналами.
 */
#define _POSIX_C_SOURCE 200809L /* Counted names from snprintf. */
#include "channel_private.h"
#include "graph_refs.h"
#include "managed_values.h"
#include "movie_load.h"
#include "styxrpc/channel_ref.h"
#include "styxrpc/detail/ref_trace.h"
#include "styxrpc/named_cell.h"
#include "../../ports/network_port.h"
#include "flashvm/gc.h"
#include "flashvm/execution.h"
#include "flashvm/exception.h"
#include "wire_wait.h"
#include "flashvm/metamethod.h"
#include "flashvm/property.h"
#include "flashvm/userdata.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FIELD_ADDRESS (1U + STYXRPC_FIELD_KEY_SIZE) /* Object index and its key. */
#define FIELD_GRANT (FIELD_ADDRESS + STYXRPC_CHANNEL_TOKEN_SIZE) /* Largest live definition. */

typedef struct ChannelLive ChannelLive; /* One owning wrapper, with fixed accessors. */


typedef struct FieldSlot
{
    ChannelLive *owner; /* Borrowed from the accessor's traced object. */
    const FVM_SRecord *array; /* Borrowed stable key for an array element. */
    uint32_t index; /* Element index when array is present. */
    uint32_t count; /* Number of elements in a bulk array operation. */
    unsigned ordinal; /* Exact field number on the owner. */
    unsigned position; /* Position in the provider field-name map. */
    char shape[STYXRPC_MANAGED_SHAPE]; /* Checked singleton list for this field. */
} FieldSlot;


struct ChannelLive
{
    FVM_StyxChannelSet *set; /* Retained until the wrapper is collected. */
    StyxRpcVfsFile *hold; /* Retained reverse fid, when the reference carries a PID. */
    size_t references; /* Owned wrapper and array views on the Flash owner. */
    size_t parent; /* Original channel route for relative field keys. */
    FVM_SRecord reference; /* Address owning a copy of its complete body below. */
    unsigned char address[FIELD_GRANT]; /* Exact key and optional grant route. */
    char type[STYXRPC_MANAGED_SHAPE]; /* Complete type of the live object. */
    FieldSlot fields[FVM_STYXRPC_REF_FIELDS]; /* Slots borrowed by traced accessors. */
};


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
void fvm_styxrpc_channel_live_release(void *state)
{
    ChannelLive *live = state;
    if (!--live->references)
    {
        styxrpc_vfs_close(live->hold, 1);
        fvm_styxrpc_channel_set_release(live->set, 1);
        free(live);
    }
}


/* EN: Managed fields use a singleton graph. Strings have their direct value record.
 * RU: Управляемые поля используют граф из одного значения. Строка идёт своей записью. */
static int graph_field(const FieldSlot *slot)
{
    return strchr("ralh", slot->shape[1]) != NULL;
}


/* EN: Bind one exact operation to its issuing peer, lease and element.
 * RU: Привязать точную операцию к выдавшему узлу, аренде и элементу. */
static StyxRpcFieldTarget field_target(const FieldSlot *slot)
{
    const ChannelLive *live = slot->owner;
    FVM_StyxChannelSet *set = live->set;
    const StyxRpcChannelRoute *route = fvm_styxrpc_channel_set_route(set, live->parent);
    StyxRpcFieldTarget target = {0};
    target.lease = set->lease;
    target.route_index = live->parent;
    target.reverse = set->reverse;
    target.pid = set->call ? set->call->pid : route ? route->pid : 0;
    target.reference = live->reference;
    target.ordinal = slot->ordinal;
    target.array = slot->array;
    target.index = slot->index;
    target.count = slot->count;
    return target;
}


/* EN: Exchange a field request on the exact route, inheriting worker cancellation.
 * RU: Обменять запрос поля на точном маршруте с наследованием отмены задания. */
static StyxRpcStatus access_field(FVM_Context *context, const FieldSlot *slot, int view,
    const void *replacement, size_t size, void *reply, StyxRpcChannelResult *result)
{
    StyxRpcFieldTarget target = field_target(slot);
    FVM_Worker *worker = NULL;
    target.view = view;
    fvm_worker_current(context, &worker);
    return styxrpc_channel_field_until(&target, replacement, size, reply, STYXRPC_MANAGED_LIMIT,
        result, slot->owner->set->wait_ms, worker ? fvm_styxrpc_worker_stopped : NULL, worker);
}


/* [GC:] EN: Decode a confirmed field with the originating reference's route.
 * RU: Разобрать подтверждённое поле с маршрутом исходной ссылки. */
static int decode_field(FVM_Context *context, FVM_GCRootScope *roots, const FieldSlot *slot,
    const StyxRpcChannelResult *result, FVM_Value *out)
{
    FVM_SRecord value = {0};
    FVM_StyxRefs refs = {0};
    FVM_StyxChannelDecode decode = {0};
    unsigned count;
    int valid;
    value.payload = result->value;
    value.size = result->size;
    decode.set = slot->owner->set;
    decode.parent = slot->owner->parent;
    decode.live_parent = &slot->owner->reference;
    refs.names = decode.set->names;
    refs.decode_live = fvm_styxrpc_channel_live_decode;
    refs.channel_context = &decode;
    if (graph_field(slot))
    {
        size_t used;
        if (fvm_srecord_read(result->value, result->size, STYXRPC_MANAGED_LIMIT, &value, &used) != FVM_S_OK ||
            used != result->size || value.tag != STYXRPC_CHANNEL_ELEMENT_TAG ||
            !fvm_styxrpc_graph_init(&refs))
        {
            return 0;
        }
    }
    valid = fvm_styxrpc_values_decode_at(context, roots, &refs, slot->shape,
        slot->position - 1U, &value, out, 1, &count) && count == 1;
    fvm_styxrpc_graph_clear(&refs);
    return valid;
}


#include "channel_live_array.inc"


/* [GC:] EN: Read the current value into out and root decoded objects until return.
 * RU: Прочитать текущее значение в out и удерживать декодированные объекты до возврата. */
static FVM_Result get_field(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *arguments, FVM_Value *out, void *state)
{
    const FieldSlot *slot = state;
    unsigned char *reply;
    FVM_GCRootScope *roots;
    FVM_Result status;
    (void)self;
    (void)arguments;
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    reply = malloc(STYXRPC_MANAGED_LIMIT);
    if (!reply)
    {
        return FVM_OUT_OF_MEMORY;
    }
    status = fvm_gc_roots_begin(context, &roots);
    if (status == FVM_OK)
    {
        StyxRpcChannelResult result;
        int view = slot->shape[1] == 'a' && !slot->count;
        int valid = access_field(context, slot, view, NULL, 0, reply, &result) == STYXRPC_OK &&
            (view ? decode_array(context, roots, slot, &result, out) :
                decode_field(context, roots, slot, &result, out));
        fvm_gc_roots_end(roots);
        if (!valid)
        {
            status = fvm_styxrpc_managed_fail(context, "Cannot read live ADT field");
        }
    }
    free(reply);
    return status;
}


/* [GC:] EN: Encode a replacement using the field shape and the common value codec.
 * RU: Закодировать замену по форме поля общим кодеком значений. */
static int encode_field(FVM_Context *context, FVM_GCRootScope *roots, const FieldSlot *slot,
    const FVM_Value *value, FVM_StyxChannelSend *send, unsigned char *scratch, unsigned char *record, size_t *size)
{
    FVM_StyxRefs refs = {0};
    FVM_StyxRemoteChannel channel = {0};
    size_t values;
    int valid;
    if (!graph_field(slot))
    {
        return fvm_styxrpc_values_encode(context, roots, &refs, slot->shape, value, 1,
            record, STYXRPC_MANAGED_LIMIT, size);
    }
    channel.set = slot->owner->set;
    channel.index = slot->owner->parent;
    send->receiver = &channel;
    refs.encode_live = fvm_styxrpc_channel_live_encode;
    refs.channel_context = send;
    if (!fvm_styxrpc_graph_init(&refs))
    {
        return 0;
    }
    valid = fvm_styxrpc_values_encode(context, roots, &refs, slot->shape, value, 1,
        scratch, STYXRPC_MANAGED_LIMIT, &values) &&
        fvm_srecord_write(STYXRPC_CHANNEL_ELEMENT_TAG, scratch, values, record, STYXRPC_MANAGED_LIMIT, size) == FVM_S_OK;
    fvm_styxrpc_graph_clear(&refs);
    return valid;
}


/* [GC:] EN: Commit one replacement, issuing at most one write after validation.
 * RU: Подтвердить замену, отправив не более одной записи после проверки. */
static FVM_Result set_field(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *arguments, FVM_Value *out, void *state)
{
    const FieldSlot *slot = state;
    unsigned char *bytes;
    FVM_GCRootScope *roots;
    FVM_Result status;
    (void)self;
    if (argc != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    bytes = malloc(3U * STYXRPC_MANAGED_LIMIT);
    if (!bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    status = fvm_gc_roots_begin(context, &roots);
    if (status == FVM_OK)
    {
        unsigned char *record = bytes + STYXRPC_MANAGED_LIMIT;
        size_t size;
        StyxRpcChannelResult result;
        FVM_StyxChannelSend send = {0};
        int encoded = encode_field(context, roots, slot, arguments, &send, bytes, record, &size);
        int valid = encoded &&
            access_field(context, slot, 0, record, size, record + STYXRPC_MANAGED_LIMIT, &result) == STYXRPC_OK;
        fvm_styxrpc_channel_finish_send(&send, encoded ? 1U : 0U);
        fvm_gc_roots_end(roots);
        if (!valid)
        {
            status = fvm_styxrpc_managed_fail(context, "Live ADT field write was not confirmed");
        }
    }
    free(bytes);
    fvm_value_undefined(out);
    return status;
}


/* [GC:] EN: Install one typed accessor per field and alias it by its declared name.
 * RU: Установить типизированный доступ к каждому полю и его объявленному имени. */
static int define_fields(FVM_Context *context, FVM_Object *object, ChannelLive *live, unsigned position)
{
    unsigned ordinal = 0;
    unsigned member = 0;
    unsigned depth = 0;
    const char *names[FVM_STYXRPC_REF_FIELDS] = {0};
    unsigned named = styxrpc_ref_names_site(live->set->names, position, names);
    const char *field = live->type + 2;
    const char *limit = live->type + strlen(live->type) - 1;
    for (; field < limit;)
    {
        const char *end;
        size_t size;
        FieldSlot *slot;
        char index[12];
        if (*field == '(')
        {
            depth++;
            field++;
            continue;
        }
        if (*field == ')')
        {
            if (!depth)
            {
                return 0;
            }
            depth--;
            if (!depth)
            {
                member++;
            }
            field++;
            continue;
        }
        end = fvm_styxrpc_type_end(field);
        size = (size_t)(end - field);
        if (ordinal == FVM_STYXRPC_REF_FIELDS || size + 3 > STYXRPC_MANAGED_SHAPE)
        {
            return 0;
        }
        slot = live->fields + ordinal;
        slot->owner = live;
        slot->ordinal = ordinal;
        slot->position = position == STYXRPC_REF_NAMES_NONE ? position :
            position + (unsigned)(field - live->type);
        slot->shape[0] = '(';
        memcpy(slot->shape + 1, field, size);
        slot->shape[size + 1] = ')';
        snprintf(index, sizeof(index), "%u", ordinal);
        if (fvm_object_define_accessor_rooted(context, object, index, get_field, set_field, slot, object) != FVM_OK ||
            (!depth && member < named &&
                fvm_object_define_accessor_rooted(context, object, names[member], get_field, set_field,
                    slot, object) != FVM_OK))
        {
            return 0;
        }
        ordinal++;
        if (!depth)
        {
            member++;
        }
        field = end;
    }
    return ordinal != 0;
}


#include "channel_live_export.inc"

/* EN: Hold a PID grant independently of its containing channel.
 * RU: Удержать выдачу PID независимо от канала, в котором она пришла. */
static int hold_reference(ChannelLive *live)
{
    char path[sizeof(".prog/4294967295/.unibus")];
    const unsigned char *route = live->address + FIELD_ADDRESS;
    uint32_t pid;
    if (live->reference.tag != STYXRPC_VALUE_RETAINED_REF)
    {
        return 1;
    }
    if (!live->set->reverse || live->reference.size != FIELD_ADDRESS + 4U || route[0] < 128)
    {
        return 0;
    }
    pid = (uint32_t)route[0] << 24 | (uint32_t)route[1] << 16 | (uint32_t)route[2] << 8 | route[3];
    snprintf(path, sizeof(path), ".prog/%lu/.unibus", (unsigned long)pid);
    return styxrpc_vfs_open(live->set->reverse, path, STYXRPC_FILE_READ, &live->hold) == STYXRPC_IO_OK;
}

/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_live_decode(FVM_Context *context, FVM_GCRootScope *roots, void *state, const char *type,
    unsigned position, const FVM_SRecord *node, FVM_Value *value)
{
    const FVM_StyxChannelDecode *decode = state;
    size_t size = (size_t)(fvm_styxrpc_type_end(type) - type);
    ChannelLive *live;
    const FVM_SRecord *parent;
    if (!decode || !decode->set || decode->set->references == SIZE_MAX ||
        node->size < FIELD_ADDRESS || node->size > FIELD_GRANT || size >= STYXRPC_MANAGED_SHAPE)
    {
        return 0;
    }
    if (resolve_published(context, decode->set, type, size, node, value))
    {
        styx_trace_ref("flashvm", "import", node->payload + 1, NULL, 0, 0, 0, 1);
        return fvm_gc_roots_add(roots, value) == FVM_OK;
    }
    live = calloc(1, sizeof(*live));
    if (!live)
    {
        return 0;
    }
    fvm_value_undefined(value);
    value->type = FVM_VALUE_OBJECT;
    if (fvm_object_create(context, &value->object) != FVM_OK || fvm_gc_roots_add(roots, value) != FVM_OK ||
        fvm_userdata_attach(context, value->object, live, fvm_styxrpc_channel_live_release) != FVM_OK)
    {
        free(live);
        return 0;
    }
    live->references = 1;
    live->set = decode->set;
    ++live->set->references;
    live->parent = decode->parent;
    live->reference = *node;
    memcpy(live->address, node->payload, node->size);
    parent = decode->live_parent;
    if (node->tag == STYXRPC_VALUE_LIVE_REF && parent && parent->size > FIELD_ADDRESS)
    {
        memcpy(live->address + FIELD_ADDRESS, parent->payload + FIELD_ADDRESS, parent->size - FIELD_ADDRESS);
        live->reference.size = parent->size;
        live->reference.tag = parent->tag;
    }
    live->reference.payload = live->address;
    memcpy(live->type, type, size);
    if (!hold_reference(live) || !define_fields(context, value->object, live, position))
    {
        return 0;
    }
    styx_trace_ref("flashvm", "import", node->payload + 1, NULL, 0, 0, 0, 1);
    return 1;
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_live_encode(FVM_Context *context, void *state, const char *type, unsigned position,
    const FVM_Value *value, unsigned char index, unsigned char *bytes, size_t capacity, size_t *used)
{
    const ChannelLive *live = fvm_styxrpc_channel_live_payload(context, value->object);
    FVM_StyxChannelSend *send = state;
    size_t size = (size_t)(fvm_styxrpc_type_end(type) - type);
    FVM_StyxRemoteChannel issued = {0};
    if (!send || !send->receiver || !send->receiver->set)
    {
        return live ? -1 : 0;
    }
    if (live && (strlen(live->type) != size || memcmp(type, live->type, size)))
    {
        return -1;
    }
    issued.set = live ? live->set : NULL;
    issued.index = live ? live->parent : 0;
    if (!live || !fvm_styxrpc_channels_share_bus(send->receiver, &issued))
    {
        FVM_StyxRpcMovies *movies = fvm_styxrpc_channel_movie(context, send->receiver->set);
        return movies ? publish_ref(movies, send, type, position, value, index, bytes, capacity, used) :
            live ? -1 : 0;
    }
    return fvm_srecord_write_pair(live->reference.tag, &index, 1, live->address + 1,
        live->reference.size - 1, bytes, capacity, used) == FVM_S_OK ? 1 : -1;
}
