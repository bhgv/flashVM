/* Copyright (c) 2026 bhgv
 * EN: LocalConnection routes, native message ownership and owner-side receipts.
 * RU: Маршруты LocalConnection, владение сообщениями и ответы в потоке-владельце.
 */
#ifndef FVM_LOCAL_CONNECTION_HPP
#define FVM_LOCAL_CONNECTION_HPP /* Private in-runtime channel contracts. */
#include "connections.hpp"
#include "local_ipc.hpp"
#include "../shared/sol.hpp"

namespace fvm_local
{
const unsigned int max_connections = 64; /* Maximum registered receivers per context. */
const unsigned int max_messages = 64;    /* Maximum in-flight sends or incoming messages per context. */
const size_t max_message_bytes = 40UL * 1024UL; /* Flash LocalConnection message limit. */
const size_t max_name_bytes = 1024;       /* Bound channel and method lookup costs. */


/* EN: Canonical domain and original unqualified channel name.
 * RU: Канонический домен и исходное имя локального канала. */
struct Name
{
    fvm_detail::string domain;  /* Empty only for an unqualified underscore channel. */
    fvm_detail::string channel; /* Counted original text, matched without case. */
};


/* EN: Copied message passed between contexts without a managed value or heap pointer.
 * RU: Скопированное сообщение между контекстами без управляемых значений или указателей. */
struct Message
{
    Message *next;                   /* Intrusive queue link, transferred with ownership. */
    Name destination;                /* Canonical route, resolved again at dispatch. */
    fvm_detail::string method;       /* Public method spelling from the sender. */
    fvm_detail::string source_domain; /* Sender's origin hostname, verified by the VM. */
    fvm_sol::Bytes bytes;             /* Bounded immutable AMF0 arguments. */
    unsigned long sender_id;         /* Native mailbox identity, never reused. */
    unsigned long ticket;            /* Matches an owner-only pinned sending instance. */
    unsigned int source_version;     /* Source SWF version for domain matching. */
    bool source_secure;              /* Sender originated in HTTPS. */
    bool source_remote;              /* Sender originated in HTTP(S). */
    bool reachable;                  /* A receiver was present when send was called. */
    Endpoint ipc;                    /* Owned endpoint when sent to another process. */
    unsigned long route_id;          /* Identity of the listener that accepted this packet. */
    bool delivered;                  /* Recipient admitted the dispatch. */
};


/* EN: Transfer ownership of messages through a bounded-owner FIFO.
 * RU: Передавать владение сообщениями через ограниченную очередь владельца. */
struct Queue
{
    Message *head;          /* Oldest owned item. */
    Message *tail;          /* Most recent owned item. */
    unsigned int count;    /* Number of items. */

    Queue();
    ~Queue();
    void push(Message *);
    Message *pop();
};


/* [GC:] EN: One route and the pinned owner objects used to dispatch it.
 * RU: Один маршрут и удерживаемые объекты владельца для доставки. */
struct Binding
{
    Binding *next;                  /* Route link protected by the registry lock. */
    Name name;                      /* Registered canonical route. */
    fvm_connections::Origin origin; /* Origin copied by the receiving owner at connect. */
    Endpoint listener;              /* Bound process-level socket if enabled. */
    Endpoint accepted;              /* At most one partially received request. */
    unsigned long route_id;         /* Distinguishes a binding from a later rebind. */
    FVM_Object *object;              /* [GC:] Subscriber, dereferenced by its owner only. */
    FVM_Object *factories;           /* [GC:] Original Date and XML constructors for AMF0. */
};


/* [GC:] EN: Owner-only ledger for a queued sender awaiting onStatus.
 * RU: Запись владельца, удерживающая отправителя до onStatus. */
struct Pending
{
    Pending *next;        /* Owner-ledger link. */
    FVM_Object *object;   /* [GC:] Pinned sender. */
    unsigned long ticket; /* Per-owner monotonically assigned receipt number. */
};
}


/* [GC:] EN: One context's entry in the native registry. ActionScript objects stay on the owner.
 * RU: Запись контекста в нативном реестре. Объекты ActionScript остаются у владельца. */
struct FVM_LocalConnectionState
{
    FVM_LocalConnectionState *next;  /* Registry link, protected by the registry lock. */
    FVM_Runtime *runtime;            /* Shared runtime identity, never dereferenced by routing. */
    unsigned long id;                /* Unreused mailbox identity within the process. */
    fvm_local::Binding *bindings;    /* Routes managed by the owner under the registry lock. */
    fvm_local::Queue inbox;          /* Other owners publish under the registry lock. */
    fvm_local::Queue receipts;       /* Other owners publish under the registry lock. */
    fvm_local::Queue ipc_sent;       /* Owner-only messages waiting for process receipts. */
    fvm_local::Queue outgoing;       /* Owner-only sends waiting for end of turn. */
    fvm_local::Pending *pending;     /* [GC:] Owner-only sender pins through completion. */
    unsigned int binding_count;      /* Count of owner routes. */
    unsigned int pending_count;      /* Count of sender pins. */
    unsigned long ipc_cursor;         /* Most recently polled IPC listener. */
    unsigned long last_route;         /* Monotonic binding identity for IPC delivery. */
    unsigned long last_ticket;        /* Monotonic sender sequence. */

    explicit FVM_LocalConnectionState(FVM_Runtime *);
};

namespace fvm_local
{


/* EN: Borrow the origin's exact host or its SWF 6 superdomain. IP literals stay exact.
 * RU: Заимствовать точное имя узла либо супердомен SWF 6. IP-адреса остаются точными. */
const char *domain_name(const char *host, bool legacy);


/* EN: Get or create the registered owner state, or null on allocation/ID exhaustion.
 * RU: Получить или создать состояние владельца, либо null при исчерпании памяти/ID. */
FVM_LocalConnectionState *state(FVM_Context *);


/* [GC:] EN: Register/unregister an immutable route and its owner pins.
 * RU: Зарегистрировать или удалить маршрут с удержанием объектов владельца. */
FVM_Result bind(FVM_Context *, FVM_Object *, FVM_Object *, const Name &, const fvm_connections::Origin &, FVM_Value *);
void unbind(FVM_Context *, FVM_Object *);


/* EN: Test a native method name against the reserved APIs.
 * RU: Проверить нативное имя метода на совпадение с зарезервированными API. */
bool reserved_method(const fvm_detail::string &);


/* EN: Snapshot route presence without entering another context.
 * RU: Проверить наличие маршрута без входа в чужой контекст. */
bool available(FVM_LocalConnectionState *, const Name &);


/* EN: Locate a local recipient or transfer the message to a different owner. A nonnull
 * local binding borrows owner state. Set handed_off when ownership leaves the caller.
 * RU: Найти местного получателя либо передать сообщение другому владельцу.
 * Ненулевая привязка заимствуется. Handed_off означает передачу владения сообщением. */
Binding *route(FVM_LocalConnectionState *, Message *, bool &handed_off);


/* EN: Find a route only on this owner, and check if the original route remains present.
 * RU: Найти маршрут у этого владельца и проверить, сохранилась ли исходная привязка. */
Binding *receiver(FVM_LocalConnectionState *, const Name &);


/* EN: Publish a remote receipt or delete it if there is no longer a sending context.
 * RU: Передать ответ в другой контекст или освободить, если отправителя уже нет. */
void complete(Message *);


/* EN: Read protected queue counts and remove one element without retaining the lock.
 * RU: Прочитать защищённые размеры очередей и извлечь элемент без удержания блокировки. */
unsigned int queued(const Queue &);
Message *take(Queue &);


/* [GC:] EN: Finish a ticket and remove its pin; the enclosing native guard protects the result.
 * RU: Завершить запрос и снять удержание; результат защищает нативный барьер вызывающего. */
FVM_Object *finish(FVM_Context *, FVM_LocalConnectionState *, unsigned long);


/* [GC:] EN: Deliver an admitted message or a sender status on the current owner.
 * RU: Доставить разрешённое сообщение или ответ отправителю у текущего владельца. */
FVM_Result deliver(FVM_Context *, Binding *, const Message &, bool &);
FVM_Result notify(FVM_Context *, FVM_Object *, bool);
}
#endif
