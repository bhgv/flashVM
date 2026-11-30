/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep only native route state in the weak live ADT proxy index.
 * RU: Хранить только состояние маршрута в слабом реестре живых ADT.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "kernel.h"
#include "live_ref_proxy.h"
#include "channel_value.h"
#include "channel_route.h"
#include "disvm/refcount.h"
#include "root_registry.h"
#include "../../native/terminal/ref_trace.h"
#include <limits.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

struct DVM_LiveRef
{
    struct DVM_LiveRef *next; /* Weak registry linkage under lock. */
    void *object; /* Weak local ADT identity, removed by its destructor. */
    DVM_Provider *peer; /* Exact endpoint, retained by the native lease. */
    DVM_ReturnedLease *lease; /* Owns the peer and releases it on the native closer. */
    DVM_Cancel *scope; /* Sticky cancellation of the issuing borrowed channel. */
    unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE]; /* Opaque object key on the exact route. */
    unsigned pins; /* Strong native pins including the shell's reference. */
    unsigned char token[STYX_CHANNEL_EXPORT_TOKEN_SIZE]; /* Opaque authenticated operation prefix. */
    int has_token; /* Use module lease framing when true. */
    int granted; /* Explicit wire address in the enclosing channel's grant scope. */
    int retained; /* Reverse lifetime pinned by its own fid, independent of scope. */
    DVM_GrantIdentity identity; /* Original address for echoing or reusing a grant. */
    DVM_LiveFieldLayout layout; /* Scalar ordinal at each compiled field offset. */
    uint32_t length; /* Fixed element count for an array alias. */
    char shape[STYX_SHAPE_MAX + 1]; /* Checked type of this capability. */
};


/* EN: Borrow the live operation's cancellation identity.
 * RU: Заимствовать действующий токен отмены обращения к полю. */
static DVM_Cancel *field_scope(const DVM_LiveRef *reference)
{
    return reference->retained ? dvm_returned_lease_scope(reference->lease) : reference->scope;
}

static pthread_mutex_t live_lock = PTHREAD_MUTEX_INITIALIZER; /* Protect weak shell identities and pin admission. */
static DVM_LiveRef *proxies; /* Managed shells are never rooted by this index. */
static unsigned live_count; /* Atomic fast-path hint for instructions without live operands. */


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
void dvm_live_ref_release(DVM_LiveRef *reference)
{
    if (reference && !__atomic_sub_fetch(&reference->pins, 1, __ATOMIC_ACQ_REL))
    {
        dvm_cancel_release(reference->scope);
        dvm_returned_lease_release(reference->lease);
        free(reference);
    }
}


/* [GC:] EN: Remove the weak identity before freeing the shell or sweeping it.
 * RU: Снять слабую запись до освобождения оболочки, включая проход GC. */
static void free_proxy(Heap *heap, int swept)
{
    void *object = H2D(void *, heap);
    pthread_mutex_lock(&live_lock);
    DVM_LiveRef **link = &proxies;
    while (*link && (*link)->object != object)
    {
        link = &(*link)->next;
    }
    DVM_LiveRef *binding = *link;
    if (binding)
    {
        *link = binding->next;
        __atomic_sub_fetch(&live_count, 1, __ATOMIC_RELEASE);
    }
    pthread_mutex_unlock(&live_lock);
    dvm_live_ref_release(binding);
    freeheap(heap, swept);
}


/* [GC:] EN: Retire the array shell and its element descriptor.
 * RU: Освободить представление индексации и дескриптор его элемента. */
static void free_array_proxy(Heap *heap, int swept)
{
    Type *element = H2D(Array *, heap)->t;
    if (element)
    {
        freetype(element);
    }
    free_proxy(heap, swept);
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_array_is_view(const void *object)
{
    return object && object != H && D2H(object)->t->free == free_array_proxy;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_ref_is_proxy(const void *object)
{
    return object && object != H && D2H(object)->t->free == free_proxy;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_ref_gc_eligible(const Heap *heap)
{
    return heap->t && !heap->t->np &&
        (heap->t->free == free_proxy || heap->t->free == free_array_proxy);
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
void dvm_live_ref_gc_finalize(Heap *heap)
{
    if (!dvm_live_ref_gc_eligible(heap) || dvm_refcount_load_u(&heap->ref))
    {
        abort();
    }
    heap->t->free(heap, 0);
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_ref_present(void)
{
    return __atomic_load_n(&live_count, __ATOMIC_ACQUIRE) != 0;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
DVM_LiveRef *dvm_live_ref_acquire(const void *object)
{
    DVM_LiveRef *entry = NULL;
    pthread_mutex_lock(&live_lock);
    for (DVM_LiveRef *current = proxies; current; current = current->next)
    {
        if (current->object == object)
        {
            if (__atomic_load_n(&current->pins, __ATOMIC_RELAXED) < UINT_MAX)
            {
                __atomic_add_fetch(&current->pins, 1, __ATOMIC_RELAXED);
                entry = current;
            }
            break;
        }
    }
    pthread_mutex_unlock(&live_lock);
    return entry;
}

/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
DVM_ReturnedLease *dvm_live_ref_lease(const void *object)
{
    DVM_LiveRef *reference = dvm_live_ref_acquire(object);
    DVM_ReturnedLease *lease = reference ? reference->lease : NULL;
    dvm_live_ref_release(reference);
    return lease;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
const DVM_LiveFieldLayout *dvm_live_ref_layout(const DVM_LiveRef *reference)
{
    return &reference->layout;
}


/* [GC:] EN: Allocate zeroed scalar field storage behind the protected VM boundary.
 * RU: Выделить нулевые скалярные поля за границей обработки исключений VM. */
typedef struct ShellAllocation
{
    Type *type; /* Borrowed scalar layout descriptor through allocation. */
    void *object; /* Managed owner only after success. */
    const DVM_LiveRef *binding; /* Borrowed checked identity and optional array layout. */
} ShellAllocation;


/* [GC:] EN: Allocate one shell, or let the caller catch the allocator error.
 * RU: Выделить одну оболочку. Исключение аллокатора перехватит вызывающий. */
static int allocate_shell(void *opaque)
{
    ShellAllocation *allocation = opaque;
    allocation->object = H2D(void *, heapz(allocation->type));
    if (allocation->binding->shape[0] == 'a')
    {
        const StyxScalarLayout *layout = &allocation->binding->layout.frame;
        unsigned char map = 0;
        for (size_t i = 0; i < layout->count; i++)
        {
            if (layout->pointers & (1U << i))
            {
                map |= 0x80U >> (layout->offset[i] / sizeof(WORD));
            }
        }
        Type *element = dtype(freeheap, (int)layout->size, &map, !!map);
        if (!element)
        {
            return 0;
        }
        Array *array = allocation->object;
        array->t = element;
        array->len = allocation->binding->length;
        array->root = H;
        array->data = (unsigned char *)(array + 1);
        for (size_t i = 0; map && i < allocation->binding->length; ++i)
        {
            initmem(element, array->data + i * layout->size);
        }
    }
    return 1;
}


/* EN: Compare the endpoint's scope and token, including the reverse-only case.
 * RU: Сверить область и токен маршрута, включая встречную выдачу без токена. */
static int same_route(const DVM_LiveRef *reference, DVM_Provider *peer, DVM_Cancel *scope,
    const unsigned char *token)
{
    return reference->peer == peer && reference->scope == scope && reference->has_token == (token != NULL) &&
        (!token || !memcmp(reference->token, token, sizeof(reference->token)));
}


/* [GC:] EN: Find a still-live local alias while the caller holds the index lock.
 * RU: Найти живой локальный алиас под блокировкой реестра. */
static void *find_alias(const DVM_LiveRef *candidate)
{
    for (DVM_LiveRef *entry = proxies; entry; entry = entry->next)
    {
        int same = entry->granted && candidate->granted && entry->scope == candidate->scope &&
            dvm_grant_identity_equal(&entry->identity, &candidate->identity);
        if (!memcmp(entry->key, candidate->key, sizeof(entry->key)) &&
            (same || same_route(entry, candidate->peer, candidate->scope,
                candidate->has_token ? candidate->token : NULL)) &&
            !strcmp(entry->shape, candidate->shape) && entry->length == candidate->length &&
            dvm_refcount_retain_u(&D2H(entry->object)->ref) == DVM_REFCOUNT_LIVE)
        {
            return entry->object;
        }
    }
    return NULL;
}


/* [GC:] EN: Publish an immutable binding or reuse an alias installed by a peer resident.
 * RU: Опубликовать неизменяемую привязку или повторно использовать готовый алиас. */
static void *publish_shell(DVM_LiveRef *binding)
{
    pthread_mutex_lock(&live_lock);
    void *object = find_alias(binding);
    if (!object && __atomic_load_n(&live_count, __ATOMIC_RELAXED) < UINT_MAX)
    {
        binding->next = proxies;
        proxies = binding;
        __atomic_add_fetch(&live_count, 1, __ATOMIC_RELEASE);
        pthread_mutex_unlock(&live_lock);
        return binding->object;
    }
    pthread_mutex_unlock(&live_lock);
    destroy(binding->object);
    dvm_live_ref_release(binding);
    return object;
}


/* EN: Reuse or publish a checked proxy using the candidate's borrowed route pins.
 * RU: Повторить или опубликовать проверенный прокси, заимствуя ссылки маршрута. */
static void *decode_proxy(const char *shape, const unsigned char *key, DVM_LiveRef *candidate)
{
    const char *end = styxshape_end(shape);
    candidate->pins = 1;
    memcpy(candidate->key, key, sizeof(candidate->key));
    if (!candidate->peer || !candidate->scope || dvm_cancel_requested(candidate->scope) || !end ||
        end - shape > STYX_SHAPE_MAX || !dvm_live_field_layout(shape, &candidate->layout))
    {
        return NULL;
    }
    memcpy(candidate->shape, shape, (size_t)(end - shape));
    pthread_mutex_lock(&live_lock);
    void *object = find_alias(candidate);
    pthread_mutex_unlock(&live_lock);
    if (object)
    {
        return object;
    }

    DVM_LiveRef *binding = malloc(sizeof(*binding));
    if (!binding || !dvm_cancel_retain(candidate->scope))
    {
        free(binding);
        return NULL;
    }
    *binding = *candidate;
    if (candidate->lease)
    {
        binding->lease = dvm_returned_lease_retain(candidate->lease) ? candidate->lease : NULL;
    }
    else
    {
        binding->lease = dvm_returned_lease_create(candidate->peer);
    }
    if (binding->lease && candidate->retained)
    {
        DVM_VfsHandle pin = {0};
        int held = dvm_live_fields_hold(candidate->peer, candidate->scope, &pin) &&
            dvm_returned_lease_take(binding->lease, &pin);
        dvm_vfs_close(&pin);
        if (!held)
        {
            dvm_live_ref_release(binding);
            return NULL;
        }
    }
    size_t extent = (candidate->layout.frame.size + 7U) & ~(size_t)7U;
    int array = candidate->shape[0] == 'a';
    if (array)
    {
        size_t width = candidate->layout.frame.size;
        if (candidate->length > (INT_MAX - sizeof(Array)) / width)
        {
            dvm_live_ref_release(binding);
            return NULL;
        }
        extent = sizeof(Array) + candidate->length * width;
    }
    ShellAllocation allocation = {.type = binding->lease ?
        dtype(array ? free_array_proxy : free_proxy, (int)extent, NULL, 0) : NULL, .binding = binding};
    int valid = allocation.type && kprotect(allocate_shell, &allocation);
    freetype(allocation.type);
    if (!valid)
    {
        if (allocation.object)
        {
            destroy(allocation.object);
        }
        dvm_live_ref_release(binding);
        return NULL;
    }
    binding->object = allocation.object;
    return publish_shell(binding);
}

/* EN: Borrow which lease, if any, can issue a field grant on this message.
 * RU: Получить заимствованную аренду, выдающую поля для текущего сообщения. */
static DVM_ReturnedLease *exports_for_message(DVM_CallChannels *channels)
{
    if (channels->persistent)
    {
        return channels->persistent;
    }
    return channels->imports ? channels->imports->lease : dvm_channel_route_live_exports(channels->message);
}


/* EN: Use a stable native scope for exact grant identity and echoes.
 * RU: Использовать стабильную нативную область для идентичности и возврата выдачи. */
static DVM_Cancel *message_scope(DVM_CallChannels *channels)
{
    if (channels->imports && channels->imports->lease)
    {
        return dvm_returned_lease_scope(channels->imports->lease);
    }
    return channels->live_scope ? channels->live_scope : channels->message;
}


#include "live_ref_grant.inc"


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_ref_encode(DVM_CallChannels *channels, const char *shape, void *object,
    unsigned char index, void *bytes, size_t capacity, size_t *size)
{
    if (!channels)
    {
        return 0;
    }
    DVM_LiveRef *proxy = dvm_live_ref_acquire(object);
    unsigned char address[STYX_CHANNEL_FIELD_ADDRESS_SIZE] = {index};
    unsigned char source[STYX_CHANNEL_FIELD_KEY_SIZE];
    int result = 0;
    if (proxy)
    {
        memcpy(source, proxy->key, sizeof(source));
        const char *end = styxshape_end(shape);
        if (!end || dvm_cancel_requested(field_scope(proxy)) || strlen(proxy->shape) != (size_t)(end - shape) ||
            memcmp(proxy->shape, shape, (size_t)(end - shape)))
        {
            result = -1;
        }
        else if (same_route(proxy, channels->live_peer, channels->message, channels->live_token))
        {
            memcpy(address + 1, proxy->key, sizeof(proxy->key));
            result = fvm_srecord_write(STYX_MANAGED_LIVE_REF_TAG, address, sizeof(address),
                bytes, capacity, size) == FVM_S_OK ? 1 : -1;
        }
        else if (proxy->granted && proxy->scope == message_scope(channels))
        {
            memcpy(address + 1, proxy->key, sizeof(proxy->key));
            result = write_live_grant(address, &proxy->identity, proxy->retained, bytes, capacity, size);
        }
        dvm_live_ref_release(proxy);
    }
    if (result)
    {
        return result;
    }
    if (channels->live_fields)
    {
        result = dvm_live_fields_export(channels->live_fields, object, shape, address + 1) &&
            fvm_srecord_write(STYX_MANAGED_LIVE_REF_TAG, address, sizeof(address), bytes, capacity, size) == FVM_S_OK ? 1 : -1;
    }
    else
    {
        DVM_ReturnedLease *exports = exports_for_message(channels);
        if (dvm_returned_lease_live(exports))
        {
            DVM_GrantIdentity identity;
            result = dvm_returned_lease_grant_ref(exports, object, shape, &identity, address + 1) ?
                write_live_grant(address, &identity, dvm_returned_lease_live(exports) > 1, bytes, capacity, size) : -1;
        }
    }
    if (result > 0)
    {
        styx_trace_ref("disvm", proxy ? "relay" : "issue", address + 1, proxy ? source : NULL, 0, 0, 0, 1);
    }
    return proxy && !result ? -1 : result;
}


#include "live_ref_exchange.inc"


#include "shared_mapped.h"
#include "shared_bytes.h"
#include "live_array_span.inc"
#include "live_array_proxy.inc"
