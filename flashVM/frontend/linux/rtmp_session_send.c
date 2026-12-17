/* Copyright (c) 2026 bhgv
 * EN: Send request and publication packets on a worker-owned RTMP session.
 * RU: Отправлять запросы и пакеты публикации из рабочего потока RTMP.
 */
#include "rtmp_session_internal.h"
#include <stdlib.h>
#include <string.h>

#define FVM_RTMP_SESSION_VIDEO_CHANNEL 6   /* Separate chunk history for outgoing video. */
#define FVM_RTMP_SESSION_AUDIO_CHANNEL 4   /* Separate chunk history for outgoing audio. */
#define FVM_RTMP_SESSION_SEND_PER_POLL 8U  /* Check reception after this many outgoing packets. */
#define FVM_RTMP_SESSION_TIMESTAMP_BYTES 4U /* Big-endian timestamp field in outgoing media. */


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
int fvm_rtmp_send_packet(RTMP *link, unsigned char kind, int stream, unsigned int stamp, char *bytes, size_t size)
{
    RTMPPacket packet;
    memset(&packet, 0, sizeof(packet));
    packet.m_nChannel = !stream ? FVM_RTMP_SESSION_CONN_CHANNEL : kind == RTMP_PACKET_TYPE_AUDIO ?
        FVM_RTMP_SESSION_AUDIO_CHANNEL : kind == RTMP_PACKET_TYPE_VIDEO ?
        FVM_RTMP_SESSION_VIDEO_CHANNEL : FVM_RTMP_SESSION_PLAY_CHANNEL;
    packet.m_headerType = RTMP_PACKET_SIZE_LARGE;
    packet.m_hasAbsTimestamp = 1;
    packet.m_packetType = kind;
    packet.m_nInfoField2 = stream;
    packet.m_nTimeStamp = stamp;
    packet.m_nBodySize = (uint32_t)size;
    packet.m_body = bytes;
    return RTMP_SendPacket(link, &packet, 0);
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
int fvm_rtmp_send_publish(FVM_RTMPReceiver *receiver, const char *name)
{
    char buffer[RTMP_MAX_HEADER_SIZE + FVM_RTMP_SESSION_COMMAND_OUT];
    char *start = buffer + RTMP_MAX_HEADER_SIZE, *end = buffer + sizeof(buffer), *p;
    const char *mode = receiver->mode == FVM_AVM1_RTMP_PUBLISH_RECORD ? "record" :
        receiver->mode == FVM_AVM1_RTMP_PUBLISH_APPEND ? "append" : "live";
    AVal method = {"publish", 7}, stream, type;
    stream.av_val = (char *)name;
    stream.av_len = (int)strlen(name);
    type.av_val = (char *)mode;
    type.av_len = (int)strlen(mode);
    p = AMF_EncodeString(start, end, &method);
    p = p ? AMF_EncodeNumber(p, end, FVM_RTMP_SESSION_UNNUMBERED) : 0;
    if (!p || p == end)
    {
        return 0;
    }
    *p++ = AMF_NULL;
    p = AMF_EncodeString(p, end, &stream);
    p = p ? AMF_EncodeString(p, end, &type) : 0;
    return p && fvm_rtmp_send_packet(receiver->link, RTMP_PACKET_TYPE_INVOKE,
        receiver->stream, 0, start, (size_t)(p - start));
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
int fvm_rtmp_send_pending(FVM_RTMPReceiver *receiver)
{
    FVM_RTMPSlot *slot = receiver->slot;
    unsigned int i;
    for (i = 0; i < FVM_RTMP_SESSION_SEND_PER_POLL; ++i)
    {
        FVM_RTMPMessage *entry;
        unsigned long active;
        char *body;
        int okay = 1;
        SDL_LockMutex(slot->owner->lock);
        entry = fvm_rtmp_queue_pop(&slot->outgoing);
        active = slot->play;
        SDL_UnlockMutex(slot->owner->lock);
        if (!entry)
        {
            break;
        }
        body = fvm_rtmp_message_body(entry);
        if (entry->kind == FVM_AVM1_RTMP_CALL)
        {
            okay = fvm_rtmp_send_packet(receiver->link, RTMP_PACKET_TYPE_INVOKE, 0, 0, body, entry->size);
        }
        else if (entry->kind == FVM_AVM1_RTMP_SEND_SHARED)
        {
            okay = fvm_rtmp_send_packet(receiver->link, FVM_RTMP_SESSION_SHARED_AMF0, 0, 0, body, entry->size);
        }
        else if (active == entry->ticket && receiver->play == active && receiver->published &&
            entry->size > FVM_RTMP_SESSION_TIMESTAMP_BYTES)
        {
            const unsigned int stamp = AMF_DecodeInt32(body);
            const unsigned char kind = entry->kind == FVM_AVM1_RTMP_SEND_DATA ? RTMP_PACKET_TYPE_INFO :
                entry->kind == FVM_AVM1_RTMP_SEND_AUDIO ? RTMP_PACKET_TYPE_AUDIO : RTMP_PACKET_TYPE_VIDEO;
            okay = fvm_rtmp_send_packet(receiver->link, kind, receiver->stream, stamp,
                body + FVM_RTMP_SESSION_TIMESTAMP_BYTES, entry->size - FVM_RTMP_SESSION_TIMESTAMP_BYTES);
        }
        free(entry);
        if (!okay)
        {
            return 0;
        }
    }
    return 1;
}
