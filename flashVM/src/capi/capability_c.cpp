/* Copyright (c) 2027 bhgv
 * EN: C embedding API for resource and live Function capabilities.
 * RU: Интерфейс C для ресурсов и удалённых вызовов функций.
 */

#include "graph_constants.h"
#include "capability_constants.h"
#include "function_rpc_constants.h"
#include "flashvm/function.h"
#include "flashvm/serialization.h"
#include "flashvm/gc.h"
#include "../core/object_root_scope.hpp"
#include "../core/exception_internal.hpp"
#include "../core/native_lease_internal.hpp"
#include "../core/capability_internal.hpp"
#include "flashvm/capability.h"
#include "flashvm/worker.h"
#include "flashvm/debug.h"
#include "../core/fault_wire.hpp"
#include "../../ports/network_port.h"
#include "../../ports/thread_port.h"
#include "../../ports/channel_sync.h"
#include <stdint.h>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <new>
#include <climits>
#include "zlib.h"

/* Each connection carries one bounded request. Acquisitions on the authority
   are nonblocking: waiting belongs to the client, never to the service loop. */
#ifdef OS_PORTS
namespace
{
const size_t limit = 64UL * 1024UL * 1024UL;


/* Define Entry struct and its representation. */
struct Entry
{
    char token[FVM_CAPABILITY_TOKEN_STORAGE]; /* Inline bearer identity; cleanup never allocates. */
    unsigned long kind;                       /* Resource or live-function capability kind. */
    void *handle;                             /* Retained native resource or pinned original function. */
    FVM_Context *owner;                       /* [GC:] Original function heap, borrowed until context detachment. */


    /* EN: Ordinary resource entries have no VM owner.
     * RU: Создать запись без владельца и идентификатора. */
    Entry() : kind(0), handle(0), owner(0)
    {
        std::memset(token, 0, sizeof(token));
    }
};


/* Define Peer struct and its representation. */
struct Peer
{
    char key[FVM_CAPABILITY_PEER_KEY_STORAGE]; /* Inline source/process identity; stop never allocates keys. */
    FVM_Context *context;                      /* [GC:] Authority-owned heap retaining this peer's mutex ownership. */


    /* EN: Begin without a peer identity or a heap to release.
     * RU: Начать без идентификатора и кучи. */
    Peer() : context(0)
    {
        std::memset(key, 0, sizeof(key));
    }
};


/* Exclusive ownership handoff for original function heaps, synchronized by the broker. */
struct FunctionOwner
{
    FVM_Context *context; /* [GC:] Heap retained by its host until quiescence and detachment. */
    bool transfer;        /* Whether serialization exports function references instead of closures. */
    bool serving;         /* Whether the authority may enter this otherwise idle heap. */
    unsigned long active; /* Number of calls preventing context teardown. */


    /* EN: Start in host ownership with no exported transfer policy.
     * RU: Хост сохраняет кучу. Экспорт изначально выключен. */
    FunctionOwner() : context(0), transfer(false), serving(false), active(0)
    {
    }
};


/* Define Remote struct and its representation. */
struct Remote
{
    fvm_detail::string uri;     /* Canonical address / Полный адрес. */
    fvm_detail::string host;    /* Network host / Сетевой узел. */
    fvm_detail::string session; /* Broker instance / Экземпляр брокера. */
    fvm_detail::string token;   /* Target identity / Идентификатор цели. */
    unsigned short port;
    unsigned long kind;
};


/* Define Lock struct and its representation. */
struct Lock
{
    FVM_PortSync *sync;


    /* EN: Lock s until scope exit.
     * RU: Захватить блокировку s на время жизни объекта. */
    Lock(FVM_PortSync *s) : sync(s)
    {
        fvm_port_sync_lock(s);
    }


    /* EN: Release the resources owned by this Lock instance.
     * RU: Освободить блокировку при выходе из области. */
    ~Lock()
    {
        fvm_port_sync_unlock(sync);
    }
};


/* EN: Encode a random identity into out on success.
 * RU: Записать в out случайный идентификатор или сообщить об отказе. */
bool hex(char *out)
{
    unsigned char bytes[16];
    if (!fvm_port_secure_random(bytes, sizeof(bytes)))
    {
        return false;
    }
    const char *digits = "0123456789abcdef";
    for (size_t i = 0; i < 16; ++i)
    {
        out[i * 2] = digits[bytes[i] >> 4];
        out[i * 2 + 1] = digits[bytes[i] & 15];
    }
    out[32] = 0;
    return true;
}


/* EN: Send or receive exactly size bytes using s.
 * RU: Отправить или получить ровно size байтов data через сокет s. */
bool transfer(FVM_PortSocket *s, void *data, size_t size, bool send)
{
    unsigned char *p = (unsigned char *)data;
    while (size)
    {
        long n = send ? fvm_port_socket_send(s, p, size) : fvm_port_socket_recv(s, p, size);
        if (n <= 0 || (size_t)n > size)
        {
            return false;
        }
        p += n;
        size -= (size_t)n;
    }
    return true;
}


/* EN: Write the low 32 bits of n to p in network order.
 * RU: Записать младшие 32 бита n в p старшим байтом вперёд. */
void put(unsigned char *p, unsigned long n)
{

    /* Computation / Вычисление и обновление состояния. */
    p[0] = (unsigned char)(n >> 24);
    p[1] = (unsigned char)(n >> 16);
    p[2] = (unsigned char)(n >> 8);
    p[3] = (unsigned char)n;
}


/* EN: Read a network-order word from four bytes at p.
 * RU: Прочитать из p четыре байта в сетевом порядке. */
unsigned long get(const unsigned char *p)
{
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | p[3];
}


/* EN: Validate every counted identity byte; an embedded NUL is not a terminator here.
 * RU: Проверить все size байтов, включая внутренние нули. */
bool valid_hex_bytes(const unsigned char *bytes, size_t size)
{
    for (size_t i = 0; i < size; ++i)
    {
        if (!((bytes[i] >= '0' && bytes[i] <= '9') || (bytes[i] >= 'a' && bytes[i] <= 'f')))
        {
            return false;
        }
    }
    return true;
}


/* EN: Accept only the canonical fixed-width hexadecimal identity used in capability URIs.
 * RU: Проверить формат и длину идентификатора. */
bool valid_hex(const fvm_detail::string &value)
{
    return value.size() == FVM_CAPABILITY_TOKEN_BYTES &&
           valid_hex_bytes((const unsigned char *)value.c_str(), value.size());
}


/* EN: Parse uri into r and reject malformed fields.
 * RU: Разобрать строку uri в поля r либо вернуть false. */
bool parse(const char *uri, Remote &r)
{
    if (!uri || std::strlen(uri) > 512 || std::strncmp(uri, "fvm://", 6))
    {
        return false;
    }
    const char *colon = std::strchr(uri + 6, ':');
    if (!colon || colon == uri + 6)
    {
        return false;
    }
    const char *slash = std::strchr(colon + 1, '/');
    if (!slash)
    {
        return false;
    }
    unsigned long port = 0;
    for (const char *p = colon + 1; p < slash; ++p)
    {
        if (*p < '0' || *p > '9')
        {
            return false;
        }
        port = port * 10 + *p - '0';
        if (port > 65535)
        {
            return false;
        }
    }
    if (!port)
    {
        return false;
    }
    const char *second = std::strchr(slash + 1, '/');
    if (!second)
    {
        return false;
    }
    const char *third = std::strchr(second + 1, '/');
    if (!third || !third[1] || third[2])
    {
        return false;
    }

    /* Computation / Вычисление и обновление состояния. */
    r.uri = uri;
    r.host = fvm_detail::string(uri + 6, (size_t)(colon - uri - 6));
    r.session = fvm_detail::string(slash + 1, (size_t)(second - slash - 1));
    r.token = fvm_detail::string(second + 1, (size_t)(third - second - 1));
    r.port = (unsigned short)port;
    r.kind = (unsigned long)(third[1] - '0');
    return valid_hex(r.session) && valid_hex(r.token) &&
           (r.kind == 1 || r.kind == 8 || r.kind == FVM_FUNCTION_CAPABILITY_KIND);
}
} // namespace


/* Define FVM_ResourceBroker struct and its representation. */
struct FVM_ResourceBroker
{
    FVM_PortSync *sync;
    FVM_PortSocket *listener;
    FVM_PortThread *thread;
    unsigned long references;
    bool stopped;
    unsigned short port;
    fvm_detail::string host, session;
    fvm_detail::vector<Entry> entries;
    fvm_detail::vector<Peer> peers;
    unsigned int function_depth;                       /* Bounded nested calls on the single authority thread. */
    fvm_detail::vector<FunctionOwner> function_owners; /* [GC:] Exclusive function service heaps. */
    FVM_Runtime *runtime;
    size_t adapter_contexts;                           /* [GC:] Scoped graph-conversion contexts currently alive. */
    unsigned long adapter_requests;                    /* [GC:] Saturating graph-adapter creation counter. */
};

namespace
{ /* [GC:] A wire adapter owns only intermediate graph replicas, not client script execution state. */


#include "capability_client.inc"

#include "function_rpc.inc"


#include "capability_server.inc"
} // namespace


#include "capability_functions.inc"


#include "capability_lifetime.inc"
#include "capability_resource_import.inc"
#else


#include "capability_disabled.inc"
#endif


/* EN: Detach roots and release the broker on c.
 * RU: Снять корни c и отпустить его ссылку на брокер. */
void fvm_capability_context_cleanup(FVM_Context *c)
{
    fvm_function_context_cleanup(c);
    if (c->broker)
    {
        fvm_broker_release(c->broker);
        c->broker = 0;
    }
}


/* EN: Reclaim the heap and associate c with b.
 * RU: Вернуть кучу хосту и установить брокер b для c. */
extern "C" FVM_Result fvm_context_set_broker(FVM_Context *c, FVM_ResourceBroker *b)
{
    if (fvm_function_context_quiesce(c) != FVM_OK)
    {
        return FVM_ERROR;
    }
    if (!c || c->destroying)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (b)
    {
        FVM_Result r = fvm_broker_retain(b);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    fvm_capability_context_cleanup(c);
    c->broker = b;
    return FVM_OK;
}


/* EN: Return an allocated URI for o via out or clear out on failure.
 * RU: Вернуть выделенный адрес объекта o в out или очистить out при отказе. */
extern "C" FVM_Result fvm_broker_export(FVM_Context *c, FVM_Object *o, char **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    try
    {
        fvm_detail::string uri;
        FVM_Result r = fvm_capability_export(c, o, uri);
        if (r != FVM_OK)
        {
            return r;
        }
        *out = (char *)std::malloc(uri.size() + 1);
        if (!*out)
        {
            return FVM_OUT_OF_MEMORY;
        }
        std::memcpy(*out, uri.c_str(), uri.size() + 1);
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN: Import uri in c and return a local resource wrapper.
 * RU: Получить обёртку ресурса uri в контексте c. */
extern "C" FVM_Result fvm_broker_import(FVM_Context *c, const char *uri, FVM_Object **out)
{
    try
    {
        return fvm_capability_import(c, uri, 0, out);
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN: Open a remote channel by uri in c.
 * RU: Открыть в c удалённый канал по адресу uri. */
extern "C" FVM_Result fvm_channel_open_network(FVM_Context *c, const char *uri, FVM_Channel **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    FVM_Object *o = 0;
    try
    {
        FVM_Result r = fvm_capability_import(c, uri, 1, &o);
        if (r != FVM_OK)
        {
            return r;
        }
        r = fvm_channel_retain((FVM_Channel *)o->resource);
        if (r == FVM_OK)
        {
            *out = (FVM_Channel *)o->resource;
        }
        return r;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


#include "native_broker.inc"
