/* Copyright (c) 2026 bhgv
 * EN: Publish bounded, ordered FLV bytes from native RTMP media messages.
 * RU: Передавать ограниченную последовательность байтов FLV из сообщений RTMP.
 */
#include "rtmp_session_internal.h"
#include <stdlib.h>
#include <string.h>

static const unsigned char flv_header[] = {'F', 'L', 'V', 1, 5, 0, 0, 0, 9, 0, 0, 0, 0}; /* FLV 1, audio and video. */


/* EN: Fill one RTMP-derived FLV header with the full timestamp and counted payload.
 * RU: Записать время и длину пакета в заголовок FLV. */
static void put_tag(unsigned char *out, unsigned int type, uint32_t time, const char *body, size_t size)
{
    char *header = (char *)out;
    char *end = header + FVM_RTMP_SESSION_FLV_TAG_HEADER;
    char *previous = end + size;
    memset(out, 0, FVM_RTMP_SESSION_FLV_TAG_HEADER);
    out[0] = (unsigned char)type;
    AMF_EncodeInt24(header + 1, end, (int)size);
    AMF_EncodeInt24(header + 4, end, (int)(time & 0x00ffffffUL));
    out[FVM_RTMP_SESSION_FLV_TIME_HIGH] = (unsigned char)(time >> 24);
    memcpy(end, body, size);
    AMF_EncodeInt32(previous, previous + FVM_RTMP_SESSION_FLV_PREVIOUS, (int)(size + FVM_RTMP_SESSION_FLV_TAG_HEADER));
}


/* EN: Append one packet for the current play. Ignore a cancelled play; on
 * allocation or byte limit failure, the worker retires the stream.
 * RU: Добавить пакет в текущий поток. Игнорировать отменённый поток.
 * При превышении лимита или ошибке памяти завершить поток. */
static int append_tag(FVM_RTMPReceiver *receiver, unsigned int type, uint32_t time, const char *body, size_t size)
{
    FVM_RTMPSlot *slot = receiver->slot;
    const size_t prefix = receiver->transferred ? 0 : sizeof(flv_header);
    const size_t bytes = prefix + FVM_RTMP_SESSION_FLV_TAG_HEADER + size + FVM_RTMP_SESSION_FLV_PREVIOUS;
    SDL_LockMutex(slot->owner->lock);
    if (slot->cancel || slot->play != receiver->play)
    {
        SDL_UnlockMutex(slot->owner->lock);
        return 1;
    }
    if (bytes > FVM_RTMP_SESSION_FLV_MAX - receiver->transferred)
    {
        SDL_UnlockMutex(slot->owner->lock);
        return 0;
    }
    if (slot->size + bytes > slot->capacity)
    {
        unsigned char *next;
        size_t capacity = slot->capacity ? slot->capacity : 4096U;
        while (capacity < slot->size + bytes)
        {
            capacity *= 2U;
        }
        next = (unsigned char *)realloc(slot->data, capacity);
        if (!next)
        {
            SDL_UnlockMutex(slot->owner->lock);
            return 0;
        }
        slot->data = next;
        slot->capacity = capacity;
    }
    if (prefix)
    {
        memcpy(slot->data + slot->size, flv_header, prefix);
    }
    put_tag(slot->data + slot->size + prefix, type, time, body, size);
    slot->size += bytes;
    receiver->transferred += bytes;
    SDL_UnlockMutex(slot->owner->lock);
    return 1;
}


/* EN: Extract aggregate members and align the first timestamp to the RTMP packet.
 * RU: Извлечь записи агрегата и привязать первое время к пакету RTMP. */
static int aggregate(FVM_RTMPReceiver *receiver, const RTMPPacket *packet)
{
    size_t position = 0;
    uint32_t first = 0;
    while (position < packet->m_nBodySize)
    {
        const char *tag;
        uint32_t time;
        size_t size;
        unsigned int type;
        const size_t framing = FVM_RTMP_SESSION_FLV_TAG_HEADER + FVM_RTMP_SESSION_FLV_PREVIOUS;
        if (packet->m_nBodySize - position < framing)
        {
            return 0;
        }
        tag = packet->m_body + position;
        type = (unsigned char)tag[0];
        size = AMF_DecodeInt24(tag + 1);
        time = AMF_DecodeInt24(tag + 4) + ((uint32_t)(unsigned char)tag[FVM_RTMP_SESSION_FLV_TIME_HIGH] << 24);
        if (size > packet->m_nBodySize - position - framing ||
            AMF_DecodeInt32(tag + FVM_RTMP_SESSION_FLV_TAG_HEADER + size) != size + FVM_RTMP_SESSION_FLV_TAG_HEADER)
        {
            return 0;
        }
        if (!position)
        {
            first = time;
        }
        if ((type == RTMP_PACKET_TYPE_AUDIO || type == RTMP_PACKET_TYPE_VIDEO || type == RTMP_PACKET_TYPE_INFO) &&
            !append_tag(receiver, type, packet->m_nTimeStamp + time - first, tag + FVM_RTMP_SESSION_FLV_TAG_HEADER, size))
        {
            return 0;
        }
        position += size + framing;
    }
    return 1;
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
int fvm_rtmp_append_media(FVM_RTMPReceiver *receiver, const RTMPPacket *packet)
{
    if (!packet->m_nBodySize)
    {
        return 1;
    }
    if (packet->m_packetType == RTMP_PACKET_TYPE_FLASH_VIDEO)
    {
        return aggregate(receiver, packet);
    }
    return append_tag(receiver, packet->m_packetType, packet->m_nTimeStamp, packet->m_body, packet->m_nBodySize);
}
