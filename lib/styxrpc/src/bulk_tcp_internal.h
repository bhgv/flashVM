/* Copyright (c) 2026 bhgv
 * EN: Shared controller and data-worker ownership for TCP/TLS bulk transfer.
 * RU: Владение контроллера и работника данных при передаче TCP/TLS.
 */
#ifndef STYXRPC_BULK_TCP_INTERNAL_H
#define STYXRPC_BULK_TCP_INTERNAL_H
#include "styxrpc/bulk_tcp.h"
#include <openssl/ssl.h>
#include <pthread.h>
#include <sys/socket.h>

enum
{
    BULK_TCP_IDLE,    /* No worker. / Работника нет. */
    BULK_TCP_RUNNING, /* Worker owns data I/O. / Работник владеет данными. */
    BULK_TCP_ENDED,   /* Exact count and authenticated EOF. / Точный размер и проверенный EOF. */
    BULK_TCP_FAILED   /* I/O, deadline or callback failure. / Сбой ввода-вывода или колбэка. */
};

struct StyxRpcBulkTcp
{
    StyxRpcBulkTcpConfig config; /* Copied fields except borrowed callback state. / Копия настроек. */
    struct sockaddr_storage address; /* Parsed numeric endpoint. / Числовой адрес. */
    socklen_t address_size;     /* Extent of the parsed address. / Размер адреса. */
    unsigned char key[STYXRPC_BULK_TCP_KEY_BYTES]; /* Private copy of the PSK. / Копия PSK. */
    unsigned char identity[8];  /* Network-order transfer ID. / ID в сетевом порядке. */
    pthread_mutex_t lock;       /* Protects the control and published worker outcome. / Мьютекс состояния. */
    pthread_t thread;           /* Joined exactly once if started. / Один join при запуске. */
    StyxRpcBulkState state;     /* UniBus transcript on the port owner. / Состояние UniBus. */
    struct StyxRpcMessagePort *port; /* Borrowed identity only. / Заимствованный ID порта. */
    int listener;               /* Receiver listener while ACCEPT is pending. / Слушатель до ACCEPT. */
    int worker_listener;        /* Owned by the worker after start. / Передаётся работнику. */
    unsigned tcp_port;          /* Agreed port, immutable once worker starts. / Согласованный порт. */
    int wake;                   /* Event descriptor, pinned through worker join. / Сигнал отмены. */
    int stop;                   /* Atomic cancellation flag. / Атомарный флаг отмены. */
    int outcome;                /* Worker state under lock. / Состояние работника. */
    int started;                /* Nonzero only after pthread_create succeeds. / Работник запущен. */
};


/* EN: Parse config's address and keep its length. Return 1 on validity.
 * RU: Разобрать числовой адрес и сохранить длину. Вернуть 1 при успехе. */
int styxrpc_bulk_tcp_address(StyxRpcBulkTcp *, const char *address);

/* EN: Bind the receiver's ephemeral port, returning an owned listener or -1.
 * RU: Привязать временный порт приёмника. Вернуть собственный слушатель либо -1. */
int styxrpc_bulk_tcp_listen(StyxRpcBulkTcp *);

/* EN: Native worker, borrowing the endpoint through join.
 * RU: Нативный работник, заимствует конец до join. */
void *styxrpc_bulk_tcp_worker(void *);

/* EN: Return one monotonic I/O deadline in milliseconds, or -1 on clock failure.
 * RU: Вернуть монотонный срок ввода-вывода в миллисекундах либо -1 при сбое часов. */
int64_t styxrpc_bulk_tcp_deadline(const StyxRpcBulkTcp *);

/* EN: Wait for fd readiness or local cancellation until the absolute deadline.
 * RU: Ждать готовности fd или местной отмены до абсолютного срока. */
int styxrpc_bulk_tcp_ready(const StyxRpcBulkTcp *, int fd, short events, int64_t deadline);

/* EN: Authenticate the borrowed nonblocking socket for this exact transfer.
 * RU: Аутентифицировать заимствованный неблокирующий сокет для точной передачи. */
SSL *styxrpc_bulk_tls_open(StyxRpcBulkTcp *, int fd, int64_t deadline);

/* EN: Stream the authorized byte count and close TLS. Return 1 on exact completion.
 * RU: Передать разрешённое число байтов и закрыть TLS. Вернуть 1 при точном завершении. */
int styxrpc_bulk_tls_move(StyxRpcBulkTcp *, SSL *, int fd);

#endif
