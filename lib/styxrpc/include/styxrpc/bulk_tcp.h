/* Copyright (c) 2026 bhgv
 * EN: Dedicated authenticated TCP streams negotiated through a UniBus port.
 * RU: Отдельные аутентифицированные потоки TCP, согласуемые через порт UniBus.
 */
#ifndef STYXRPC_BULK_TCP_H
#define STYXRPC_BULK_TCP_H
#include "styxrpc/bulk_control.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_BULK_TCP_TYPE "styxrpc.bulk.tcp.tls" /* Explicit TLS profile. / Явный профиль TLS. */
#define STYXRPC_BULK_TCP_VERSION 1U                /* UniBus schema version. / Версия схемы UniBus. */
#define STYXRPC_BULK_TCP_KEY_BYTES 32U             /* TLS PSK bytes. / Байты TLS PSK. */

typedef struct StyxRpcBulkTcp StyxRpcBulkTcp; /* One owned transfer endpoint. / Один собственный конец. */

typedef struct StyxRpcBulkTcpConfig
{
    uint64_t id;          /* Nonzero identity unique on the control session. / Уникальный ненулевой ID. */
    uint64_t length;      /* Exact transfer bytes. / Точная длина в байтах. */
    const char *address;  /* Numeric peer address for sender, local bind address for receiver. / Числовой IP. */
    const unsigned char *key; /* Fresh shared 32-byte PSK, copied on create. / Одноразовый PSK. */
    size_t buffer_bytes;  /* Positive application-selected buffer size. / Размер потокового буфера. */
    int idle_ms;          /* Positive connect, TLS handshake or idle I/O deadline. / Тайм-аут в мс. */
    size_t (*produce)(void *state, void *bytes, size_t capacity); /* Sender: 1..capacity or 0 on failure. */
    int (*consume)(void *state, const void *bytes, size_t size);  /* Receiver: accept all size bytes or return 0. */
    void (*notify)(void *state); /* Optional worker completion signal. / Сигнал завершения работника. */
    void *state;          /* Borrowed by worker callbacks through close. / Заимствуется до close. */
} StyxRpcBulkTcpConfig;


/* EN: Copy config and reserve a controller. Exactly one data callback selects
 * the local role. Return an owned endpoint or NULL. No sockets open yet.
 * RU: Скопировать config и подготовить контроллер. Ровно один колбэк данных
 * задаёт роль. Вернуть собственный конец либо NULL. Сокеты пока не открыты. */
StyxRpcBulkTcp *styxrpc_bulk_tcp_create(const StyxRpcBulkTcpConfig *config);


/* EN: Drive control on the owner thread of the borrowed port. Queues OFFER,
 * ACCEPT, FINISH, DONE or ABORT and starts data work when acceptance permits.
 * MORE means active, OK means confirmed completion, INVALID means failure,
 * CANCELLED means locally requested or peer-reported cancellation.
 * RU: Обслужить обмен в потоке владельца порта. Поставить запись управления
 * в очередь и запустить данные после согласования. MORE означает ожидание,
 * OK завершение, INVALID сбой, CANCELLED местную либо удалённую отмену. */
StyxRpcStatus styxrpc_bulk_tcp_step(StyxRpcBulkTcp *, struct StyxRpcMessagePort *);


/* EN: Register as the TCP/TLS profile receiver or dispatch by ID first.
 * Context is the local endpoint. Return 0 for malformed or unadmitted input.
 * RU: Зарегистрировать приёмником профиля TCP/TLS либо сначала выбрать по ID.
 * Контекст содержит местный конец. Вернуть 0 при недопустимом вводе. */
int styxrpc_bulk_tcp_control_recv(struct StyxRpcMessagePort *, void *context,
    const void *payload, size_t size);


/* EN: Wake cancelled data I/O. Step on the control owner to relay ABORT.
 * RU: Пробудить отменённый ввод-вывод. Обслужить управление, чтобы отправить ABORT. */
void styxrpc_bulk_tcp_cancel(StyxRpcBulkTcp *);


/* EN: Consume the endpoint after retiring its port callbacks. Stop and join
 * its worker, including any running application callback. NULL is harmless.
 * RU: Освободить конец после снятия колбэков порта. Остановить работника
 * и дождаться его выхода, включая колбэк приложения. NULL допустим. */
void styxrpc_bulk_tcp_close(StyxRpcBulkTcp *);

#ifdef __cplusplus
}
#endif
#endif
