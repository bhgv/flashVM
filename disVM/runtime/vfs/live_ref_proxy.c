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
#include "disvm/refcount.h"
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
    DVM_LiveFieldLayout layout; /* Scalar ordinal at each compiled field offset. */
    char shape[STYX_SHAPE_MAX + 1]; /* Checked type of this capability. */
};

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


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_ref_is_proxy(const void *object)
{
    return object && object != H && D2H(object)->t->free == free_proxy;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_ref_gc_eligible(const Heap *heap)
{
    return heap->t && heap->t->free == free_proxy && !heap->t->np;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
void dvm_live_ref_gc_finalize(Heap *heap)
{
    if (!dvm_live_ref_gc_eligible(heap) || dvm_refcount_load_u(&heap->ref))
    {
        abort();
    }
    free_proxy(heap, 0);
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
} ShellAllocation;


/* [GC:] EN: Allocate one shell, or let the caller catch the allocator error.
 * RU: Выделить одну оболочку. Исключение аллокатора перехватит вызывающий. */
static int allocate_shell(void *opaque)
{
    ShellAllocation *allocation = opaque;
    allocation->object = H2D(void *, heapz(allocation->type));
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
        if (!memcmp(entry->key, candidate->key, sizeof(entry->key)) &&
            same_route(entry, candidate->peer, candidate->scope, candidate->has_token ? candidate->token : NULL) &&
            !strcmp(entry->shape, candidate->shape) &&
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


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
void *dvm_live_ref_decode(DVM_CallChannels *channels, const char *shape,
    const unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE])
{
    if (!channels || !key)
    {
        return NULL;
    }
    if (channels->live_fields)
    {
        return dvm_live_fields_original(channels->live_fields, shape, key);
    }
    const char *end = styxshape_end(shape);
    DVM_LiveRef candidate = {.peer = channels->live_peer, .scope = channels->message, .pins = 1};
    memcpy(candidate.key, key, sizeof(candidate.key));
    if (!candidate.peer || !candidate.scope || dvm_cancel_requested(candidate.scope) || !end ||
        end - shape > STYX_SHAPE_MAX || !dvm_live_field_layout(shape, &candidate.layout))
    {
        return NULL;
    }
    memcpy(candidate.shape, shape, (size_t)(end - shape));
    if (channels->live_token)
    {
        candidate.has_token = 1;
        memcpy(candidate.token, channels->live_token, sizeof(candidate.token));
    }
    pthread_mutex_lock(&live_lock);
    void *object = find_alias(&candidate);
    pthread_mutex_unlock(&live_lock);
    if (object)
    {
        return object;
    }

    DVM_LiveRef *binding = malloc(sizeof(*binding));
    if (!binding || !dvm_cancel_retain(candidate.scope))
    {
        free(binding);
        return NULL;
    }
    *binding = candidate;
    if (channels->persistent)
    {
        binding->lease = dvm_returned_lease_retain(channels->persistent) ? channels->persistent : NULL;
    }
    else
    {
        binding->lease = dvm_returned_lease_create(candidate.peer);
    }
    size_t extent = (candidate.layout.frame.size + 7U) & ~(size_t)7U;
    ShellAllocation allocation = {.type = binding->lease ? dtype(free_proxy, (int)extent, NULL, 0) : NULL};
    int valid = allocation.type && kprotect(allocate_shell, &allocation);
    freetype(allocation.type);
    if (!valid)
    {
        dvm_live_ref_release(binding);
        return NULL;
    }
    binding->object = allocation.object;
    return publish_shell(binding);
}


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
    int valid = 0;
    if (proxy)
    {
        const char *end = styxshape_end(shape);
        if (same_route(proxy, channels->live_peer, channels->message, channels->live_token) &&
            !dvm_cancel_requested(proxy->scope) && end &&
            strlen(proxy->shape) == (size_t)(end - shape) &&
            !memcmp(proxy->shape, shape, (size_t)(end - shape)))
        {
            memcpy(address + 1, proxy->key, sizeof(proxy->key));
            valid = 1;
        }
        dvm_live_ref_release(proxy);
    }
    else if (channels->live_fields)
    {
        valid = dvm_live_fields_export(channels->live_fields, object, shape, address + 1);
    }
    return valid && fvm_srecord_write(STYX_MANAGED_LIVE_REF_TAG, address, sizeof(address), bytes, capacity, size) == FVM_S_OK;
}


/* EN: Transfer one request and keep the returned frame in caller storage.
 * RU: Передать один запрос и оставить кадр ответа в буфере вызывающего. */
static int field_exchange(DVM_LiveRef *reference, unsigned slot, unsigned long tag,
    const void *value, size_t size, unsigned char reply[DVM_LIVE_FIELD_RECORD_CAPACITY], FVM_SRecord *record)
{
    if (slot >= reference->layout.frame.count || dvm_cancel_requested(reference->scope))
    {
        return 0;
    }
    unsigned char address[STYX_CHANNEL_FIELD_ADDRESS_SIZE] = {slot};
    memcpy(address + 1, reference->key, sizeof(reference->key));
    unsigned char request[DVM_LIVE_FIELD_RECORD_CAPACITY];
    size_t sent, received, extent;
    return fvm_srecord_write_pair(tag, address, sizeof(address), value, size,
            request, sizeof(request), &sent) == FVM_S_OK &&
        dvm_live_fields_exchange(reference->peer, reference->scope, reference->has_token ? reference->token : NULL,
            request, sent, reply, DVM_LIVE_FIELD_RECORD_CAPACITY, &received) &&
        fvm_srecord_read(reply, received, DVM_LIVE_FIELD_RECORD_CAPACITY, record, &extent) == FVM_S_OK &&
        extent == received && record->tag == DVM_CHANNEL_BUS_TYPED_REPLY && record->size;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
DVM_LiveFieldResult dvm_live_ref_access(DVM_LiveRef *reference, unsigned slot, int write,
    void *scalar, const void *expected)
{
    if (slot >= reference->layout.frame.count || dvm_cancel_requested(reference->scope))
    {
        return DVM_LIVE_FIELD_FAILED;
    }
    const char kind = reference->layout.kind[slot];
    unsigned char value[2U * STYX_SCALAR_RECORD_CAPACITY];
    unsigned char reply[DVM_LIVE_FIELD_RECORD_CAPACITY];
    size_t size = 0;
    FVM_SRecord record;
    unsigned long tag = write ? STYX_CHANNEL_FIELD_WRITE_TAG : STYX_CHANNEL_FIELD_READ_TAG;
    if (write)
    {
        size_t replacement;
        if ((expected && !dvm_live_field_encode(kind, expected, value, sizeof(value), &size)) ||
            !dvm_live_field_encode(kind, scalar, value + size, sizeof(value) - size, &replacement))
        {
            return DVM_LIVE_FIELD_FAILED;
        }
        tag = expected ? STYX_CHANNEL_FIELD_COMPARE_WRITE_TAG : STYX_CHANNEL_FIELD_WRITE_TAG;
        size += replacement;
    }
    if (!field_exchange(reference, slot, tag, value, size, reply, &record))
    {
        return DVM_LIVE_FIELD_FAILED;
    }
    if (expected && record.size == 1 && !record.payload[0])
    {
        return DVM_LIVE_FIELD_CONFLICT;
    }
    return record.payload[0] == 1 && (write ? record.size == 1 :
        dvm_live_field_decode(kind, record.payload + 1, record.size - 1, scalar)) ?
        DVM_LIVE_FIELD_OK : DVM_LIVE_FIELD_FAILED;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_ref_string(DVM_LiveRef *reference, unsigned slot, int write, struct DVM_StyxValueFrame *frame)
{
    if (slot >= reference->layout.frame.count || reference->layout.kind[slot] != 's')
    {
        return 0;
    }
    unsigned char value[STYX_LIVE_STRING_FRAME], reply[DVM_LIVE_FIELD_RECORD_CAPACITY];
    size_t size = 0;
    FVM_SRecord record;
    unsigned long tag = write ? STYX_CHANNEL_FIELD_WRITE_TAG : STYX_CHANNEL_FIELD_READ_TAG;
    return (!write || dvm_live_string_encode(frame, value, sizeof(value), &size)) &&
        field_exchange(reference, slot, tag, value, size, reply, &record) && record.payload[0] == 1 &&
        (write ? record.size == 1 : dvm_live_string_decode(record.payload + 1, record.size - 1, frame));
}
