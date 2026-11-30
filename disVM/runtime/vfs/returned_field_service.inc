/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep one publication and one field table per issuing lease.
 * RU: Удерживать одну публикацию и таблицу полей на выдающую аренду.
 */


/* [GC:] EN: Prepare one private field service. The caller owns its first pin.
 * RU: Подготовить закрытую службу полей. Вызывающий владеет первым удержанием. */
static ReturnedFields *start_field_publication(DVM_ReturnedLease *lease)
{
    ReturnedFields *fields = calloc(1, sizeof(*fields));
    if (!fields)
    {
        return NULL;
    }
    fields->refs = 1;
    fields->endpoint = dvm_provider_retain(lease->endpoint) ? lease->endpoint : NULL;
    fields->provider = fields->endpoint ? dvm_channel_bus_create(NULL, 0, &fields->bus) : NULL;
    DVM_CallChannels channels = {0};
    DVM_ChannelTransport transport = {0};
    int ready = fields->provider && dvm_live_fields_enable(&channels, fields->bus);
    ready = ready && (lease->publication ? publish_module(lease, &fields->route, fields->provider, &transport) :
        publish_reverse(lease, &fields->route, fields->provider, &transport));
    ready = ready && dvm_cancel_retain(fields->route.cancel);
    if (ready)
    {
        fields->cancel = fields->route.cancel;
        fields->objects = dvm_live_fields_share(channels.live_fields);
        fields->refs++;
        transport.revoke = 0;
        transport.retire = retire_fields;
        transport.retire_state = fields;
        ready = dvm_result_channels_start(&channels, fields->bus, fields->provider, fields->route.cancel, &transport);
    }
    else
    {
        retire_grant(&fields->route, 0);
    }
    dvm_call_channels_release(&channels);
    if (!ready)
    {
        release_fields(fields);
        return NULL;
    }
    return fields;
}


/* [GC:] EN: Return the installed publication while the lease is retained.
 * Resolve concurrent startup by canceling the unused, independently owned pump.
 * RU: Вернуть публикацию при удерживаемой аренде. При одновременном запуске
 * отменить лишнюю службу с независимым удержанием. */
static ReturnedFields *field_publication(DVM_ReturnedLease *lease)
{
    fvm_port_sync_lock(lease->lock);
    ReturnedFields *current = lease->fields;
    fvm_port_sync_unlock(lease->lock);
    if (current)
    {
        return current;
    }
    ReturnedFields *prepared = start_field_publication(lease);
    fvm_port_sync_lock(lease->lock);
    if (!lease->fields)
    {
        lease->fields = prepared;
        prepared = NULL;
    }
    current = lease->fields;
    fvm_port_sync_unlock(lease->lock);
    if (prepared)
    {
        dvm_cancel_request(prepared->cancel);
        release_fields(prepared);
    }
    return current;
}
