/* Copyright (c) 2026 bhgv
 * [GC:] EN: Associate byte buffers with application domains without caching
 * pointers to resizable byte storage. Subscriptions are weak and owner-local.
 * RU: Связать буферы с доменами без кэширования указателей на изменяемую память.
 * Подписки слабые и локальны для потока-владельца.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "domain_memory.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../gc/common/weak_object.hpp"
#include "../core/object_root_scope.hpp"
#include <memory>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const unsigned long AssignedMemory = LibraryFifth; /* Strong edge to the selected ByteArray. */
const unsigned long ScratchMemory = LibraryFifth + 1U; /* Private, non-exposed default ByteArray. */
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
ByteArray::~ByteArray()
{
    release_shared();
    for (size_t i = 0; i < domains_.size(); ++i)
    {
        delete domains_[i];
    }
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArray::subscribe(FVM_Object &domain)
{
    unsubscribe(domain);
    std::auto_ptr<FVM_WeakObjectRef> edge(new FVM_WeakObjectRef(domain));
    const bool first = domains_.empty();
    domains_.push_back(edge.get());
    if (arena_ && first)
    {
        const FVM_Result status = arena_->subscribe(shared_id_);
        if (status != FVM_OK)
        {
            domains_.pop_back();
            return status;
        }
    }
    edge.release();
    return FVM_OK;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
void ByteArray::unsubscribe(const FVM_Object &domain)
{
    const bool had = !domains_.empty();
    for (size_t i = domains_.size(); i > 0; --i)
    {
        FVM_WeakObjectRef *edge = domains_[i - 1];
        if (!edge->get() || edge->get() == &domain)
        {
            delete edge;
            domains_.erase(domains_.begin() + i - 1);
        }
    }
    if (arena_ && had && domains_.empty())
    {
        arena_->unsubscribe(shared_id_);
    }
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
bool ByteArray::domain_subscribed()
{
    const bool had = !domains_.empty();
    for (size_t i = domains_.size(); i > 0; --i)
    {
        FVM_WeakObjectRef *edge = domains_[i - 1];
        if (!edge->get())
        {
            delete edge;
            domains_.erase(domains_.begin() + i - 1);
        }
    }
    if (arena_ && had && domains_.empty())
    {
        arena_->unsubscribe(shared_id_);
    }
    return !domains_.empty();
}


/* EN/RU: See domain_memory.hpp. / См. domain_memory.hpp. */
bool domain_memory_supported(FVM_Context *context)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    return movie && movie->swf_version >= FVM_SWF_VERSION_10;
}


/* EN/RU: See domain_memory.hpp. / См. domain_memory.hpp. */
FVM_Value domain_memory_value(FVM_Object &domain)
{
    return object(load_object(&domain, AssignedMemory));
}


/* EN/RU: See domain_memory.hpp. / См. domain_memory.hpp. */
FVM_Result set_domain_memory(FVM_Object &domain, const FVM_Value &input)
{
    FVM_Context *context = domain.owner;
    ByteArray *prior = byte_array(context, domain_memory_value(domain));
    ByteArray *next = byte_array(context, input);
    if (!next && input.type != FVM_VALUE_NULL && input.type != FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeTypeError, "domainMemory must be a ByteArray", FVM_AVM2_COERCION_ERROR);
    }
    bool too_short = false;
    if (next)
    {
        ByteArrayReadAccess access(*next);
        too_short = access.data().size() < MinDomainMemory;
    }
    if (too_short)
    {
        return raise_error(context, NativeRangeError, "domainMemory is too short", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    if (prior == next)
    {
        return FVM_OK;
    }
    if (next)
    {
        const FVM_Result status = next->subscribe(domain);
        if (status != FVM_OK)
        {
            return status == FVM_INVALID_ARGUMENT ?
                raise_error(context, NativeRangeError, "domainMemory is too short", FVM_AVM2_BYTES_RANGE_ERROR) : status;
        }
    }
    try
    {
        domain.indexed[AssignedMemory] = next ? input : object(0);
    }
    catch (...)
    {
        if (next)
        {
            next->unsubscribe(domain);
        }
        throw;
    }
    if (prior)
    {
        prior->unsubscribe(domain);
    }
    return FVM_OK;
}


/* EN/RU: See domain_memory.hpp. / См. domain_memory.hpp. */
FVM_Result current_domain_memory(Script &script, ByteArray *&out)
{
    FVM_Value scope;
    FVM_Result status = application_domain(*script.movie.resource, scope);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object &domain = *scope.object;
    FVM_ObjectRootScope root(script.context, &domain);
    FVM_Value memory = domain_memory_value(domain);
    if (memory.type == FVM_VALUE_NULL)
    {
        memory = object(load_object(&domain, ScratchMemory));
        if (memory.type == FVM_VALUE_NULL)
        {
            status = new_byte_array(script, memory);
            if (status != FVM_OK)
            {
                return status;
            }
            FVM_ObjectRootScope scratch(script.context, memory.object);
            ByteArray *bytes = byte_array(script.context, memory);
            status = resize_byte_array(script, bytes->data, MinDomainMemory);
            if (status != FVM_OK)
            {
                return status;
            }
            domain.indexed[ScratchMemory] = memory;
        }
    }
    ByteArray *bytes = byte_array(script.context, memory);
    if (!bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: A native producer must not bypass the minimum-size invariant.
     * RU: Нативный источник не должен обходить проверку минимального размера. */
    bool valid;
    {
        ByteArrayReadAccess access(*bytes);
        valid = access.data().size() >= MinDomainMemory;
    }
    if (!valid)
    {
        return raise_error(script.context, NativeRangeError, "domainMemory is too short", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    out = bytes;
    return FVM_OK;
}


/* EN/RU: See domain_memory.hpp. / См. domain_memory.hpp. */
FVM_Result check_domain_memory_length(FVM_Context *context, ByteArray &bytes, size_t length)
{
    if (length < MinDomainMemory && bytes.domain_subscribed())
    {
        return raise_error(context, NativeRangeError, "domainMemory cannot shrink below its minimum",
            FVM_AVM2_BYTES_RANGE_ERROR);
    }
    return FVM_OK;
}
}
