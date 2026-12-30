/* Copyright (c) 2026 bhgv
 * EN: Strict little-endian DQP1 status codec.
 * RU: Строгий little-endian кодек статуса DQP1.
 */
#include "styxrpc/pcm_queue.h"
#include <string.h>

/* EN: Validate all bounds before using wire counts.
 * RU: Проверить все границы до использования размеров из протокола. */
static int valid(const StyxRpcPcmQueueStatus *s)
{
    return s && s->rate >= 8000 && s->rate <= 192000 &&
        (s->channels == 1 || s->channels == 2) &&
        !(s->flags & ~STYXRPC_PCM_QUEUE_PAUSED) &&
        s->capacity_frames && s->capacity_frames <= STYXRPC_PCM_QUEUE_MAX_FRAMES &&
        s->queued_frames <= s->capacity_frames &&
        s->staged_bytes <= STYXRPC_PCM_QUEUE_BLOCK && s->staged_bytes <= s->position &&
        s->position <= STYXRPC_PCM_QUEUE_COMMIT;
}

/* EN: Store a little-endian integer in n bytes.
 * RU: Записать little-endian целое в n байт. */
static void put(unsigned char *p, uint64_t v, unsigned n)
{
    unsigned i;
    for (i = 0; i < n; ++i)
    {
        p[i] = (unsigned char)(v >> (8U * i));
    }
}

/* EN: Load an unsigned little-endian integer.
 * RU: Прочитать беззнаковое little-endian целое. */
static uint64_t get(const unsigned char *p, unsigned n)
{
    uint64_t v = 0;
    unsigned i;
    for (i = 0; i < n; ++i)
    {
        v |= (uint64_t)p[i] << (8U * i);
    }
    return v;
}


/* EN/RU: Exact codec contract / Точный контракт кодека: pcm_queue.h. */
int styxrpc_pcm_queue_encode(const StyxRpcPcmQueueStatus *s, void *bytes, size_t size)
{
    unsigned char b[STYXRPC_PCM_QUEUE_STATUS_SIZE];
    if (!bytes || size != sizeof(b) || !valid(s))
    {
        return 0;
    }
    memcpy(b, "DQP1", 4);
    put(b + 4, s->rate, 4);
    put(b + 8, s->channels, 4);
    put(b + 12, s->flags, 4);
    put(b + 16, s->capacity_frames, 4);
    put(b + 20, s->queued_frames, 4);
    put(b + 24, s->staged_bytes, 4);
    put(b + 28, 0, 4);
    put(b + 32, s->position, 8);
    memcpy(bytes, b, sizeof(b));
    return 1;
}


/* EN/RU: Exact codec contract / Точный контракт кодека: pcm_queue.h. */
int styxrpc_pcm_queue_decode(const void *bytes, size_t size, StyxRpcPcmQueueStatus *s)
{
    const unsigned char *b = bytes;
    StyxRpcPcmQueueStatus value;
    if (!b || !s || size != STYXRPC_PCM_QUEUE_STATUS_SIZE ||
        memcmp(b, "DQP1", 4) || get(b + 28, 4))
    {
        return 0;
    }
    value.rate = (uint32_t)get(b + 4, 4);
    value.channels = (uint32_t)get(b + 8, 4);
    value.flags = (uint32_t)get(b + 12, 4);
    value.capacity_frames = (uint32_t)get(b + 16, 4);
    value.queued_frames = (uint32_t)get(b + 20, 4);
    value.staged_bytes = (uint32_t)get(b + 24, 4);
    value.position = get(b + 32, 8);
    if (!valid(&value))
    {
        return 0;
    }
    *s = value;
    return 1;
}
