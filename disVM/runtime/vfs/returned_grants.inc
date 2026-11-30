/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish lease-scoped message channels on the existing reverse Styx session.
 * RU: Публикация каналов из сообщений в существующей встречной сессии Styx.
 */


/* EN: Reserve reverse-only identities above the signed range of guest PIDs.
 * RU: Резервировать встречные идентификаторы за пределами знаковых PID. */
static uint32_t next_grant_pid = UINT32_C(0x80000000); /* Monotonic across sessions. */


static unsigned char grant_graph_locked; /* Serializes bounded traversal and adjacency changes. */


/* EN: Take the process-wide native dependency lock without a managed safepoint.
 * RU: Захватить общий нативный замок зависимостей без перехода через safe point. */
static void lock_grant_graph(void)
{
    while (__atomic_test_and_set(&grant_graph_locked, __ATOMIC_ACQUIRE))
    {
        fvm_port_thread_sleep_us(1);
    }
}


/* EN: Release after the adjacency update or validation completes.
 * RU: Отпустить после проверки или обновления зависимостей. */
static void unlock_grant_graph(void)
{
    __atomic_clear(&grant_graph_locked, __ATOMIC_RELEASE);
}


/* EN: Reject a route back to target, conservatively bounding search work.
 * The graph is locked and every edge pins its target through the original proxy.
 * RU: Отклонить путь обратно к target, ограничив работу обхода.
 * Граф закрыт замком. Каждое ребро удерживает цель через исходный прокси. */
static int acyclic_grant(const DVM_ReturnedLease *source, const DVM_ReturnedLease *target,
    unsigned *budget)
{
    if (!source)
    {
        return 1;
    }
    if (source == target || !*budget)
    {
        return 0;
    }
    --*budget;
    for (size_t i = 0; i < source->grant_count; i++)
    {
        if (!acyclic_grant(source->grants[i].source, target, budget))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Stop a private pump, revoke its published tree and retire its object pin.
 * RU: Остановить частную службу, отозвать её дерево и снять ссылку на объект. */
static void retire_grant(ReturnedGrant *grant, int keep_pump)
{
    if (!keep_pump)
    {
        dvm_cancel_request(grant->cancel);
#ifdef DVM_TERMINAL_LAUNCH
        styxchannel_export_revoke(grant->control);
#endif
    }
    dvm_provider_release(grant->control);
    if (grant->publication)
    {
        grant->binding.end(grant->binding.state, grant->publication);
    }
    dvm_provider_release(grant->tree);
    dvm_cancel_release(grant->cancel);
    if (grant->root.object)
    {
        /* Managed tickets enqueue retirement from native or collector threads. */
        DVM_OwnerTransfer root = grant->root;
        grant->root = (DVM_OwnerTransfer){0};
        root.ops->drop(root.object);
    }
}


/* EN: Release the publisher's or pump's pin after its own cleanup.
 * RU: Снять удержание публикатора или службы после их частей очистки. */
static void release_fields(ReturnedFields *fields)
{
    if (fields && !__atomic_sub_fetch(&fields->refs, 1, __ATOMIC_ACQ_REL))
    {
        dvm_live_fields_destroy(fields->objects);
        dvm_cancel_release(fields->cancel);
        dvm_provider_release(fields->provider);
        dvm_provider_release(fields->endpoint);
        free(fields);
    }
}


/* EN: Remove the exact native publication when its pump exits.
 * RU: Снять точную нативную публикацию при завершении службы. */
static void retire_fields(void *state)
{
    ReturnedFields *fields = state;
    retire_grant(&fields->route, 0);
    release_fields(fields);
}


/* EN: Unlink a last-owner lease from the graph before retiring its pinned edges.
 * RU: Снять аренду последнего владельца с графа перед освобождением её рёбер. */
static void retire_grants(DVM_ReturnedLease *lease)
{
    lock_grant_graph();
    size_t count = lease->grant_count;
    lease->grant_count = 0;
    unlock_grant_graph();
    for (size_t i = 0; i < count; i++)
    {
        retire_grant(&lease->grants[i], 0);
    }
    free(lease->grants);
    if (lease->fields)
    {
        if (lease->fields->route.identity.pid)
        {
            dvm_channel_bus_detach(lease->fields->bus);
        }
        else if (!lease->borrowed)
        {
            dvm_cancel_request(lease->fields->cancel);
        }
        release_fields(lease->fields);
    }
}


/* EN: Allocate one nonreusable native identity. Zero signals exhaustion.
 * RU: Выделить непереиспользуемый нативный идентификатор. Ноль означает исчерпание. */
static uint32_t grant_pid(void)
{
    uint32_t next = __atomic_load_n(&next_grant_pid, __ATOMIC_RELAXED);
    while (next != UINT32_MAX)
    {
        if (__atomic_compare_exchange_n(&next_grant_pid, &next, next + 1, 1,
                __ATOMIC_RELAXED, __ATOMIC_RELAXED))
        {
            return next;
        }
    }
    return 0;
}


/* EN: Publish a reverse PID tree and prepare the mounted route for peer grants.
 * RU: Выдать встречное дерево PID и подготовить маршрут для выдач партнёра. */
static int publish_reverse(DVM_ReturnedLease *lease, ReturnedGrant *grant,
    DVM_Provider *provider, DVM_ChannelTransport *transport)
{
    if (!dvm_provider_caller_binding(lease->endpoint, &grant->binding))
    {
        return 0;
    }
    grant->identity.pid = grant_pid();
    grant->cancel = grant->identity.pid ? dvm_cancel_create() : NULL;
    DVM_ProgramView entry = {.pid = grant->identity.pid, .unibus = provider};
    grant->tree = grant->cancel ? dvm_program_view(&entry, 1) : NULL;
    grant->publication = grant->tree ? grant->binding.begin(grant->binding.state,
        lease->endpoint, grant->tree, grant->identity.pid) : NULL;
    transport->forward = lease->endpoint;
    return grant->publication != NULL;
}


/* EN: Publish a child control in the same module and prepare the reverse route.
 * RU: Выдать дочернее управление тому же модулю и подготовить встречный маршрут. */
static int publish_module(DVM_ReturnedLease *lease, ReturnedGrant *grant,
    DVM_Provider *provider, DVM_ChannelTransport *transport)
{
#ifdef DVM_TERMINAL_LAUNCH
    grant->control = styxchannel_export_child(lease->publication);
    grant->cancel = styxchannel_export_cancel(grant->control);
    transport->reverse = lease->reverse;
    transport->control = grant->control;
    transport->revoke = 1;
    return grant->cancel && styxchannel_export_token(grant->control, grant->identity.token) &&
        styxchannel_export_publish(grant->control, provider);
#else
    (void)lease;
    (void)grant;
    (void)provider;
    (void)transport;
    return 0;
#endif
}


#include "returned_field_service.inc"


/* [GC:] EN: Root the original and publish one independent pump in either direction.
 * The active Dis resident lends its channel, and cleanup rolls back partial publication.
 * RU: Укоренить исходный канал и опубликовать свою службу в нужном направлении.
 * Текущий поток заимствует канал. При отказе снять частичную публикацию. */
static int start_grant(DVM_ReturnedLease *lease, ReturnedGrant *grant,
    void *object, const char *type, int field)
{
    grant->original = object;
    int valid = dvm_managed_owner_capture(object, &grant->root);
    if (field)
    {
        grant->source = dvm_live_ref_lease(object);
        const char *end = styxshape_end(type);
        valid = valid && end && end - type <= STYX_SHAPE_MAX;
        if (valid)
        {
            memcpy(grant->schema.shape, type, (size_t)(end - type));
        }
        return valid;
    }
    DVM_CallChannels channels = {0};
    unsigned char record[32];
    size_t used;
    grant->source = dvm_call_channel_is_proxy(object) ? dvm_returned_proxy_lease(object) : NULL;
    valid = valid && dvm_call_channel_encode(&channels, type, object, record, sizeof(record), &used) &&
        channels.count == 1;
    grant->schema = channels.schemas[0];
    DVM_ChannelBus *bus = NULL;
    DVM_Provider *provider = valid ? dvm_channel_bus_create(channels.schemas, channels.count, &bus) : NULL;
    DVM_ChannelTransport transport = {0};
    if (provider)
    {
        dvm_channel_bus_allow_grants(bus);
        valid = !lease->live_fields || dvm_live_fields_enable(&channels, bus);
        valid = valid && (lease->publication ? publish_module(lease, grant, provider, &transport) :
            publish_reverse(lease, grant, provider, &transport));
        valid = valid && dvm_result_channels_start(&channels, bus, provider, grant->cancel, &transport);
    }
    else
    {
        valid = 0;
    }
    dvm_provider_release(provider);
    dvm_call_channels_release(&channels);
    return valid;
}


/* EN: Grow recorded dependencies under both the lease and graph locks.
 * RU: Увеличить журнал зависимостей под замками аренды и графа. */
static int reserve_grant(DVM_ReturnedLease *lease)
{
    if (lease->grant_count < lease->grant_capacity)
    {
        return 1;
    }
    if (lease->grant_capacity > SIZE_MAX / sizeof(*lease->grants) / 2)
    {
        return 0;
    }
    size_t capacity = lease->grant_capacity ? lease->grant_capacity * 2 : DVM_CHANNEL_BUS_SLOTS;
    ReturnedGrant *entries = realloc(lease->grants, capacity * sizeof(*entries));
    if (!entries)
    {
        return 0;
    }
    lease->grants = entries;
    lease->grant_capacity = capacity;
    return 1;
}


/* EN: Find a reused original or a free entry in the lease's locked grant table.
 * RU: Найти повторный оригинал или свободную запись в закрытой таблице аренды. */
static size_t grant_slot(const DVM_ReturnedLease *lease, const void *object)
{
    size_t slot = 0;
    while (slot < lease->grant_count && lease->grants[slot].original != object)
    {
        slot++;
    }
    return slot;
}


/* [GC:] EN: Prepare a grant and publish it only if its native dependency is acyclic.
 * RU: Подготовить выдачу и опубликовать её, лишь если нативная зависимость ациклична. */
static int lease_grant(DVM_ReturnedLease *lease, void *object, const char *type,
    const char *shape, int field, ReturnedGrant *out)
{
    ReturnedGrant prepared = {0};
    fvm_port_sync_lock(lease->lock);
    size_t slot = grant_slot(lease, object);
    int needs_grant = slot == lease->grant_count && (field || lease->channel_count < DVM_CHANNEL_BUS_SLOTS);
    fvm_port_sync_unlock(lease->lock);
    int started = needs_grant && start_grant(lease, &prepared, object, type, field);
    fvm_port_sync_lock(lease->lock);
    slot = grant_slot(lease, object);
    if (started && slot == lease->grant_count && (field || lease->channel_count < DVM_CHANNEL_BUS_SLOTS))
    {
        unsigned budget = 128;
        lock_grant_graph();
        if (acyclic_grant(prepared.source, lease, &budget) && reserve_grant(lease))
        {
            lease->grants[lease->grant_count++] = prepared;
            lease->channel_count += !field;
            prepared = (ReturnedGrant){0};
        }
        unlock_grant_graph();
    }
    int valid = slot < lease->grant_count && ((lease->grants[slot].schema.key == 0) == field) &&
        !strcmp(lease->grants[slot].schema.shape, shape);
    if (valid)
    {
        *out = lease->grants[slot];
    }
    fvm_port_sync_unlock(lease->lock);
    retire_grant(&prepared, 0);
    return valid;
}


/* EN/RU: See returned_proxy.h. / См. returned_proxy.h. */
int dvm_returned_lease_grant(DVM_ReturnedLease *lease, Channel *channel,
    const char *type, DVM_GrantIdentity *identity, uint32_t *key)
{
    char shape[STYX_SHAPE_MAX + 1];
    ReturnedGrant grant;
    if ((!lease->token_set && !lease->publication) || !dvm_channel_value_shape(type, shape) ||
        !lease_grant(lease, channel, type, shape, 0, &grant))
    {
        return 0;
    }
    *identity = grant.identity;
    *key = grant.schema.key | (grant.schema.unbuffered ? UINT32_C(0x80000000) : 0);
    return 1;
}


/* EN/RU: See returned_proxy.h. / См. returned_proxy.h. */
int dvm_returned_lease_grant_ref(DVM_ReturnedLease *lease, void *object, const char *type,
    DVM_GrantIdentity *identity, unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE])
{
    const char *end = styxshape_end(type);
    if (!dvm_returned_lease_live(lease) || !end || end - type > STYX_SHAPE_MAX)
    {
        return 0;
    }
    char shape[STYX_SHAPE_MAX + 1] = {0};
    memcpy(shape, type, (size_t)(end - type));
    ReturnedGrant grant;
    if (!lease_grant(lease, object, type, shape, 1, &grant))
    {
        return 0;
    }
    ReturnedFields *fields = field_publication(lease);
    if (!fields || !dvm_live_fields_export(fields->objects, object, type, key))
    {
        return 0;
    }
    *identity = fields->route.identity;
    return 1;
}


/* EN/RU: See returned_proxy.h. / См. returned_proxy.h. */
void *dvm_returned_lease_original_ref(DVM_ReturnedLease *lease, const char *type,
    const DVM_GrantIdentity *identity, const unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE])
{
    if (!lease)
    {
        return NULL;
    }
    fvm_port_sync_lock(lease->lock);
    ReturnedFields *fields = lease->fields;
    fvm_port_sync_unlock(lease->lock);
    return fields && dvm_grant_identity_equal(&fields->route.identity, identity) ?
        dvm_live_fields_original(fields->objects, type, key) : NULL;
}


/* EN/RU: See returned_proxy.h. / См. returned_proxy.h. */
Channel *dvm_returned_lease_original(DVM_ReturnedLease *lease, const DVM_GrantIdentity *identity,
    const DVM_ChannelSchema *schema)
{
    Channel *result = NULL;
    fvm_port_sync_lock(lease->lock);
    for (size_t i = 0; i < lease->grant_count; i++)
    {
        const ReturnedGrant *grant = &lease->grants[i];
        if (dvm_grant_identity_equal(&grant->identity, identity) && grant->schema.key == schema->key &&
            grant->schema.unbuffered == schema->unbuffered && !strcmp(grant->schema.shape, schema->shape))
        {
            Channel *channel = grant->original;
            if (dvm_refcount_retain_u(&D2H(channel)->ref) == DVM_REFCOUNT_LIVE)
            {
                result = channel;
                Setmark(D2H(result));
            }
            break;
        }
    }
    fvm_port_sync_unlock(lease->lock);
    return result;
}
