/* Copyright (c) 2026 bhgv
 * EN: Scoped descriptors and optional LocalConnection process transport.
 * RU: Владение дескрипторами и необязательный межпроцессный LocalConnection.
 */
#ifndef FVM_LOCAL_IPC_HPP
#define FVM_LOCAL_IPC_HPP /* Private owner-side transport. */
#include "flashvm/flashvm.h"
#include "local_ipc.h"

struct FVM_LocalConnectionState;

namespace fvm_local
{
struct Name;
struct Message;


/* EN: Own one nonblocking endpoint. / RU: Владеть одним неблокирующим сокетом. */
struct Endpoint
{
    int fd;                       /* Owned descriptor, CLOSED when unbound. */
    double expires;               /* Monotonic deadline for a request or receipt. */

    Endpoint();
    ~Endpoint();
    void reset();
    void transfer(Endpoint &);

  private:

    Endpoint(const Endpoint &);            /* Descriptor ownership cannot be copied. */
    Endpoint &operator=(const Endpoint &); /* Descriptor ownership cannot be copied. */
};


/* EN: Bind an IPC listener or return false on conflict. / RU: Привязать слушатель IPC или вернуть false при конфликте. */
bool ipc_listen(Endpoint &, const Name &);


/* EN: Pin the destination observed at send time. / RU: Зафиксировать получателя в момент send. */
void ipc_connect(Message &);


/* EN: Send one packet and adopt the message while awaiting its receipt.
 * RU: Отправить один пакет и принять сообщение во владение до ответа. */
bool ipc_post(FVM_LocalConnectionState *, Message *);


/* [GC:] EN: Drain completed IPC messages on the context owner.
 * RU: Доставить готовые сообщения IPC в потоке-владельце контекста. */
FVM_Result ipc_poll(FVM_Context *, FVM_LocalConnectionState *);
}
#endif
