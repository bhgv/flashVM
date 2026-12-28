/* Copyright (c) 2026 bhgv
 * EN: Provide private snapshots and epoch-bound TLS keys to the existing dedicated transport.
 * RU: Передать снимки и привязанные к эпохе ключи существующему отдельному транспорту TLS.
 */
#include "message_lanes_internal.h"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <stdlib.h>
#include <string.h>


/* EN: Derive an independent transport key from the trusted session key and the unique epoch.
 * RU: Вывести отдельный ключ транспорта из доверенного ключа сессии и уникальной эпохи. */
static int derive(StyxRpcMessageLanes *lanes, uint64_t id, unsigned char *key)
{
    static const unsigned char domain[] = "styxrpc.unibus.lanes.v1";
    unsigned char info[sizeof(domain) - 1 + 8];
    memcpy(info, domain, sizeof(domain) - 1);
    for (size_t i = sizeof(info); i >= sizeof(domain); --i)
    {
        info[i - 1] = (unsigned char)id;
        id >>= 8;
    }
    EVP_PKEY_CTX *context = EVP_PKEY_CTX_new_id(EVP_PKEY_HKDF, NULL);
    size_t bytes = STYXRPC_BULK_TCP_KEY_BYTES;
    int good = context && EVP_PKEY_derive_init(context) > 0 &&
        EVP_PKEY_CTX_set_hkdf_md(context, EVP_sha256()) > 0 &&
        EVP_PKEY_CTX_set1_hkdf_key(context, lanes->key, sizeof(lanes->key)) > 0 &&
        EVP_PKEY_CTX_add1_hkdf_info(context, info, sizeof(info)) > 0 &&
        EVP_PKEY_derive(context, key, &bytes) > 0 && bytes == STYXRPC_BULK_TCP_KEY_BYTES;
    EVP_PKEY_CTX_free(context);
    return good;
}


/* EN: Copy queued immutable frames into the worker buffer, walking each node once.
 * RU: Скопировать неизменные записи в буфер, проходя каждый узел один раз. */
static size_t produce(void *context, void *target, size_t capacity)
{
    LaneEpoch *epoch = context;
    unsigned char *output = target;
    size_t used = 0;
    while (epoch->cursor && used < capacity)
    {
        LanePacket *packet = epoch->cursor;
        size_t remaining = packet->size - epoch->position;
        size_t available = capacity - used;
        size_t count = remaining < available ? remaining : available;
        memcpy(output + used, packet->bytes + epoch->position, count);
        used += count;
        epoch->position += count;
        if (epoch->position == packet->size)
        {
            epoch->cursor = packet->next;
            epoch->position = 0;
        }
    }
    return used;
}


/* EN: Verify exact tag, ordinals and packet extents before the worker confirms its batch.
 * RU: Проверить тег, номера и границы записей до подтверждения пакета работником. */
static int check_batch(LaneEpoch *epoch)
{
    size_t offset = 0;
    for (uint32_t i = 0; i < epoch->count; ++i)
    {
        FVM_SOrderedRecord frame;
        size_t used;
        if (fvm_sordered_read(epoch->bytes + offset, epoch->length - offset, LANE_RECORD_LIMIT,
            &frame, &used) != FVM_S_OK || frame.record.tag != epoch->tag || frame.record.size > LANE_BODY_MAX ||
            (((uint64_t)frame.ordinal.high << 32) | frame.ordinal.low) != epoch->first + i)
        {
            return 0;
        }
        epoch->offsets[i] = offset;
        offset += used;
    }
    epoch->offsets[epoch->count] = offset;
    return offset == epoch->length;
}


/* EN: Stage bytes until TLS and base-port completion agree. The owner joins before reading.
 * RU: Сохранить байты до подтверждения TLS и управления. Владелец ждёт завершения работника перед чтением. */
static int consume(void *context, const void *input, size_t count)
{
    LaneEpoch *epoch = context;
    if (count > epoch->length - epoch->position)
    {
        return 0;
    }
    memcpy(epoch->bytes + epoch->position, input, count);
    epoch->position += count;
    return epoch->position < epoch->length || check_batch(epoch);
}


/* EN: Signal the host from this worker without touching the port or queue state.
 * RU: Подать сигнал хосту из работника без обращения к порту и очереди. */
static void notify(void *context)
{
    LaneEpoch *epoch = context;
    StyxRpcMessageLanes *lanes = epoch->owner;
    if (lanes->config.notify)
    {
        lanes->config.notify(lanes->config.state);
    }
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
int styxrpc_lanes_tcp(StyxRpcMessageLanes *lanes, LaneEpoch *epoch, int sender)
{
    unsigned char key[STYXRPC_BULK_TCP_KEY_BYTES];
    if (derive(lanes, epoch->id, key))
    {
        epoch->owner = lanes;
        epoch->cursor = epoch->first_packet;
        const StyxRpcBulkTcpConfig config = {
            .id = epoch->id, .length = epoch->length,
            .address = sender ? lanes->peer_address : lanes->listen_address,
            .key = key, .buffer_bytes = lanes->config.io_buffer_bytes, .idle_ms = lanes->config.idle_ms,
            .produce = sender ? produce : NULL, .consume = sender ? NULL : consume,
            .notify = notify, .state = epoch};
        epoch->tcp = styxrpc_bulk_tcp_create(&config);
    }
    OPENSSL_cleanse(key, sizeof(key));
    return epoch->tcp != NULL;
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
void styxrpc_lanes_release(LaneEpoch *epoch)
{
    styxrpc_bulk_tcp_close(epoch->tcp);
    epoch->tcp = NULL;
    free(epoch->bytes);
    epoch->bytes = NULL;
    free(epoch->offsets);
    epoch->offsets = NULL;
}
