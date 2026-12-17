/* Copyright (c) 2026 bhgv
 * EN: State and owner-turn transport for AVM1 HTTP remoting.
 * RU: Состояние и транспорт HTTP-вызовов AVM1 в потоке владельца.
 */
#ifndef FVM_NET_REMOTING_HPP
#define FVM_NET_REMOTING_HPP /* Private NetConnection and temporary batch state. */
#include "amf_packet.hpp"

#define FVM_NET_REMOTING_MAX_BATCHES 32U              /* Maximum pending bodies per context. */
#define FVM_NET_REMOTING_MAX_HEADERS_BYTES 65536U     /* Maximum stored header data per connection. */

namespace fvm_net
{


/* [GC:] EN: Keep transport state private while tracing URI and factory values through storage.
 * RU: Хранить состояние транспорта и отслеживать URI и фабрики через storage. */
struct Connection
{
    Connection *next;          /* Next entry in the context's weak connection list. */
    FVM_Object *object;        /* [GC:] Owning NetConnection, valid until the resource finalizer exits. */
    FVM_Object *storage;      /* [GC:] Traced through the owning object. */
    unsigned long generation; /* Fences requests on close or reconnect. */
    unsigned long rtmp_session; /* Host transport ticket, zero for HTTP and legacy RTMP. */
    unsigned long rtmp_call;    /* Last call transaction allocated within this application. */
    unsigned int encoding;      /* Object encoding selected before connect. */
    bool local;               /* File and HTTP NetStream enabled by connect(null). */
    bool rtmp;                /* Admitted RTMP application awaiting a media request. */
    bool rtmp_open;           /* Confirmed RTMP transfer during one stream's playback. */
    fvm_amf::Records headers; /* Independently encoded AMF headers in order. */


    /* EN: Prepare disconnected state with the borrowed managed fields.
     * RU: Подготовить отключённое состояние с управляемыми полями. */
    Connection(FVM_Object *owner, FVM_Object *fields) : next(0), object(owner), storage(fields),
        generation(0), rtmp_session(0), rtmp_call(FVM_AVM1_RTMP_RPC_BASE - 1UL), encoding(FVM_AMF_ENCODING_0),
        local(false), rtmp(false), rtmp_open(false)
    {
    }
};


/* [GC:] EN: Borrow native connection state from an owned object, or return null.
 * RU: Заимствовать нативное состояние объекта своего контекста или вернуть null. */
Connection *connection(FVM_Context *context, FVM_Object *object);


/* [GC:] EN: Stage the next HTTP call with count borrowed arguments and initialize out to undefined.
 * RU: Подготовить следующий HTTP-вызов с count аргументами и вернуть undefined в out. */
FVM_Result remoting_call(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *);


/* [GC:] EN: Store or replace one bounded AMF header, returning undefined.
 * RU: Сохранить или заменить заголовок AMF в пределах лимита, вернуть undefined. */
FVM_Result remoting_header(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *);


/* [GC:] EN: Flush only batches queued before this owner turn. Update pending if callbacks add work.
 * RU: Отправить только пакеты до начала прохода. При новых вызовах выставить pending. */
FVM_Result poll_remoting(FVM_Context *context, int &pending);


/* [GC:] EN: Consume the status or final body of one transport-owned remoting batch.
 * RU: Принять статус или завершающее тело пакета, удерживаемого транспортом. */
FVM_Result received_remoting(FVM_Context *context, FVM_Object *target, const void *bytes, size_t count,
    unsigned int phase);
}
#endif
