/* Copyright (c) 2026 bhgv
 * EN: Nonblocking same-user LocalConnection packets.
 * RU: Неблокирующие пакеты LocalConnection одного пользователя.
 */
#ifndef FVM_LOCAL_IPC_PORT_H
#define FVM_LOCAL_IPC_PORT_H /* Local transport shared by the VM and Linux port. */
#include <stddef.h>

#define FVM_LOCAL_IPC_KEY_BYTES 8      /* Two 32-bit route fingerprints. */
#define FVM_LOCAL_IPC_CLOSED (-1)      /* Unavailable socket or failed operation. */
#define FVM_LOCAL_IPC_AGAIN 0          /* No packet or incoming connection available yet. */
#define FVM_LOCAL_IPC_READY 1          /* Completed one whole operation. */

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Check whether this process can bind a Linux Unix socket.
 * RU: Проверить возможность привязать сокет Unix из данного процесса. */
int fvm_port_local_ipc_available(void);

/* EN: Bind the key in the current effective UID's namespace. Return an owned
 * descriptor or CLOSED. RU: Привязать ключ к текущему UID, вернуть дескриптор
 * во владение либо CLOSED. */
int fvm_port_local_ipc_listen(const unsigned char *key);

/* EN: Connect to key, admitting only the same effective UID. Return an owned
 * descriptor or CLOSED. RU: Подключиться к ключу только при совпадении UID,
 * вернуть дескриптор во владение либо CLOSED. */
int fvm_port_local_ipc_open(const unsigned char *key);

/* EN: Return one owned connection from listener or CLOSED. Check peer UID.
 * RU: Вернуть одно соединение listener во владение либо CLOSED, проверив UID. */
int fvm_port_local_ipc_accept(int listener);

/* EN: Send the whole packet borrowed in bytes, returning READY or CLOSED.
 * RU: Отправить заимствованный пакет целиком, вернуть READY или CLOSED. */
int fvm_port_local_ipc_send(int socket, const void *bytes, size_t count);

/* EN: Read at most capacity bytes from one packet into out and set count on
 * success. EOF and oversized packets return CLOSED. RU: Прочитать один пакет
 * в out ёмкостью capacity, вернуть размер в count при успехе. */
int fvm_port_local_ipc_receive(int socket, void *out, size_t capacity, size_t *count);

/* EN: Release the owned descriptor. / RU: Освободить переданный дескриптор. */
void fvm_port_local_ipc_close(int socket);

#ifdef __cplusplus
}
#endif
#endif
