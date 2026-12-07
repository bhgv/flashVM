/* Copyright (c) 2026 bhgv
 * EN: Issue, join and inspect private channels on the named service's existing FIFO.
 * RU: Создавать, подключать и проверять частные каналы в общей очереди службы.
 */

/* EN: Read one complete big-endian UInt32 from the request body.
 * RU: Прочитать целое UInt32 из тела запроса в порядке старшим байтом вперёд. */
static uint32_t private_count(const unsigned char *body)
{
    return ((uint32_t)body[0] << 24) | ((uint32_t)body[1] << 16) | ((uint32_t)body[2] << 8) | body[3];
}


/* EN: Put a count in an already allocated four-byte reply field.
 * RU: Записать счётчик в выделенное поле ответа длиной четыре байта. */
static void put_count(unsigned char *body, uint32_t count)
{
    for (size_t i = STYXRPC_CHANNEL_COUNT_BYTES; i; --i)
    {
        body[i - 1] = (unsigned char)count;
        count >>= 8;
    }
}


/* EN: Allocate one private enrollment or join by an exact live token. No VFS claim.
 * RU: Выдать частный fid либо подключить по точному живому жетону. Без привязки VFS. */
static int enroll_private(StyxRpcNamedEndpoint *endpoint, unsigned operation)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    NamedChannel *channel = NULL;
    unsigned char *reply = NULL;
    pthread_mutex_lock(&registry->names_lock);
    if (operation == STYXRPC_CHANNEL_JOIN)
    {
        for (channel = registry->names; channel; channel = channel->next)
        {
            if (!channel->path[0] && !memcmp(channel->token, endpoint->frame.body, sizeof(channel->token)))
            {
                break;
            }
        }
        if (channel && channel->participants == UINT32_MAX)
        {
            channel = NULL;
        }
    }
    else if (registry->entropy && registry->channel_serial != UINT64_MAX)
    {
        channel = calloc(1, sizeof(*channel));
        reply = malloc(STYXRPC_CHANNEL_TOKEN);
        if (channel && reply && registry->entropy(registry->entropy_state, channel->token, STYXRPC_CELL_NONCE))
        {
            uint64_t serial = ++registry->channel_serial;
            for (size_t i = sizeof(channel->token); i > STYXRPC_CELL_NONCE; --i)
            {
                channel->token[i - 1] = (unsigned char)serial;
                serial >>= 8;
            }
            memcpy(reply, channel->token, sizeof(channel->token));
            channel->slots = private_count(endpoint->frame.body);
            channel->next = registry->names;
            registry->names = channel;
        }
        else
        {
            free(channel);
            free(reply);
            channel = NULL;
            reply = NULL;
        }
    }
    if (channel)
    {
        ++channel->participants;
        endpoint->channel = channel;
    }
    pthread_mutex_unlock(&registry->names_lock);
    free(endpoint->frame.body);
    endpoint->frame.body = reply;
    endpoint->frame.length = reply ? STYXRPC_CHANNEL_TOKEN : 0;
    if (reply)
    {
        pthread_mutex_lock(&registry->lock);
        ready(endpoint);
        pthread_mutex_unlock(&registry->lock);
    }
    return channel != NULL;
}


/* EN: Inspect this endpoint's FIFO, or change its limit without discarding frames.
 * RU: Получить состояние очереди либо изменить предел, сохранив принятые кадры. */
static int private_control(StyxRpcNamedEndpoint *endpoint, unsigned operation)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    NamedChannel *channel = endpoint->channel;
    pthread_mutex_lock(&registry->lock);
    if (operation == STYXRPC_CHANNEL_CAPACITY)
    {
        channel->slots = private_count(endpoint->frame.body);
        release_frame(&registry->cells, &endpoint->frame);
        while (channel->head && channel->head->pending == STYXRPC_NAMED_WRITE &&
            buffer_room(channel) && buffer_reserve(channel))
        {
            StyxRpcNamedEndpoint *writer = channel->head;
            unlink_waiter(channel, writer);
            buffer_write(channel, writer);
        }
    }
    else
    {
        unsigned char *counts = malloc(STYXRPC_CHANNEL_STATE_BYTES);
        if (!counts)
        {
            pthread_mutex_unlock(&registry->lock);
            return 0;
        }
        uint32_t sends = 0, receives = 0;
        for (const StyxRpcNamedEndpoint *waiter = channel->head; waiter; waiter = waiter->next)
        {
            if (waiter->pending == STYXRPC_NAMED_WRITE)
            {
                ++sends;
            }
            else
            {
                ++receives;
            }
        }
        release_frame(&registry->cells, &endpoint->frame);
        endpoint->frame.body = counts;
        endpoint->frame.length = STYXRPC_CHANNEL_STATE_BYTES;
        put_count(counts, channel->count);
        put_count(counts + STYXRPC_CHANNEL_COUNT_BYTES, sends);
        put_count(counts + 2U * STYXRPC_CHANNEL_COUNT_BYTES, receives);
        ready(endpoint);
    }
    pthread_mutex_unlock(&registry->lock);
    return 1;
}
