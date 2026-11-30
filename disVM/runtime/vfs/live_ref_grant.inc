/* Copyright (c) 2026 bhgv
 * EN: Bind live references to exact module or reverse publications.
 * RU: Привязать живые ссылки к точным публикациям модуля или встречного дерева.
 */


/* EN: Append the route address to the graph index and object key.
 * RU: Дописать адрес маршрута к индексу графа и ключу объекта. */
static int write_live_grant(const unsigned char *address, const DVM_GrantIdentity *identity, int retained,
    void *bytes, size_t capacity, size_t *size)
{
    unsigned char route[STYX_CHANNEL_EXPORT_TOKEN_SIZE];
    size_t extent = sizeof(route);
    if (identity->pid)
    {
        uint32_t pid = identity->pid;
        route[0] = pid >> 24;
        route[1] = pid >> 16;
        route[2] = pid >> 8;
        route[3] = pid;
        extent = 4;
    }
    else
    {
        memcpy(route, identity->token, extent);
    }
    unsigned long tag = identity->pid && retained ? STYX_MANAGED_RETAINED_REF_TAG : STYX_MANAGED_LIVE_GRANT_TAG;
    return fvm_srecord_write_pair(tag, address, STYX_CHANNEL_FIELD_ADDRESS_SIZE,
        route, extent, bytes, capacity, size) == FVM_S_OK ? 1 : -1;
}


/* [GC:] EN: Resolve a returned grant or import it on the exact known peer route.
 * RU: Разрешить возврат выдачи либо принять её с точного известного маршрута. */
static void *decode_grant(DVM_CallChannels *channels, const char *shape, const FVM_SRecord *record)
{
    const unsigned char *key = record->payload + 1;
    const unsigned char *route = record->payload + STYX_CHANNEL_FIELD_ADDRESS_SIZE;
    size_t length = record->size - STYX_CHANNEL_FIELD_ADDRESS_SIZE;
    DVM_LiveRef candidate = {.granted = 1, .retained = record->tag == STYX_MANAGED_RETAINED_REF_TAG,
        .scope = message_scope(channels)};
    if (length == 4 && route[0] >= 128)
    {
        candidate.identity.pid = (uint32_t)route[0] << 24 | (uint32_t)route[1] << 16 |
            (uint32_t)route[2] << 8 | route[3];
    }
    else if (!candidate.retained && length == STYX_CHANNEL_EXPORT_TOKEN_SIZE)
    {
        candidate.has_token = 1;
        memcpy(candidate.identity.token, route, length);
        memcpy(candidate.token, route, length);
    }
    else
    {
        return NULL;
    }

    void *object = dvm_returned_lease_original_ref(exports_for_message(channels), shape, &candidate.identity, key);
    if (object)
    {
        return object;
    }
    if (candidate.identity.pid)
    {
        DVM_Provider *reverse = channels->reverse;
        DVM_Provider *borrowed_call = reverse ? NULL : dvm_provider_styx_caller_root(channels->live_peer);
        if (!reverse)
        {
            reverse = borrowed_call;
        }
        DVM_Provider *target = reverse ? dvm_channel_grant_capture(reverse, candidate.identity.pid) : NULL;
        dvm_provider_release(borrowed_call);
        candidate.peer = target;
        object = decode_proxy(shape, key, &candidate);
        dvm_provider_release(target);
        return object;
    }
    candidate.lease = channels->imports ? channels->imports->lease : NULL;
    candidate.peer = candidate.lease ? dvm_returned_lease_endpoint(candidate.lease) : channels->forward;
    return decode_proxy(shape, key, &candidate);
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
void *dvm_live_ref_decode(DVM_CallChannels *channels, const char *shape, const FVM_SRecord *record)
{
    if (!channels || record->size < STYX_CHANNEL_FIELD_ADDRESS_SIZE)
    {
        return NULL;
    }
    if (record->tag == STYX_MANAGED_LIVE_GRANT_TAG || record->tag == STYX_MANAGED_RETAINED_REF_TAG)
    {
        return decode_grant(channels, shape, record);
    }
    if (record->tag != STYX_MANAGED_LIVE_REF_TAG || record->size != STYX_CHANNEL_FIELD_ADDRESS_SIZE)
    {
        return NULL;
    }
    const unsigned char *key = record->payload + 1;
    if (channels->live_fields)
    {
        return dvm_live_fields_original(channels->live_fields, shape, key);
    }
    DVM_LiveRef candidate = {.peer = channels->live_peer, .scope = channels->message, .lease = channels->persistent};
    if (channels->live_token)
    {
        candidate.has_token = 1;
        memcpy(candidate.token, channels->live_token, sizeof(candidate.token));
    }
    return decode_proxy(shape, key, &candidate);
}
