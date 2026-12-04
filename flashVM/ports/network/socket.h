/* Native nonblocking TCP adapter, independent of SDL, VM state and HTTP parsing. */
#ifndef FVM_NET_SOCKET_H
#define FVM_NET_SOCKET_H
#define FVM_NET_POLL_MS                                                                                                \
    50UL                               /* Maximum readiness slice before checking cooperative cancellation.  \
                              */
#define FVM_NET_CONNECT_MS 10000UL     /* Default TCP connection budget. */
#define FVM_NET_TOTAL_MS 30000UL       /* Default connection and transfer budget. */
#define FVM_NET_MAX_MS 120000UL        /* Maximum caller-selected synchronous budget. */
#define FVM_NET_MAX_ADDRESSES 16U      /* Bound resolver-result connection attempts. */
#define FVM_NET_PEER_HOST_BYTES 128U   /* Numeric IPv6, optional scope identifier and terminator. */
#define FVM_NET_MILLISECONDS 1000      /* Milliseconds per second. */
#define FVM_NET_MICROSECONDS 1000      /* Microseconds per millisecond. */
#define FVM_NET_NANOSECONDS 1000000.0  /* Nanoseconds per millisecond. */
#define FVM_NET_WINSOCK_VERSION 0x0202 /* Require Winsock 2.2. */
#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif
/* Borrowed callback state; cancellation callbacks must be thread-safe and must not
     * enter the VM, SDL UI, destroy socket state or throw across the C boundary. */
typedef struct FVM_NetControl
{
    int (*cancelled)(void *userdata); /* Nonzero requests cancellation; null disables it. */
    void *userdata;                   /* Borrowed until the controlled synchronous request returns. */
} FVM_NetControl;
/* Opaque native socket; owns one balanced Winsock reference on Windows. */
typedef struct FVM_NetSocket FVM_NetSocket;


/* Resolve synchronously, then connect nonblocking. DNS cannot be interrupted by this API.
     * Return null on any failure; no state is retained. Time budgets include elapsed DNS time. */
FVM_NetSocket *fvm_net_open(const char *host, const char *port, unsigned long connect_ms, unsigned long total_ms);


/* Same ownership as open, with copied cooperative cancellation policy. The callback
     * is checked around DNS, connect and at most every POLL_MS while waiting for I/O.
     * It cannot interrupt synchronous getaddrinfo or caller/library code. */
FVM_NetSocket *fvm_net_open_controlled(const char *host,
                                       const char *port,
                                       unsigned long connect_ms,
                                       unsigned long total_ms,
                                       const FVM_NetControl *control);


/* EN: Connect to numeric host and port without DNS. Use one ms budget, borrow control,
 * and return an owned handle on success. RU: Подключиться к числовому адресу и порту
 * без DNS, с общим бюджетом ms и заимствованным control. При успехе вернуть владение. */
FVM_NetSocket *fvm_net_open_numeric(const char *host, const char *port, unsigned long ms, const FVM_NetControl *control);


/* EN: Connect to numeric host and port without DNS with independent connect
 * and total time budgets in milliseconds. Returns an owned socket or null.
 * RU: Подключиться к числовому узлу и порту без DNS с отдельными бюджетами
 * соединения и общего времени в миллисекундах. Вернуть сокет во владение либо null. */
FVM_NetSocket *fvm_net_open_numeric_controlled(const char *host, const char *port, unsigned long connect_ms,
    unsigned long total_ms, const FVM_NetControl *control);


/* EN: Write the connected peer's numeric address to out without DNS. Return one on success.
 * RU: Записать числовой адрес соединения в out без DNS. При успехе вернуть единицу. */
int fvm_net_peer_host(FVM_NetSocket *, char out[FVM_NET_PEER_HOST_BYTES]);


/* Read/write a partial chunk. Return 1 on success, 0 on error/timeout; read size 0 means EOF.
     * Positive requested size and nonnull arguments required. Never deliver VM callbacks here. */
int fvm_net_read(FVM_NetSocket *socket, void *bytes, size_t size, size_t *received);


int fvm_net_write(FVM_NetSocket *socket, const void *bytes, size_t size, size_t *sent);


/* Return 1 while the original total deadline remains; useful for buffered TLS operations. */
int fvm_net_active(FVM_NetSocket *socket);


/* EN: Poll an established stream for at most timeout_ms without an HTTP deadline.
 * RU: Опросить открытый поток не дольше timeout_ms без ограничения времени HTTP. */
#define FVM_NET_STREAM_READ 1  /* Readable bytes or peer shutdown. */
#define FVM_NET_STREAM_WRITE 2 /* Can accept some outgoing bytes. */
#define FVM_NET_STREAM_ERROR (-1) /* Hard error or invalid handle. */
int fvm_net_stream_poll(FVM_NetSocket *, int writing, unsigned long timeout_ms);


/* EN: Attempt one nonblocking transfer. Return 1 with a byte count (0 for EOF
 * on read), 0 when retryable, or -1 on failure. Buffers belong to the caller.
 * RU: Попытаться передать или прочитать без ожидания. 1 с числом байтов (0 при
 * EOF чтения), 0 для повтора, -1 при ошибке. Буферы принадлежат вызывающему. */
int fvm_net_stream_read(FVM_NetSocket *, void *, size_t, size_t *);
int fvm_net_stream_write(FVM_NetSocket *, const void *, size_t, size_t *);


/* Close the owned socket and release its platform state; null is harmless. */
void fvm_net_close(FVM_NetSocket *socket);
#ifdef __cplusplus
}
#endif
#endif
