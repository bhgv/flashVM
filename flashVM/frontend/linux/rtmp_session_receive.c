/* Copyright (c) 2026 bhgv
 * EN: Drive sequential receive streams over one worker-owned RTMP session.
 * RU: Принимать последовательные потоки в одной сессии RTMP рабочего потока.
 */
#include "rtmp_session_internal.h"
#include <limits.h>
#include <string.h>

#define FVM_RTMP_CONTROL_SET_BUFFER 3U /* User Control event setting the server-side buffer length. */
#define FVM_RTMP_CONTROL_BUFFER_MS 1000U /* Transport buffer target, separate from the VM playhead. */


/* EN: Track incomplete chunk bodies retained by the SDK.
 * RU: Учитывать незавершённые тела пакетов, удерживаемые SDK. */
typedef struct FVM_RTMPPartial
{
    int channel;  /* Chunk stream identifier, or zero when this slot is free. */
    size_t bytes; /* Full size reserved by the SDK for the incomplete message. */
} FVM_RTMPPartial;


/* EN: Enforce the aggregate decoder budget after each SDK chunk.
 * RU: Ограничить совокупный размер декодера после каждой порции SDK. */
static int admit_packet(FVM_RTMPPartial *pending, const RTMPPacket *packet)
{
    unsigned int i, slot = FVM_RTMP_SESSION_PARTIAL_MAX;
    size_t total = 0;
    if (packet->m_nBodySize > FVM_RTMP_SESSION_PACKET_MAX)
    {
        return 0;
    }
    for (i = 0; i < FVM_RTMP_SESSION_PARTIAL_MAX; ++i)
    {
        if (pending[i].channel == packet->m_nChannel)
        {
            pending[i].channel = 0;
            pending[i].bytes = 0;
        }
        total += pending[i].bytes;
        if (!pending[i].channel)
        {
            slot = i;
        }
    }
    if (RTMPPacket_IsReady(packet))
    {
        return 1;
    }
    if (slot == FVM_RTMP_SESSION_PARTIAL_MAX || packet->m_nBodySize > FVM_RTMP_SESSION_FLV_MAX - total)
    {
        return 0;
    }
    pending[slot].channel = packet->m_nChannel;
    pending[slot].bytes = packet->m_nBodySize;
    return 1;
}


/* EN: Snapshot the latest play and optionally copy its validated name.
 * RU: Получить номер последнего потока и при запросе скопировать его имя. */
static unsigned long requested(FVM_RTMPReceiver *receiver, char *name, unsigned int *mode)
{
    FVM_RTMPSlot *slot = receiver->slot;
    unsigned long play;
    SDL_LockMutex(slot->owner->lock);
    play = slot->play;
    if (name)
    {
        memcpy(name, slot->name, sizeof(slot->name));
    }
    if (mode)
    {
        *mode = slot->mode;
    }
    SDL_UnlockMutex(slot->owner->lock);
    return play;
}


/* EN: Delete one logical message stream, preserving the connection.
 * RU: Удалить логический поток сообщений с сохранением соединения. */
static int delete_stream(FVM_RTMPReceiver *receiver)
{
    const int stream = receiver->stream;
    receiver->stream = 0;
    receiver->published = 0;
    return !stream || fvm_rtmp_send_command(receiver->link, "deleteStream", 0,
        FVM_RTMP_SESSION_CONN_MESSAGE_ID, 0, (double)stream);
}


/* EN: Queue a terminal play notice and release the stream ID on the server.
 * RU: Поставить событие завершения в очередь и освободить номер потока на сервере. */
static int finish_play(FVM_RTMPReceiver *receiver, unsigned int event)
{
    FVM_RTMPSlot *slot = receiver->slot;
    SDL_LockMutex(slot->owner->lock);
    if (!slot->cancel && receiver->play == slot->play)
    {
        slot->play_event = event;
    }
    SDL_UnlockMutex(slot->owner->lock);
    return delete_stream(receiver);
}


/* EN: Replace a finished or cancelled play by creating a new server stream.
 * RU: После окончания или отмены создать новый поток на сервере. */
static int apply_play(FVM_RTMPReceiver *receiver)
{
    unsigned long play;
    unsigned int mode;
    if (!receiver->opened || receiver->creating)
    {
        return 1;
    }
    play = requested(receiver, 0, &mode);
    if (receiver->play == play)
    {
        return 1;
    }
    if (!delete_stream(receiver))
    {
        return 0;
    }
    receiver->play = play;
    receiver->live_only = mode == FVM_AVM1_RTMP_PLAY_LIVE;
    receiver->mode = receiver->live_only ? FVM_AVM1_RTMP_PLAY : mode;
    receiver->transferred = 0;
    if (!play)
    {
        return 1;
    }
    if (receiver->txn == FVM_AVM1_RTMP_RPC_BASE - 1UL)
    {
        return 0;
    }
    receiver->creating = ++receiver->txn;
    receiver->pending_at = SDL_GetTicks();
    return fvm_rtmp_send_command(receiver->link, "createStream", receiver->creating,
        FVM_RTMP_SESSION_CONN_MESSAGE_ID, 0, FVM_RTMP_SESSION_UNNUMBERED);
}


/* EN: Issue play on a newly returned stream ID if the request is still current.
 * RU: Запустить play с новым номером сервера, если запрос ещё действует. */
static int created(FVM_RTMPReceiver *receiver, double stream)
{
    char name[FVM_RTMP_SEGMENT_MAX + 1U];
    receiver->creating = 0;
    if (!(stream >= 1 && stream <= INT_MAX) || (int)stream != stream)
    {
        return finish_play(receiver, receiver->mode == FVM_AVM1_RTMP_PLAY ?
            FVM_AVM1_RTMP_PLAY_FAILED : FVM_AVM1_RTMP_PUBLISH_FAILED);
    }
    receiver->stream = (int)stream;
    if (requested(receiver, name, 0) != receiver->play)
    {
        return delete_stream(receiver);
    }
    if (receiver->mode != FVM_AVM1_RTMP_PLAY)
    {
        receiver->pending_at = SDL_GetTicks();
        return fvm_rtmp_send_publish(receiver, name);
    }
    return RTMP_SendCtrl(receiver->link, FVM_RTMP_CONTROL_SET_BUFFER, receiver->stream, FVM_RTMP_CONTROL_BUFFER_MS) &&
        fvm_rtmp_send_command(receiver->link, "play", 0, receiver->stream, name,
            receiver->live_only ? FVM_RTMP_SESSION_LIVE_START : FVM_RTMP_SESSION_ANY_START);
}


/* EN: Copy one counted RPC reply or subscription notice to the owner queue.
 * RU: Скопировать ответ RPC или сообщение подписки в очередь владельца. */
static int queue_reply(FVM_RTMPSlot *slot, unsigned int event, unsigned long ticket, const FVM_RTMPReply *reply)
{
    FVM_Result result = FVM_OK;
    SDL_LockMutex(slot->owner->lock);
    if (!slot->cancel)
    {
        result = fvm_rtmp_queue_push(&slot->incoming, event, ticket, reply->args, reply->arg_size);
    }
    SDL_UnlockMutex(slot->owner->lock);
    return result == FVM_OK;
}


/* EN: Route publication status for the current server message stream.
 * RU: Передать статус публикации текущего потока сервера. */
static int publication_status(FVM_RTMPReceiver *receiver, const AVal *code)
{
    FVM_RTMPSlot *slot = receiver->slot;
    if (fvm_rtmp_value_is(code, "NetStream.Publish.Start"))
    {
        receiver->published = 1;
        SDL_LockMutex(slot->owner->lock);
        if (!slot->cancel && receiver->play == slot->play)
        {
            slot->play_event = FVM_AVM1_RTMP_PUBLISH_STARTED;
        }
        SDL_UnlockMutex(slot->owner->lock);
    }
    else if (fvm_rtmp_value_is(code, "NetStream.Publish.BadName"))
    {
        return finish_play(receiver, FVM_AVM1_RTMP_PUBLISH_BAD_NAME);
    }
    else if (fvm_rtmp_value_is(code, "NetStream.Publish.Failed") || fvm_rtmp_value_is(code, "NetStream.Failed"))
    {
        return finish_play(receiver, FVM_AVM1_RTMP_PUBLISH_FAILED);
    }
    return 1;
}


/* EN: Correlate AMF command responses with connect, createStream and active play.
 * RU: Сопоставить ответы AMF с connect, createStream и воспроизводимым потоком. */
static int response(FVM_RTMPReceiver *receiver, const RTMPPacket *packet)
{
    FVM_RTMPReply reply;
    FVM_RTMPSlot *slot = receiver->slot;
    const unsigned int prefix = packet->m_packetType == RTMP_PACKET_TYPE_FLEX_MESSAGE;
    int result;
    if (packet->m_nBodySize <= prefix ||
        !fvm_rtmp_decode_reply(packet->m_body + prefix, packet->m_nBodySize - prefix, &reply))
    {
        return 1;
    }
    result = fvm_rtmp_value_is(&reply.method, "_result");
    if (result || fvm_rtmp_value_is(&reply.method, "_error"))
    {
        if (!receiver->opened && reply.transaction == FVM_RTMP_SESSION_CONN_TRANSACTION)
        {
            if (!result || (reply.code.av_len && !fvm_rtmp_value_is(&reply.code, "NetConnection.Connect.Success")))
            {
                return 0;
            }
            receiver->opened = 1;
            SDL_LockMutex(slot->owner->lock);
            slot->opened = 1;
            SDL_UnlockMutex(slot->owner->lock);
        }
        else if (receiver->creating && reply.transaction == (double)receiver->creating)
        {
            return created(receiver, result ? reply.stream : 0);
        }
        else if (receiver->opened && !packet->m_nInfoField2 && reply.transaction >= FVM_AVM1_RTMP_RPC_BASE &&
            reply.transaction <= FVM_AVM1_RTMP_RPC_LAST && reply.transaction == (unsigned long)reply.transaction)
        {
            return queue_reply(slot, result ? FVM_AVM1_RTMP_CALL_RESULT : FVM_AVM1_RTMP_CALL_ERROR,
                (unsigned long)reply.transaction, &reply);
        }
    }
    else if (receiver->opened && !packet->m_nInfoField2 && fvm_rtmp_value_is(&reply.method, "onFCSubscribe"))
    {
        return queue_reply(slot, FVM_AVM1_RTMP_SUBSCRIBED, 0, &reply);
    }
    else if (receiver->opened && !packet->m_nInfoField2 && fvm_rtmp_value_is(&reply.method, "onFCUnsubscribe"))
    {
        return queue_reply(slot, FVM_AVM1_RTMP_UNSUBSCRIBED, 0, &reply);
    }
    else if (fvm_rtmp_value_is(&reply.method, "onStatus"))
    {
        if (receiver->stream && packet->m_nInfoField2 == receiver->stream)
        {
            if (receiver->mode != FVM_AVM1_RTMP_PLAY)
            {
                return publication_status(receiver, &reply.code);
            }
            if (fvm_rtmp_value_is(&reply.code, "NetStream.Play.Stop") ||
                fvm_rtmp_value_is(&reply.code, "NetStream.Play.Complete"))
            {
                return finish_play(receiver, FVM_AVM1_RTMP_EOF);
            }
            if (fvm_rtmp_value_is(&reply.code, "NetStream.Play.StreamNotFound") ||
                fvm_rtmp_value_is(&reply.code, "NetStream.Play.Failed"))
            {
                return finish_play(receiver, FVM_AVM1_RTMP_PLAY_FAILED);
            }
        }
        if (fvm_rtmp_value_is(&reply.code, "NetConnection.Connect.Closed") ||
            fvm_rtmp_value_is(&reply.code, "NetConnection.Connect.Rejected") ||
            fvm_rtmp_value_is(&reply.code, "NetConnection.Connect.Failed"))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Respond to pings and recognize EOF for the currently selected stream only.
 * RU: Ответить на ping и обработать EOF только текущего потока. */
static int control_message(FVM_RTMPReceiver *receiver, const RTMPPacket *packet)
{
    unsigned int kind, value;
    if (packet->m_nBodySize < FVM_RTMP_SESSION_CONTROL_BYTES)
    {
        return 1;
    }
    kind = AMF_DecodeInt16(packet->m_body);
    value = AMF_DecodeInt32(packet->m_body + 2);
    if (kind == FVM_RTMP_SESSION_CONTROL_PING)
    {
        return RTMP_SendCtrl(receiver->link, FVM_RTMP_SESSION_CONTROL_PONG, value, 0);
    }
    if (kind == FVM_RTMP_SESSION_CONTROL_EOF && receiver->mode == FVM_AVM1_RTMP_PLAY && receiver->stream &&
        value == (unsigned int)receiver->stream)
    {
        return finish_play(receiver, FVM_AVM1_RTMP_EOF);
    }
    return 1;
}


/* EN: Queue a bounded application packet for the VM owner after the handshake.
 * RU: Поставить ограниченный пакет приложения в очередь ВМ после подтверждения соединения. */
static int recv_shared(FVM_RTMPReceiver *receiver, const RTMPPacket *packet)
{
    FVM_RTMPSlot *slot = receiver->slot;
    FVM_Result queued;
    unsigned int event = packet->m_packetType == FVM_RTMP_SESSION_SHARED_AMF0 ?
        FVM_AVM1_RTMP_SHARED : FVM_AVM1_RTMP_SHARED_FLEX;
    if (!receiver->opened || packet->m_nInfoField2 != FVM_RTMP_SESSION_CONN_MESSAGE_ID ||
        !packet->m_nBodySize || packet->m_nBodySize > FVM_AVM1_RTMP_MAX_COMMAND)
    {
        return 1;
    }
    SDL_LockMutex(slot->owner->lock);
    queued = fvm_rtmp_queue_push(&slot->incoming, event, 0, packet->m_body, packet->m_nBodySize);
    SDL_UnlockMutex(slot->owner->lock);
    return queued == FVM_OK;
}


/* EN: Handle one complete RTMP packet after the chunk budget has been checked.
 * RU: Обработать полный пакет RTMP после проверки бюджета порций. */
static int receive_message(FVM_RTMPReceiver *receiver, const RTMPPacket *packet)
{
    switch (packet->m_packetType)
    {
    case RTMP_PACKET_TYPE_CHUNK_SIZE:
        if (packet->m_nBodySize == 4)
        {
            const unsigned int size = AMF_DecodeInt32(packet->m_body);
            if (size && size <= FVM_RTMP_SESSION_CHUNK_MAX)
            {
                receiver->link->m_inChunkSize = (int)size;
                return 1;
            }
        }
        return 0;
    case RTMP_PACKET_TYPE_SERVER_BW:
        if (packet->m_nBodySize == 4)
        {
            const unsigned int window = AMF_DecodeInt32(packet->m_body);
            if (window && window <= INT_MAX)
            {
                receiver->link->m_nClientBW = (int)window;
            }
        }
        return 1;
    case RTMP_PACKET_TYPE_CONTROL:
        return control_message(receiver, packet);
    case RTMP_PACKET_TYPE_INVOKE:
    case RTMP_PACKET_TYPE_FLEX_MESSAGE:
        return response(receiver, packet);
    case FVM_RTMP_SESSION_SHARED_AMF0:
    case FVM_RTMP_SESSION_SHARED_FLEX:
        return recv_shared(receiver, packet);
    case RTMP_PACKET_TYPE_AUDIO:
    case RTMP_PACKET_TYPE_VIDEO:
    case RTMP_PACKET_TYPE_INFO:
    case RTMP_PACKET_TYPE_FLASH_VIDEO:
        if (receiver->mode == FVM_AVM1_RTMP_PLAY && receiver->stream && packet->m_nInfoField2 == receiver->stream &&
            !fvm_rtmp_append_media(receiver, packet))
        {
            return finish_play(receiver, FVM_AVM1_RTMP_PLAY_FAILED);
        }
        break;
    default: break;
    }
    return 1;
}


/* EN: Read the next SDK chunk, freeing a completed packet independently of its result.
 * RU: Прочитать очередную порцию SDK и освободить завершённый пакет. */
static int receive_packet(FVM_RTMPReceiver *receiver, FVM_RTMPPartial *pending)
{
    RTMPPacket packet;
    int okay;
    memset(&packet, 0, sizeof(packet));
    if (!RTMP_ReadPacket(receiver->link, &packet))
    {
        return 0;
    }
    okay = admit_packet(pending, &packet);
    if (RTMPPacket_IsReady(&packet))
    {
        okay = okay && receive_message(receiver, &packet);
        RTMPPacket_Free(&packet);
    }
    return okay;
}


/* EN: Borrow the cancellation flag while the owner might be closing the socket.
 * RU: Прочитать флаг отмены с учётом закрытия сокета владельцем. */
static int cancelled(FVM_RTMPSlot *slot)
{
    int cancel;
    SDL_LockMutex(slot->owner->lock);
    cancel = slot->cancel;
    SDL_UnlockMutex(slot->owner->lock);
    return cancel;
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
int fvm_rtmp_receive_thread(void *userdata)
{
    FVM_RTMPSlot *slot = (FVM_RTMPSlot *)userdata;
    FVM_RTMPReceiver receiver;
    FVM_RTMPPartial pending[FVM_RTMP_SESSION_PARTIAL_MAX];
    memset(&receiver, 0, sizeof(receiver));
    memset(pending, 0, sizeof(pending));
    receiver.slot = slot;
    receiver.txn = FVM_RTMP_SESSION_CONN_TRANSACTION;
    if (fvm_rtmp_socket_open(&receiver))
    {
        receiver.pending_at = SDL_GetTicks();
        while (!cancelled(slot) && apply_play(&receiver) && (!receiver.opened || fvm_rtmp_send_pending(&receiver)))
        {
            const int ready = fvm_rtmp_socket_ready(&receiver);
            if (ready < 0 || (ready && !receive_packet(&receiver, pending)))
            {
                break;
            }
            if ((!receiver.opened || receiver.creating) &&
                SDL_GetTicks() - receiver.pending_at >= FVM_RTMP_SESSION_START_MS)
            {
                break;
            }
            if (receiver.stream && receiver.mode != FVM_AVM1_RTMP_PLAY && !receiver.published &&
                SDL_GetTicks() - receiver.pending_at >= FVM_RTMP_SESSION_START_MS &&
                !finish_play(&receiver, FVM_AVM1_RTMP_PUBLISH_FAILED))
            {
                break;
            }
        }
    }
    fvm_rtmp_socket_close(&receiver);
    SDL_LockMutex(slot->owner->lock);
    if (!slot->cancel)
    {
        slot->session_event = receiver.opened ? FVM_AVM1_RTMP_CLOSED : FVM_AVM1_RTMP_CONNECT_FAILED;
    }
    slot->finished = 1;
    SDL_UnlockMutex(slot->owner->lock);
    return 0;
}
