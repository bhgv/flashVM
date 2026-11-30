/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep native keys attached to the original Flash objects during reverse field calls.
 * RU: Сопоставлять нативные ключи с исходными объектами Flash при встречных вызовах полей.
 */

#define PUBLISHED_REF_MEMBERS 256U /* Maximum retained object and array keys per published ADT. */

typedef struct PublishedMember
{
    FVM_Object *object; /* Pinned in the issuing movie, including upstream wrappers. */
    unsigned char key[STYXRPC_FIELD_KEY_SIZE]; /* Exact member identity in this reverse route. */
    unsigned position; /* Type position in the issuing declaration. */
    uint32_t length; /* Array extent captured when first published. */
    char type[STYXRPC_MANAGED_SHAPE]; /* Checked type, terminated at the member boundary. */
} PublishedMember;

typedef struct FVM_StyxPublishedRef
{
    struct FVM_StyxPublishedRef *next; /* Owned by the playback movie. */
    FVM_Context *context; /* Owner dispatch thread, borrowed until movie retirement. */
    FVM_StyxChannelSet *set; /* Retained source of metadata and incoming reference routes. */
    size_t parent; /* Exact issuing channel site in set. */
    StyxRpcChannelRef owner; /* Registered root key and callback. */
    uint32_t pid; /* Owned reverse path until explicit withdrawal. */
    StyxRpcServer *server; /* Exact dispatch attachment for a reverse path, NULL for module seeds. */
    size_t count; /* Number of pinned members. */
    size_t holds; /* Read-only retention fids on the exact reverse server. */
    size_t offers; /* Send operations that may still refer to this PID. */
    int acknowledged; /* At least one receiver opened a retention fid. */
    int submitted; /* The wire may have consumed an offer under this PID. */
    PublishedMember members[PUBLISHED_REF_MEMBERS]; /* Stable addresses through callback calls. */
} PublishedRef;

typedef struct FVM_StyxRefOffer
{
    struct FVM_StyxRefOffer *next; /* Owned link in the send operation. */
    PublishedRef *ref; /* Pins the grant until completion of every offered guard. */
    unsigned guards; /* Mask of channel selection branches carrying this reference. */
} RefOffer;


/* EN: Record exact retention opens and clunks on the movie owner's dispatch thread.
 * RU: Учесть открытие и закрытие удерживающих fid в потоке владельца фильма. */
static void published_pin(void *context, int acquired)
{
    PublishedRef *ref = context;
    if (acquired)
    {
        ++ref->holds;
        ref->acknowledged = 1;
    }
    else
    {
        --ref->holds;
    }
}


/* EN: Keep one publication alive throughout encoding, including reentrant getters.
 * RU: Удержать выдачу на время кодирования, включая вложенные вызовы геттеров. */
static int offer_ref(FVM_StyxChannelSend *send, PublishedRef *ref)
{
    RefOffer *offer;
    unsigned bit = 1U << send->guard;
    for (offer = send->offers; offer; offer = offer->next)
    {
        if (offer->ref == ref)
        {
            offer->guards |= bit;
            return 1;
        }
    }
    offer = malloc(sizeof(*offer));
    if (!offer)
    {
        return 0;
    }
    offer->ref = ref;
    offer->guards = bit;
    offer->next = send->offers;
    send->offers = offer;
    ++ref->offers;
    return 1;
}


/* EN: Match already rooted local objects and exact aliases from one upstream bus.
 * RU: Сопоставить удерживаемые локальные объекты и точные алиасы исходной шины. */
static int same_live_object(FVM_Context *context, FVM_Object *a, FVM_Object *b)
{
    const ChannelLive *left, *right;
    if (a == b)
    {
        return 1;
    }
    if (fvm_styxrpc_channel_array(context, a) && fvm_styxrpc_channel_array(context, b))
    {
        void *x = NULL, *y = NULL;
        if (fvm_userdata_get(context, a, &x) == FVM_OK && fvm_userdata_get(context, b, &y) == FVM_OK)
        {
            const ChannelArray *first = x, *second = y;
            left = first->element.owner;
            right = second->element.owner;
            return left->set == right->set && left->parent == right->parent &&
                left->reference.tag == right->reference.tag && left->reference.size == right->reference.size &&
                !memcmp(left->address + FIELD_ADDRESS, right->address + FIELD_ADDRESS,
                    left->reference.size - FIELD_ADDRESS) &&
                !memcmp(first->address, second->address, sizeof(first->address));
        }
        return 0;
    }
    left = fvm_styxrpc_channel_live_payload(context, a);
    right = fvm_styxrpc_channel_live_payload(context, b);
    return left && right && left->set == right->set && left->parent == right->parent &&
        left->reference.tag == right->reference.tag && left->reference.size == right->reference.size &&
        !memcmp(left->address + 1, right->address + 1, left->reference.size - 1U);
}


/* [GC:] EN: Reuse a key for an alias, or pin its original AS object and allocate a fresh key.
 * RU: Повторить ключ алиаса либо удержать исходный объект AS и выдать свежий ключ. */
static PublishedMember *publish_member(PublishedRef *ref, const FVM_Value *value, const char *type, unsigned position)
{
    size_t size = (size_t)(fvm_styxrpc_type_end(type) - type), i;
    PublishedMember *member;
    FVM_Value length;
    uint32_t count = 0;
    if (value->type != FVM_VALUE_OBJECT || !size || size >= STYXRPC_MANAGED_SHAPE)
    {
        return NULL;
    }
    for (i = 0; i < ref->count; ++i)
    {
        member = ref->members + i;
        if (strlen(member->type) == size && !memcmp(member->type, type, size) &&
            same_live_object(ref->context, member->object, value->object))
        {
            return member;
        }
    }
    if (ref->count == PUBLISHED_REF_MEMBERS)
    {
        return NULL;
    }
    if (*type == 'a')
    {
        if (fvm_object_get(ref->context, value->object, "length", &length) != FVM_OK ||
            length.type != FVM_VALUE_NUMBER || !(length.number >= 0 && length.number <= INT32_MAX) ||
            (double)(uint32_t)length.number != length.number)
        {
            return NULL;
        }
        count = (uint32_t)length.number;
    }
    member = ref->members + ref->count;
    if (!fvm_port_secure_random(member->key, sizeof(member->key)) ||
        fvm_gc_pin(ref->context, value->object) != FVM_OK)
    {
        return NULL;
    }
    member->object = value->object;
    member->position = position;
    member->length = count;
    memcpy(member->type, type, size);
    member->type[size] = 0;
    ++ref->count;
    return member;
}


/* EN: Find a previously issued member by its opaque key.
 * RU: Найти выданный член по непрозрачному ключу. */
static PublishedMember *published_member(PublishedRef *ref, const unsigned char *key)
{
    size_t i;
    for (i = 0; i < ref->count; ++i)
    {
        if (!memcmp(ref->members[i].key, key, STYXRPC_FIELD_KEY_SIZE))
        {
            return ref->members + i;
        }
    }
    return NULL;
}


/* EN: Associate a republished capability with its upstream route in diagnostics.
 * RU: Связать повторно выданное полномочие с исходным маршрутом в диагностике. */
static void trace_publication(FVM_Context *context, const PublishedMember *member)
{
    const ChannelLive *source = fvm_styxrpc_channel_live_payload(context, member->object);
    styx_trace_ref("flashvm", source ? "relay" : "issue", member->key, source ? source->address + 1 : NULL,
        0, 0, 0, 1);
}


/* [GC:] EN: Encode child references relative to the same durable service.
 * RU: Кодировать дочерние ссылки относительно той же удерживаемой службы. */
static int publish_child(FVM_Context *context, void *state, const char *type, unsigned position,
    const FVM_Value *value, unsigned char index, unsigned char *bytes, size_t capacity, size_t *used)
{
    PublishedMember *member = publish_member(state, value, type, position);
    if (!member || fvm_srecord_write_pair(STYXRPC_VALUE_LIVE_REF, &index, 1, member->key,
            sizeof(member->key), bytes, capacity, used) != FVM_S_OK)
    {
        return -1;
    }
    trace_publication(context, member);
    return 1;
}


/* [GC:] EN: Resolve our own relative keys or use the authorized incoming route.
 * RU: Разрешить свой относительный ключ либо воспользоваться допущенным входным маршрутом. */
static int receive_child(FVM_Context *context, FVM_GCRootScope *roots, void *state, const char *type,
    unsigned position, const FVM_SRecord *node, FVM_Value *out)
{
    PublishedRef *ref = state;
    if (node->tag == STYXRPC_VALUE_LIVE_REF && node->size == FIELD_ADDRESS)
    {
        PublishedMember *member = published_member(ref, node->payload + 1);
        size_t size = (size_t)(fvm_styxrpc_type_end(type) - type);
        if (!member || strlen(member->type) != size || memcmp(member->type, type, size))
        {
            return 0;
        }
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = member->object;
        return fvm_gc_roots_add(roots, out) == FVM_OK;
    }
    {
        FVM_StyxChannelDecode decode = {0};
        decode.set = ref->set;
        decode.parent = ref->parent;
        return fvm_styxrpc_channel_live_decode(context, roots, &decode, type, position, node, out);
    }
}


#include "channel_live_export_fields.inc"


/* [GC:] EN: Revoke the grant before releasing traced native pins and its source lease.
 * RU: Отозвать выдачу до снятия корней и аренды источника. */
static void retire_published(void *context)
{
    PublishedRef *ref = context;
    size_t i;
    if (ref->pid)
    {
        styxrpc_program_server_revoke(ref->server, ref->pid);
    }
    for (i = 0; i < ref->count; ++i)
    {
        fvm_gc_unpin(ref->context, ref->members[i].object);
    }
    fvm_styxrpc_channel_set_release(ref->set, 0);
    free(ref);
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
void fvm_styxrpc_channel_retire_refs(FVM_StyxRpcMovies *movies)
{
    while (movies && movies->live_refs)
    {
        PublishedRef *ref = movies->live_refs;
        movies->live_refs = ref->next;
        retire_published(ref);
    }
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
void fvm_styxrpc_channel_collect_refs(FVM_StyxRpcMovies *movies)
{
    PublishedRef **link;
    if (!movies)
    {
        return;
    }
    link = &movies->live_refs;
    while (*link)
    {
        PublishedRef *ref = *link;
        if (!ref->offers && !ref->holds && (ref->acknowledged || !ref->submitted))
        {
            *link = ref->next;
            retire_published(ref);
        }
        else
        {
            link = &ref->next;
        }
    }
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
void fvm_styxrpc_channel_finish_send(FVM_StyxChannelSend *send, unsigned possible)
{
    while (send->offers)
    {
        RefOffer *offer = send->offers;
        send->offers = offer->next;
        offer->ref->submitted |= (offer->guards & possible) != 0;
        --offer->ref->offers;
        free(offer);
    }
    fvm_styxrpc_channel_collect_refs(send->movie);
}


/* [GC:] EN: Issue a retained grant or reuse the same publication for another send.
 * RU: Выдать удерживаемый ключ либо повторить прежнюю выдачу для новой отправки. */
static int publish_ref(FVM_StyxRpcMovies *movies, FVM_StyxChannelSend *send,
    const char *type, unsigned position, const FVM_Value *value, unsigned char index,
    unsigned char *bytes, size_t capacity, size_t *used)
{
    size_t size = (size_t)(fvm_styxrpc_type_end(type) - type);
    PublishedRef *ref;
    PublishedMember *root;
    const FVM_StyxRemoteChannel *receiver = send->receiver;
    send->movie = movies;
    fvm_styxrpc_channel_collect_refs(movies);
    for (ref = movies->live_refs; ref; ref = ref->next)
    {
        root = ref->members;
        if (ref->server == receiver->set->publisher && root->object == value->object && strlen(root->type) == size && !memcmp(root->type, type, size))
        {
            return styxrpc_channel_ref(ref->server, &ref->owner, index, bytes, capacity, used, &ref->pid) ==
                STYXRPC_OK && offer_ref(send, ref) ? 1 : -1;
        }
    }
    if (receiver->set->references == SIZE_MAX)
    {
        return -1;
    }
    ref = calloc(1, sizeof(*ref));
    if (!ref)
    {
        return -1;
    }
    ref->context = movies->context;
    ref->server = receiver->set->publisher;
    ref->set = receiver->set;
    ++ref->set->references;
    ref->parent = receiver->index;
    root = publish_member(ref, value, type, position);
    if (root)
    {
        memcpy(ref->owner.key, root->key, sizeof(ref->owner.key));
        ref->owner.context = ref;
        ref->owner.access = access_published;
        ref->owner.pin = published_pin;
        if (styxrpc_channel_ref(ref->server, &ref->owner, index, bytes, capacity, used, &ref->pid) == STYXRPC_OK &&
            offer_ref(send, ref))
        {
            ref->next = movies->live_refs;
            movies->live_refs = ref;
            trace_publication(movies->context, root);
            return 1;
        }
    }
    retire_published(ref);
    return -1;
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_fields_init(FVM_Context *context, StyxRpcChannelOutput *output)
{
    PublishedRef *ref = output->fields.context;
    if (!ref)
    {
        FVM_StyxRpcMovies *movies = fvm_styxrpc_channel_movie(context, NULL);
        ref = calloc(1, sizeof(*ref));
        if (!ref)
        {
            return 0;
        }
        ref->context = context;
        ref->set = fvm_styxrpc_channel_set_create(NULL, movies ? movies->session : NULL, NULL, 5000U);
        if (!ref->set)
        {
            free(ref);
            return 0;
        }
        output->fields.context = ref;
        ref->set->publisher = movies ? movies->reverse : NULL;
        output->fields.access = access_published;
        output->release_fields = retire_published;
    }
    return 1;
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_seed_ref(FVM_Context *context, StyxRpcChannelOutput *output, const char *type,
    unsigned position, const FVM_Value *value, unsigned char index, unsigned char *bytes, size_t capacity, size_t *used)
{
    return fvm_styxrpc_channel_fields_init(context, output) ?
        publish_child(context, output->fields.context, type, position, value, index, bytes, capacity, used) : -1;
}


/* [GC:] EN/RU: See channel_private.h. / См. channel_private.h. */
int fvm_styxrpc_channel_seed_decode(FVM_Context *context, FVM_GCRootScope *roots, void *state, const char *type,
    unsigned position, const FVM_SRecord *node, FVM_Value *out)
{
    StyxRpcChannelOutput *output = state;
    return output->fields.context && receive_child(context, roots, output->fields.context, type, position, node, out);
}


/* [GC:] EN: Restore the actual AS identity when one of our grants comes back.
 * RU: Восстановить исходную идентичность AS при возврате выданной ссылки. */
static int resolve_published(FVM_Context *context, FVM_StyxChannelSet *set, const char *type, size_t size,
    const FVM_SRecord *node, FVM_Value *out)
{
    FVM_StyxRpcMovies *movies = fvm_styxrpc_channel_movie(context, set);
    PublishedRef *ref;
    const unsigned char *route;
    uint32_t pid;
    if (!movies || node->tag != STYXRPC_VALUE_RETAINED_REF || node->size != FIELD_ADDRESS + 4U)
    {
        return 0;
    }
    route = node->payload + FIELD_ADDRESS;
    pid = (uint32_t)route[0] << 24 | (uint32_t)route[1] << 16 | (uint32_t)route[2] << 8 | route[3];
    for (ref = movies->live_refs; ref; ref = ref->next)
    {
        if (ref->server == set->publisher && ref->pid == pid)
        {
            PublishedMember *member = published_member(ref, node->payload + 1);
            if (member && strlen(member->type) == size && !memcmp(type, member->type, size))
            {
                fvm_value_undefined(out);
                out->type = FVM_VALUE_OBJECT;
                out->object = member->object;
                return 1;
            }
            break;
        }
    }
    return 0;
}
