/* FlashVM: C embedding API: transfer.
 * File: src/capi/transfer_c.cpp.
 */

#include "../../ports/channel_sync.h"
#include "../../ports/thread_port.h"
#include "../core/capability_internal.hpp"
#include "../core/channel_packet.h"
#include "../core/exception_internal.hpp"
#include "../core/runtime.hpp"
#include "../core/string_internal.hpp"
#include "../core/transfer_resource.hpp"
#include "graph_slot_reader.hpp"
#include "local_cells.hpp"
#include "variable_refs.hpp"
#include "flashvm/debug.h"
#include "flashvm/extensions.h"
#include "flashvm/mutex.h"
#include "flashvm/serialization.h"
#include "flashvm/transfer.h"
#include "flashvm/worker.h"
#include "flashvm/sunified.h"
#include <climits>
#include <cstdlib>
#include <cstring>
#include <new>

namespace
{ /* Define Resource struct and its representation. */


struct Resource
{
    int kind;
    void *handle;
    unsigned long origin;
};
struct Packet;
Packet *queued_packets = 0;


/* Unregister packet. */
void unregister_packet(Packet *);


/* Define Packet struct and its representation. */
struct Packet
{
    Packet *next;
    FVM_Channel *target;
    fvm_detail::vector<Resource> resources;
    fvm_detail::vector<FVM_WorkerValue *> refs; /* Explicit Ref leases for a worker graph. */
    unsigned long references;
    unsigned char *data;
    size_t size;
    FVM_LocalCell *cell; /* Optional explicit reference on a process-local queue. */
    bool worker_input; /* Private capability table belongs to a worker graph. */
    bool use_session; /* Worker may return leases through the inherited session. */


    /* Initialize Packet and its owned state. */
    Packet() : next(0), target(0), references(1), data(0), size(0), cell(0), worker_input(false), use_session(false)
    {
    }


    /* Release the resources owned by this Packet instance. */
    ~Packet()
    {


        /* Computation / Вычисление и обновление состояния. */
        unregister_packet(this);
        fvm_local_cell_release(cell);
        fvm_serialized_free(data);
        for (size_t i = 0; i < refs.size(); ++i)
        {
            fvm_worker_value_free(refs[i]);
        }
        for (size_t i = 0; i < resources.size(); ++i)
        {
            if (resources[i].kind == 8)
            {
                fvm_mutex_release((FVM_Mutex *)resources[i].handle);
            }
            else
            {
                fvm_channel_release((FVM_Channel *)resources[i].handle);
            }
        }
    }
};

/* Define RegistryScope struct and its representation. */
struct RegistryScope
{ /* Initialize Registry Scope and its owned state. */


    RegistryScope()
    {
        fvm_port_registry_lock();
    }


    /* Release the resources owned by this RegistryScope instance. */
    ~RegistryScope()
    {
        fvm_port_registry_unlock();
    }
};


/* Unregister packet. */
void unregister_packet(Packet *p)
{
    RegistryScope guard;
    if (!p->target)
    {
        return;
    }
    Packet **link = &queued_packets;
    while (*link != p)
    {
        link = &(*link)->next;
    }

    /* Computation / Вычисление и обновление состояния. */
    *link = p->next;
    p->target = 0;
    p->next = 0;
}

/* Queue-owned capability cycles otherwise retain channels forever. Reserve an
   edge before publishing the packet so concurrent opposite sends cannot race.
   Only native handles are compared; no channel locks are taken under this lock. */


/* Register packet. */
FVM_Result register_packet(Packet *packet, FVM_Channel *target)
{
    RegistryScope guard;
    try
    {
        fvm_detail::vector<FVM_Channel *> reachable;
        for (size_t i = 0; i < packet->resources.size(); ++i)
        {
            if (packet->resources[i].kind == 1)
            {
                reachable.push_back((FVM_Channel *)packet->resources[i].handle);
            }
        }
        for (size_t i = 0; i < reachable.size(); ++i)
        {
            if (reachable[i] == target)
            {
                return FVM_UNSUPPORTED;
            }
            for (Packet *p = queued_packets; p; p = p->next)
            {
                if (p->target == reachable[i])
                {
                    for (size_t j = 0; j < p->resources.size(); ++j)
                    {
                        if (p->resources[j].kind == 1)
                        {
                            FVM_Channel *next = (FVM_Channel *)p->resources[j].handle;
                            bool seen = false;
                            for (size_t k = 0; k < reachable.size(); ++k)
                            {
                                if (reachable[k] == next)
                                {
                                    seen = true;
                                }
                            }
                            if (!seen)
                            {
                                if (reachable.size() >= 65536)
                                {
                                    return FVM_UNSUPPORTED;
                                }
                                reachable.push_back(next);
                            }
                        }
                    }
                }
            }
        }
        packet->target = target;
        packet->next = queued_packets;
        queued_packets = packet;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Release the current value. */
void release(void *packet)
{
    Packet *p = (Packet *)packet;
    fvm_port_registry_lock();
    bool last = --p->references == 0;
    fvm_port_registry_unlock();
    if (last)
    {
        delete p;
    }
}


/* Retain packet. */
FVM_Result retain_packet(void *packet)
{
    Packet *p = (Packet *)packet;
    fvm_port_registry_lock();
    FVM_Result r = p->references == ULONG_MAX ? FVM_ERROR : FVM_OK;
    if (r == FVM_OK)
    {
        ++p->references;
    }
    fvm_port_registry_unlock();
    return r;
}


/* Define ResourceScope struct and its representation. */
struct ResourceScope
{
    FVM_Context *context;
    void *previous;


    /* Initialize Resource Scope and its owned state. */
    ResourceScope(FVM_Context *c, Packet *p) : context(c), previous(c->transfer_resources)
    {
        c->transfer_resources = p;
    }


    /* Release the resources owned by this ResourceScope instance. */
    ~ResourceScope()
    {
        context->transfer_resources = previous;
    }
};
} // namespace


#include "worker_records.inc"


#include "worker_local_input.inc"


/* Capture transfer resource. */
FVM_Result fvm_transfer_capture_resource(FVM_Context *c, FVM_Object *o, unsigned long *token)
{
    if (!c->transfer_resources || !o->resource ||
        (o->resource_kind != FVM_RESOURCE_CHANNEL && o->resource_kind != FVM_RESOURCE_MUTEX))
    {
        return FVM_UNSUPPORTED;
    }
    Packet *p = (Packet *)c->transfer_resources;
    for (size_t i = 0; i < p->resources.size(); ++i)
    {
        if (p->resources[i].kind == o->resource_kind && p->resources[i].handle == o->resource)
        {
            *token = (unsigned long)i;
            return FVM_OK;
        }
    }

    /* Initialization / Инициализация локального состояния. */
    int closed = 0;
    FVM_Result status = o->resource_kind == FVM_RESOURCE_MUTEX
                            ? fvm_mutex_is_closed((FVM_Mutex *)o->resource, &closed)
                            : fvm_channel_is_closed((FVM_Channel *)o->resource, &closed);
    if (status != FVM_OK || closed)
    {
        fvm_resource_fault(c, closed ? FVM_RESOURCE_CLOSED : FVM_RESOURCE_DISCONNECTED, 0, "capability.send", 0);
        fvm_resource_fault_resource(c, o->resource_kind, o->resource, o->resource_origin);
        fvm_debug_resource_error(c, 0, "capability.send", 0);
        return FVM_ERROR;
    }
    Resource resource;

    /* Computation / Вычисление и обновление состояния. */
    resource.kind = o->resource_kind;
    resource.handle = o->resource;
    resource.origin = o->resource_origin;
    FVM_Result r = resource.kind == 8 ? fvm_mutex_retain((FVM_Mutex *)resource.handle)
                                      : fvm_channel_retain((FVM_Channel *)resource.handle);
    if (r != FVM_OK)
    {
        return r;
    }
    try
    {
        p->resources.push_back(resource);
    }
    catch (...)
    {
        if (resource.kind == 8)
        {
            fvm_mutex_release((FVM_Mutex *)resource.handle);
        }
        else
        {
            fvm_channel_release((FVM_Channel *)resource.handle);
        }
        return FVM_OUT_OF_MEMORY;
    }
    *token = (unsigned long)p->resources.size() - 1;
    return FVM_OK;
}


/* Restore transfer resource. */
FVM_Result fvm_transfer_restore_resource(FVM_Context *c, unsigned long kind, unsigned long token, FVM_Object **out)
{
    if (!c->transfer_resources)
    {
        return FVM_UNSUPPORTED;
    }
    Packet *p = (Packet *)c->transfer_resources;
    if (token >= p->resources.size() || kind != (unsigned long)p->resources[token].kind)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    Resource &r = p->resources[token];
    int closed = 0;
    FVM_Result status = kind == 8 ? fvm_mutex_is_closed((FVM_Mutex *)r.handle, &closed)
                                  : fvm_channel_is_closed((FVM_Channel *)r.handle, &closed);
    if (status != FVM_OK || closed)
    {
        fvm_resource_fault(c, closed ? FVM_RESOURCE_CLOSED : FVM_RESOURCE_DISCONNECTED, 0, "capability.recv", 0);
        fvm_resource_fault_resource(c, kind, r.handle, r.origin);
        fvm_debug_resource_error(c, 0, "capability.recv", 0);
        return FVM_ERROR;
    }
    FVM_Result result = kind == 8 ? fvm_extensions_wrap_mutex(c, (FVM_Mutex *)r.handle, out)
                                  : fvm_extensions_wrap_channel(c, (FVM_Channel *)r.handle, out);
    if (result == FVM_OK && kind == 1)
    {
        (*out)->resource_origin = r.origin;
    }
    return result;
}


#include "channel_value_transfer.inc"
