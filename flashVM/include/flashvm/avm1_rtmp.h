/* Copyright (c) 2026 bhgv
 * EN: Bind an optional persistent RTMP receiver to an AVM1 context.
 * RU: Подключать постоянный приёмник RTMP к контексту AVM1.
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

#define FVM_AVM1_RTMP_OPENED 1U        /* Server accepted the application. */
#define FVM_AVM1_RTMP_CONNECT_FAILED 2U /* Application connection rejected before success. */
#define FVM_AVM1_RTMP_CLOSED 3U        /* Established connection ended at the transport. */
#define FVM_AVM1_RTMP_DATA 4U          /* Consecutive FLV stream bytes including a leading header. */
#define FVM_AVM1_RTMP_EOF 5U           /* Application ended the named play without closing the session. */
#define FVM_AVM1_RTMP_PLAY_FAILED 6U   /* Current play failed independently of the session. */


/* EN: Request hardware-independent transport work with a session and optional play ticket.
 * RU: Запросить работу транспорта по номеру сессии и необязательному номеру потока. */
typedef struct FVM_AVM1RTMPRequest
{
    unsigned int operation;  /* One FVM_AVM1_RTMP_CONNECT/PLAY/STOP/CLOSE selector. */
    unsigned long session;   /* Nonzero opaque ticket scoped to the VM context. */
    unsigned long play;      /* Nonzero only for PLAY and STOP. */
    const char *name;        /* Counted admitted application URL or short stream name, or null. */
    size_t size;             /* Name bytes borrowed for the synchronous callback. */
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
 * call. Session events use play zero, and stale tickets return FVM_NOT_FOUND.
 * RU: Передать событие у владельца. Байты данных заимствуются на время вызова.
 * Для событий сессии play равен нулю. Просроченный номер даёт FVM_NOT_FOUND. */
FVM_API FVM_Result fvm_avm1_rtmp_update(FVM_Context *context, unsigned long session, unsigned long play,
    unsigned int event, const void *bytes, size_t size);

#ifdef __cplusplus
}
#endif
#endif
