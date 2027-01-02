/* Copyright (c) 2026 bhgv
 * EN: Fence asynchronous RTMP events by context, application and play tickets.
 * RU: Разделять события RTMP по контексту, сессии приложения и номеру потока.
 */
#include "../../gc/common/bulk_property_loss.hpp"
#include "rtmp_session.hpp"
#include "../shared/remote_shared.hpp"
#include "../../core/native_call_guard.hpp"
#include "../../core/object_root_scope.hpp"
#include <climits>
#include <new>

namespace
{


/* EN: Deliver one copied request to the owner-side queue. The host borrows name.
 * RU: Передать запрос очереди владельца. Транспорт заимствует name на время вызова. */
FVM_Result send(FVM_Context *context, unsigned int operation, unsigned long session, unsigned long play,
    const FVM_Value *name)
{
    return fvm_net::rtmp_request(context, operation, session, play, name ? name->string : 0,
        name ? fvm_value_string_size(name) : 0);
}


/* [GC:] EN: Borrow the active receiving stream for this application and optional play ticket.
 * RU: Заимствовать активный поток приложения с необязательной проверкой номера play. */
FVM_NetStreamState *active_play(FVM_Context *context, const fvm_net::Connection &connection, unsigned long play)
{
    for (FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (stream->connection == connection.object && stream->rtmp_play && (!play || stream->rtmp_play == play))
        {
            return stream;
        }
    }
    return 0;
}


/* [GC:] EN: Retire a failed or closed application before publishing its terminal status.
 * Preserve already completed streams and fence reentrant play calls.
 * RU: Завершить сессию до передачи события об ошибке или закрытии.
 * Сохранить готовые потоки и учесть повторный вызов play из обработчика. */
FVM_Result transport_closed(FVM_Context *context, fvm_net::Connection &connection)
{
    const bool opened = connection.rtmp_open;
    FVM_NetStreamState *stream = active_play(context, connection, 0);
    const bool publishing = stream && stream->rtmp_publishing;
    FVM_ObjectRootScope stream_root(context, stream ? stream->object : 0);
    fvm_remote_shared::retire(connection);
    connection.rtmp_session = 0;
    fvm_gc_clear_owned_table(connection.storage->owner, connection.storage->indexed); /* Retire all responders before status handlers can reconnect. */
    connection.rtmp = connection.rtmp_open = false;
    ++connection.generation;
    unsigned long retired = 0;
    if (stream)
    {
        fvm_net::close(*stream);
        retired = stream->generation;
    }
    const FVM_Result result = fvm_net::status(context, connection.object, opened ?
        "NetConnection.Connect.Closed" : "NetConnection.Connect.Failed", !opened);
    if (result == FVM_OK && stream && stream->generation == retired)
    {
        return fvm_net::status(context, stream->object, publishing ? "NetStream.Publish.Failed" :
            "NetStream.Play.StreamNotFound", true);
    }
    return result;
}
}

namespace fvm_net
{


/* EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result rtmp_request(FVM_Context *context, unsigned int operation, unsigned long session, unsigned long ticket,
    const void *bytes, size_t size)
{
    FVM_AVM1DataHost &host = context->avm1_data;
    const FVM_AVM1RTMPRequest request = {operation, session, ticket, static_cast<const char *>(bytes), size};
    return host.rtmp_transport ? host.rtmp_transport(&request, host.rtmp_userdata) : FVM_UNSUPPORTED;
}


/* EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result open_rtmp_session(FVM_Context *context, Connection &connection, const FVM_Value &endpoint)
{
    if (context->avm1_data.rtmp_ticket == ULONG_MAX)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const unsigned long session = ++context->avm1_data.rtmp_ticket;
    const FVM_Result queued = send(context, FVM_AVM1_RTMP_CONNECT, session, 0, &endpoint);
    if (queued == FVM_OK)
    {
        connection.rtmp_session = session;
        connection.rtmp_call = FVM_AVM1_RTMP_RPC_BASE - 1UL;
    }
    return queued;
}


/* EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
void close_rtmp_session(FVM_Context *context, Connection &connection)
{
    const unsigned long session = connection.rtmp_session;
    connection.rtmp_session = 0;
    if (session)
    {
        if (!context->destroying && !context->gc_collecting && !context->gc_releasing)
        {
            fvm_remote_shared::retire(connection);
            fvm_gc_clear_owned_table(connection.storage->owner, connection.storage->indexed);
        }
        send(context, FVM_AVM1_RTMP_CLOSE, session, 0, 0);
    }
}


/* EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
void revoke_rtmp_sessions(FVM_Context *context)
{
    for (Connection *remote = context->avm1_data.connections; remote; remote = remote->next)
    {
        if (remote->rtmp_session)
        {
            close_rtmp_session(context, *remote);
            remote->rtmp = remote->rtmp_open = false;
            ++remote->generation;
        }
    }
    for (FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (stream->rtmp_play)
        {
            close(*stream);
        }
    }
}


/* EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result open_rtmp_play(FVM_Context *context, FVM_NetStreamState &stream, const Connection &connection,
    const FVM_Value &name, unsigned int operation)
{
    if (context->avm1_data.rtmp_ticket == ULONG_MAX)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const unsigned long play = ++context->avm1_data.rtmp_ticket;
    const FVM_Result queued = send(context, operation, connection.rtmp_session, play, &name);
    if (queued == FVM_OK)
    {
        stream.rtmp_play = play;
        stream.rtmp = true;
        stream.live_only = operation == FVM_AVM1_RTMP_PLAY_LIVE;
        stream.rtmp_publishing = !stream.live_only && operation != FVM_AVM1_RTMP_PLAY;
    }
    return queued;
}


/* EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
void close_rtmp_play(FVM_NetStreamState &stream)
{
    const unsigned long play = stream.rtmp_play;
    stream.rtmp_play = 0;
    stream.rtmp_publishing = stream.rtmp_published = false;
    stream.rtmp_published_at = 0;
    stream.rtmp_audio_at = 0;
    stream.live_only = false;
    reset_encoder(stream);
    if (play)
    {
        FVM_Context *context = stream.object->owner;
        for (Connection *owner = context->avm1_data.connections; owner; owner = owner->next)
        {
            if (owner->object == stream.connection && owner->rtmp_session)
            {
                send(context, FVM_AVM1_RTMP_STOP, owner->rtmp_session, play, 0);
                break;
            }
        }
    }
}
}


/* EN/RU: See avm1_rtmp.h. / См. avm1_rtmp.h. */
extern "C" FVM_Result fvm_avm1_set_rtmp_transport(FVM_Context *context, FVM_AVM1RTMPTransport transport, void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (fvm_net::Connection *remote = context->avm1_data.connections; remote; remote = remote->next)
    {
        if (remote->rtmp_session)
        {
            return FVM_UNSUPPORTED;
        }
    }
    context->avm1_data.rtmp_transport = transport;
    context->avm1_data.rtmp_userdata = transport ? userdata : 0;
    return FVM_OK;
}


/* EN/RU: See avm1_rtmp.h. / См. avm1_rtmp.h. */
extern "C" FVM_Result fvm_avm1_rtmp_update(FVM_Context *context, unsigned long session, unsigned long play,
    unsigned int event, const void *bytes, size_t size)
{
    const bool rpc = event >= FVM_AVM1_RTMP_CALL_RESULT && event <= FVM_AVM1_RTMP_UNSUBSCRIBED;
    const bool shared = event == FVM_AVM1_RTMP_SHARED || event == FVM_AVM1_RTMP_SHARED_FLEX;
    const bool needs_ticket = (event >= FVM_AVM1_RTMP_DATA && event <= FVM_AVM1_RTMP_CALL_ERROR) ||
        (event >= FVM_AVM1_RTMP_PUBLISH_STARTED && event <= FVM_AVM1_RTMP_PUBLISH_BAD_NAME);
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing || !session ||
        event < FVM_AVM1_RTMP_OPENED || event > FVM_AVM1_RTMP_SHARED_FLEX ||
        (play != 0) != needs_ticket || (bytes != 0) != (size != 0) ||
        ((rpc || shared) ? size > FVM_AVM1_RTMP_MAX_COMMAND : (size != 0) != (event == FVM_AVM1_RTMP_DATA)) ||
        (shared && !size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        fvm_net::Connection *remote = context->avm1_data.connections;
        while (remote && remote->rtmp_session != session)
        {
            remote = remote->next;
        }
        if (!remote)
        {
            return FVM_NOT_FOUND;
        }
        FVM_ObjectRootScope root(context, remote->object);
        if (shared)
        {
            return remote->rtmp_open ? fvm_remote_shared::recv(*remote, event == FVM_AVM1_RTMP_SHARED_FLEX,
                bytes, size) : FVM_NOT_FOUND;
        }
        if (rpc)
        {
            return remote->rtmp_open ? fvm_net::rtmp_reply(context, *remote, play, event, bytes, size) : FVM_NOT_FOUND;
        }
        if (!play)
        {
            if (event != FVM_AVM1_RTMP_OPENED)
            {
                return transport_closed(context, *remote);
            }
            if (remote->rtmp_open)
            {
                return FVM_NOT_FOUND;
            }
            remote->rtmp_open = true;
            return fvm_net::status(context, remote->object, "NetConnection.Connect.Success", false);
        }
        FVM_NetStreamState *stream = active_play(context, *remote, play);
        if (!stream || !remote->rtmp_open)
        {
            return FVM_NOT_FOUND;
        }
        FVM_ObjectRootScope stream_root(context, stream->object);
        if (event >= FVM_AVM1_RTMP_PUBLISH_STARTED)
        {
            if (!stream->rtmp_publishing)
            {
                return FVM_NOT_FOUND;
            }
            if (event == FVM_AVM1_RTMP_PUBLISH_STARTED)
            {
                if (stream->rtmp_published)
                {
                    return FVM_NOT_FOUND;
                }
                stream->rtmp_published = true;
                stream->rtmp_published_at = fvm_net::clock();
                return fvm_net::status(context, stream->object, "NetStream.Publish.Start", false);
            }
            fvm_net::close(*stream);
            return fvm_net::status(context, stream->object, event == FVM_AVM1_RTMP_PUBLISH_BAD_NAME ?
                "NetStream.Publish.BadName" : "NetStream.Publish.Failed", true);
        }
        if (stream->rtmp_publishing)
        {
            return FVM_NOT_FOUND;
        }
        const unsigned int phase = event == FVM_AVM1_RTMP_DATA ? FVM_AVM1_DATA_CHUNK :
            event == FVM_AVM1_RTMP_EOF ? FVM_AVM1_DATA_COMPLETE : FVM_AVM1_DATA_FAILED;
        return fvm_net::received(context, stream->object, bytes, size, phase, event == FVM_AVM1_RTMP_EOF);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
