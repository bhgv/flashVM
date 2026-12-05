/* Copyright (c) 2026 bhgv
 * EN: Application-defined UniBus messages on an attached Styx session.
 * RU: Пользовательские сообщения UniBus в подключённой сессии Styx.
 */
#ifndef STYXRPC_MESSAGES_H
#define STYXRPC_MESSAGES_H
#include "flashvm/sunified.h"
#include "styxrpc/serve.h"
#include "styxrpc/exchange_qid.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_MESSAGES_FILE ".messages"  /* Compatibility path for enable/open. */
#define STYXRPC_UNIBUS_FILE ".unibus"      /* Default name for publish/open_at. */
#define STYXRPC_MESSAGE_TYPES_MAX 32U     /* Maximum declarations in either direction. */
#define STYXRPC_MESSAGE_NAME_MAX 63U      /* Maximum identity bytes, excluding NUL. */
#define STYXRPC_MESSAGE_PAYLOAD_MAX (16384U + FVM_SUNIFIED_OVERHEAD) /* Bytes including unified framing. */
#define STYXRPC_MESSAGES_PORTS_MAX 8U      /* Maximum simultaneous ports per exchange root. */

struct StyxClient; /* An attached Styx session, owned by its caller. */
typedef struct StyxRpcMessagePort StyxRpcMessagePort; /* One duplex stream on one open fid. */


/* EN: Dispatch borrowed payload bytes to the registered handler for this identity/version.
 * Return 1 to accept, or 0 to fail the port. Copy retained bytes. May queue a send on port.
 * RU: Передать заимствованные байты обработчику данного имени и версии.
 * Вернуть 1 при успехе или 0 при ошибке порта. Для хранения скопировать данные.
 * Можно поставить отправку в очередь port. */
typedef int (*StyxRpcMessageHandler)(StyxRpcMessagePort *port, void *context,
    const void *payload, size_t size);


/* EN: Register one schema in a port's local send and/or receive table.
 * RU: Зарегистрировать схему в локальной таблице отправки и/или приёма порта. */
typedef struct StyxRpcMessageType
{
    const char *name;             /* Exact, case-sensitive ASCII 0x21..0x7e, 1..63 bytes. */
    uint32_t version;             /* Nonzero schema version. */
    uint32_t send_tag;            /* Direction-local numeric tag, 0 for receive-only. */
    StyxRpcMessageHandler recv; /* NULL for send-only. */
    void *context;                /* Borrowed receiver state. */
} StyxRpcMessageType;


/* EN: Describe a fixed registry and optional hosted-server lifecycle hooks.
 * RU: Описать постоянный реестр и необязательные серверные хуки жизненного цикла. */
typedef struct StyxRpcMessageSpec
{
    const StyxRpcMessageType *types; /* Copied registrations and names. */
    size_t count;                   /* 1..STYXRPC_MESSAGE_TYPES_MAX entries. */
    void (*opened)(StyxRpcMessagePort *port, void *context); /* After open, may queue a send. */
    void (*closed)(StyxRpcMessagePort *port, void *context); /* Before disposal, port cannot send. */
    void *context;                  /* Borrowed hook state; ignored on the client. */
} StyxRpcMessageSpec;


/* EN: Publish a named exchange root on the owner thread, outside exchange callbacks. Copy name and spec.
 * Name is one root child component, or NULL for .unibus. Return INVALID for a collision or invalid arguments.
 * RU: Опубликовать именованный корень в потоке владельца вне колбэков обмена. Скопировать name и spec.
 * Имя — один компонент в корне или NULL для .unibus. Коллизия или неверные аргументы дают INVALID. */
StyxRpcStatus styxrpc_messages_publish(StyxRpcServer *server, const char *name,
    const StyxRpcMessageSpec *spec);


/* EN: Remove name (NULL for .unibus) and retire its ports and close hooks before return.
 * Return INVALID if absent. Old fids cannot access a subsequent publication.
 * Call on the owner thread outside exchange callbacks.
 * RU: Снять name (NULL для .unibus), отозвать порты и вызвать хуки закрытия.
 * При отсутствии вернуть INVALID. Старые fid не открывают новую публикацию.
 * Вызывать в потоке владельца вне колбэков обмена. */
StyxRpcStatus styxrpc_messages_withdraw(StyxRpcServer *server, const char *name);


/* EN: Open a named message root on session (NULL name selects .unibus). Ownership and results match messages_open.
 * RU: Открыть именованный корень в session (NULL выбирает .unibus). Владение и результат как у messages_open. */
StyxRpcStatus styxrpc_messages_open_at(struct StyxClient *session, const char *name,
    const StyxRpcMessageSpec *spec, StyxRpcMessagePort **out);

/* EN: Move both wire directions to native workers. Notify the owner on data,
 * send completion or failure. Pump then delivers only ready input and queues
 * output without waiting on the wire. Notify must only signal readiness and
 * remain valid until close. Enable on an idle client port with a native mux.
 * RU: Перенести оба направления транспорта в нативные потоки. Сигнализировать
 * владельцу о данных, завершении отправки и ошибке. Pump принимает готовый
 * ввод и ставит вывод в очередь без ожидания транспорта. Notify только подаёт
 * сигнал и действует до закрытия. Включать на свободном порте с native mux. */
StyxRpcStatus styxrpc_messages_evented(StyxRpcMessagePort *, void (*notify)(void *), void *state);


/* EN: Copy spec and publish the compatibility message endpoint before the first server step.
 * Return OK or INVALID. The callbacks and their contexts must remain valid through
 * withdrawal or destruction. Use the server owner thread for hooks, sends and receives.
 * RU: Скопировать spec и опубликовать совместимый узел сообщений до первого шага.
 * Результат OK либо INVALID. Колбэки и их контексты действуют до отзыва или уничтожения.
 * Хуки, отправка и приём выполняются в потоке владельца сервера. */
StyxRpcStatus styxrpc_messages_enable(StyxRpcServer *server, const StyxRpcMessageSpec *spec);


/* EN: Open a message fid on session, copy spec, and publish an owned port on OK.
 * INVALID leaves out unchanged. Only the owner operates the port. Keep callback
 * contexts alive until close. Client specs use types/count only.
 * RU: Открыть fid сообщений в session, скопировать spec и при OK выдать собственный порт.
 * При INVALID out не меняется. С портом работает владелец. Контексты действуют
 * до закрытия. Клиент использует только types/count. */
StyxRpcStatus styxrpc_messages_open(struct StyxClient *session, const StyxRpcMessageSpec *spec,
    StyxRpcMessagePort **out);


/* EN: Copy payload bytes into the port's bounded send queue by exact name/version.
 * OK means queued locally, MORE means queue full, INVALID means bad input or failed port.
 * Owner only, including from the receive/open callback. No I/O in this call.
 * RU: Скопировать payload в ограниченную очередь по точному имени и версии.
 * OK означает постановку в очередь, MORE — очередь заполнена, INVALID — ошибка
 * аргумента или порта. Только владелец, включая колбэк приёма/открытия. Без I/O. */
StyxRpcStatus styxrpc_message_send(StyxRpcMessagePort *port, const char *name, uint32_t version,
    const void *payload, size_t size);


/* EN: Write queued records on a client port without reading or invoking receive
 * callbacks. OK confirms the Styx write or queues the batch for the native writer
 * in event-driven mode. MORE in that mode means the writer is occupied.
 * INVALID retires the port on I/O failure.
 * Owner thread only, outside callbacks on the same port/session.
 * RU: Записать очередь клиентского порта без чтения и вызова обработчиков.
 * OK подтверждает запись Styx или постановку в очередь нативного потока.
 * MORE в режиме событий означает, что поток занят. INVALID выводит порт из работы при ошибке I/O.
 * Только поток владельца, вне колбэков этого порта или сессии. */
StyxRpcStatus styxrpc_messages_flush(StyxRpcMessagePort *port);


/* EN: Flush queued bytes and read up to the open fid's data limit in one Styx request.
 * OK means at least one user message delivered, MORE means none ready. An I/O,
 * protocol or handler error returns INVALID and retires the port. Event-driven
 * ports dispatch only already copied bytes. Owner only, outside same-port callbacks.
 * RU: Передать очередь и прочитать одним запросом до предела данных открытого fid.
 * OK означает доставку хотя бы одного сообщения, MORE — готовых нет. Ошибка I/O,
 * протокола или обработчика даёт INVALID и выводит порт из работы. В режиме
 * событий доступны только уже скопированные байты. Только владелец, вне колбэков порта. */
StyxRpcStatus styxrpc_messages_pump(StyxRpcMessagePort *port);


/* EN: Consume a client port and its fid, dropping queued bytes. NULL is harmless.
 * Call on the owner thread outside callbacks on the same port/session.
 * RU: Освободить клиентский порт и fid, отбросив очередь. NULL допустим.
 * Вызывать в потоке владельца вне колбэков этого порта/сессии. */
void styxrpc_messages_close(StyxRpcMessagePort *port);


/* EN: Dispose of a client port and defer its clunk. Event-driven ports first
 * cancel and join their workers. The session must outlive this call. NULL is harmless.
 * RU: Освободить клиентский порт и отложить clunk. Порт событий сначала отменяет
 * и присоединяет рабочие потоки. Сессия должна пережить вызов. NULL допустим. */
void styxrpc_messages_abandon(StyxRpcMessagePort *port);

#ifdef __cplusplus
}
#endif
#endif
