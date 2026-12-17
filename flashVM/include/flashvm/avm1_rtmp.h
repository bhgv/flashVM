/* Copyright (c) 2026 bhgv
 * EN: Bind optional persistent RTMP sessions to an AVM1 context.
 * RU: Подключать постоянные сессии RTMP к контексту AVM1.
 */
#ifndef FLASHVM_AVM1_RTMP_H
#define FLASHVM_AVM1_RTMP_H /* Scope the optional owner-thread transport API. */

#include "flashvm/flashvm.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_AVM1_RTMP_CONNECT 1U /* Start one admitted application session. */
#define FVM_AVM1_RTMP_PLAY 2U    /* Open a named receive stream on the session. */
#define FVM_AVM1_RTMP_STOP 3U    /* Cancel one play, retaining the application connection. */
#define FVM_AVM1_RTMP_CLOSE 4U   /* Cancel the application and all of its media work. */
#define FVM_AVM1_RTMP_CALL 5U    /* Send a complete AMF0 connection command. */
#define FVM_AVM1_RTMP_PUBLISH_LIVE 6U   /* Open and publish a live message stream. */
#define FVM_AVM1_RTMP_PUBLISH_RECORD 7U /* Open and record a new server stream. */
#define FVM_AVM1_RTMP_PUBLISH_APPEND 8U /* Open and append to a server recording. */
#define FVM_AVM1_RTMP_SEND_DATA 9U      /* Send AMF0 data prefixed by its 32-bit big-endian timestamp. */
#define FVM_AVM1_RTMP_SEND_VIDEO 10U    /* Send an FLV video payload prefixed by its 32-bit big-endian timestamp. */
#define FVM_AVM1_RTMP_SEND_AUDIO 11U    /* Send an FLV audio payload prefixed by its 32-bit big-endian timestamp. */
#define FVM_AVM1_RTMP_PLAY_LIVE 13U /* Subscribe only to a live stream (play start -1). */
#define FVM_AVM1_RTMP_STOP_AUDIO 12U    /* Discard queued audio on the publication without closing its stream. */
#define FVM_AVM1_RTMP_SEND_SHARED 14U   /* Send one complete type-19 SharedObject message on the application. */

#define FVM_AVM1_RTMP_OPENED 1U        /* Server accepted the application. */
#define FVM_AVM1_RTMP_CONNECT_FAILED 2U /* Application connection rejected before success. */
#define FVM_AVM1_RTMP_CLOSED 3U        /* Established connection ended at the transport. */
#define FVM_AVM1_RTMP_DATA 4U          /* Consecutive FLV stream bytes including a leading header. */
#define FVM_AVM1_RTMP_EOF 5U           /* Application ended the named play without closing the session. */
#define FVM_AVM1_RTMP_PLAY_FAILED 6U   /* Current play failed independently of the session. */
#define FVM_AVM1_RTMP_CALL_RESULT 7U   /* One AMF0 value for the call ticket's onResult. */
#define FVM_AVM1_RTMP_CALL_ERROR 8U    /* One AMF0 value for the call ticket's onStatus. */
#define FVM_AVM1_RTMP_SUBSCRIBED 9U    /* AMF0 status value from onFCSubscribe, session scope. */
#define FVM_AVM1_RTMP_UNSUBSCRIBED 10U /* AMF0 status value from onFCUnsubscribe, session scope. */
#define FVM_AVM1_RTMP_PUBLISH_STARTED 11U /* The server accepted the publish request. */
#define FVM_AVM1_RTMP_PUBLISH_FAILED 12U  /* The server or transport refused publication. */
#define FVM_AVM1_RTMP_PUBLISH_BAD_NAME 13U /* The server rejected the selected stream name. */
#define FVM_AVM1_RTMP_SHARED 14U        /* Type-19 SharedObject response on the application. */
#define FVM_AVM1_RTMP_SHARED_FLEX 15U   /* Type-16 SharedObject response, including its format byte. */

#define FVM_AVM1_RTMP_MAX_COMMAND 32768U /* Maximum encoded AMF0 command or notification bytes. */
#define FVM_AVM1_RTMP_RPC_BASE 2147483648UL /* First wire transaction reserved for correlated calls. */
#define FVM_AVM1_RTMP_RPC_LAST 4294967295UL /* Greatest wire transaction supported by this profile. */


/* EN: Request hardware-independent transport work with a session and optional play ticket.
 * RU: Запросить работу транспорта по номеру сессии и необязательному номеру потока. */
typedef struct FVM_AVM1RTMPRequest
{
    unsigned int operation;  /* One FVM_AVM1_RTMP operation selector. */
    unsigned long session;   /* Nonzero opaque ticket scoped to the VM context. */
    unsigned long play;      /* Stream ticket or CALL transaction, zero for session operations. */
    const char *name;        /* Counted URL, stream name, encoded command/media, or null. */
    size_t size;             /* Bytes borrowed for the synchronous callback. */
} FVM_AVM1RTMPRequest;


/* EN: Queue a request without blocking on the network or reentering the VM.
 * Only the request and host userdata are borrowed. STOP and CLOSE also run
 * during object/context destruction, and must invalidate their tickets immediately.
 * RU: Поставить запрос в очередь без сетевого ожидания и повторного входа в VM.
 * Запрос и userdata заимствованы. STOP и CLOSE также выполняются при уничтожении
 * объектов и контекста и должны сразу отменять указанные номера. */
typedef FVM_Result (*FVM_AVM1RTMPTransport)(const FVM_AVM1RTMPRequest *request, void *userdata);


/* EN: Set the borrowed callback on context's owner before executing the granted SWF.
 * A null callback selects the legacy data path. Rebinding requires no live sessions.
 * RU: Задать заимствованный обработчик в потоке владельца до запуска SWF.
 * Null выбирает прежний транспорт. Для замены не должно быть живых сессий. */
FVM_API FVM_Result fvm_avm1_set_rtmp_transport(FVM_Context *context, FVM_AVM1RTMPTransport transport, void *userdata);


/* EN: Deliver an event on the owner thread. Data bytes are borrowed for this
 * call. Session events use play zero. Stream events and call results use
 * their own matching tickets. Stale tickets return FVM_NOT_FOUND.
 * RU: Передать событие у владельца. Байты данных заимствуются на время вызова.
 * Для событий сессии play равен нулю. Потоки и ответы используют свои номера.
 * Просроченный номер даёт FVM_NOT_FOUND. */
FVM_API FVM_Result fvm_avm1_rtmp_update(FVM_Context *context, unsigned long session, unsigned long play,
    unsigned int event, const void *bytes, size_t size);

#ifdef __cplusplus
}
#endif
#endif
