/* Copyright (c) 2026 bhgv
 * EN: Detached snapshots and conditional native ByteArray publication.
 * RU: Отдельные снимки и условная публикация нативной ByteArray.
 */
#include "activation.hpp"
#include "byte_array_shared.hpp"
#include "domain_memory.hpp"
#include "byte_array_ids.h"
#include "host_bindings.hpp"
#include <algorithm>
#include <cstring>
#include <new>

namespace fvm_avm2
{


/* EN/RU: Contract / Договор — byte_array_shared.hpp. */
FVM_Result snapshot_byte_range(const ByteArrayReadAccess &access, FVM_ExecutionWorkScope &work,
    size_t start, size_t size, size_t limit, Bytes &out)
{
    const Bytes &data = access.data();
    if (start > data.size() || size > data.size() - start)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (size > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result status = charge_byte_array(work, size);
    if (status != FVM_OK)
    {
        return status;
    }
    try
    {
        Bytes snapshot(size);
        if (size)
        {
            std::memcpy(snapshot.begin(), data.begin() + start, size);
        }
        out.swap(snapshot);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    return FVM_OK;
}


/* EN/RU: Contract / Договор — byte_array_shared.hpp. */
FVM_Result snapshot_byte_array(const ByteArray &bytes, FVM_ExecutionWorkScope &work,
    size_t limit, Bytes &out)
{
    ByteArrayReadAccess access(bytes);
    return snapshot_byte_range(access, work, 0, std::min(bytes.read_end, access.data().size()), limit, out);
}


/* EN/RU: Contract / Договор — byte_array_shared.hpp. */
FVM_Result snapshot_visible_byte_range(const ByteArray &bytes, FVM_ExecutionWorkScope &work,
    size_t offset, size_t size, size_t limit, Bytes &out)
{
    ByteArrayReadAccess access(bytes);
    const size_t end = std::min(bytes.read_end, access.data().size());
    if (offset > end || size > end - offset)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return snapshot_byte_range(access, work, offset, size, limit, out);
}


/* EN/RU: Contract / Договор — byte_array_shared.hpp. */
FVM_Result ByteArrayWriteAccess::replace_if_equal(Script &script, const Bytes &expected, Bytes &replacement)
{
    if (!arena_)
    {
        return FVM_INVALID_ARGUMENT;
    }
    SharedByteSlot &slot = arena_->slots_[writable_.shared_id_];
    Bytes &data = slot.data;
    if (data.size() != expected.size())
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result status = charge_byte_array(script, data.size());
    if (status != FVM_OK)
    {
        return status;
    }
    if (!data.empty() && std::memcmp(data.begin(), expected.begin(), data.size()))
    {
        return FVM_NOT_FOUND;
    }
    return replace(script.context, replacement);
}


/* EN/RU: Contract / Договор — byte_array_shared.hpp. */
FVM_Result ByteArrayWriteAccess::replace(FVM_Context *context, Bytes &replacement)
{
    if (!arena_)
    {
        if (replacement.capacity() > byte_array_limit(context))
        {
            return FVM_OUT_OF_MEMORY;
        }
        const FVM_Result status = check_domain_memory_length(context, writable_, replacement.size());
        if (status == FVM_OK)
        {
            writable_.data.swap(replacement);
        }
        return status;
    }
    SharedByteSlot &slot = arena_->slots_[writable_.shared_id_];
    Bytes &data = slot.data;
    if (replacement.size() < MinDomainMemory && slot.subscribers)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t remaining = arena_->limit_ - (arena_->retained_ - data.capacity());
    if (replacement.capacity() > std::min(remaining, byte_array_limit(context)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    arena_->retained_ = arena_->retained_ - data.capacity() + replacement.capacity();
    data.swap(replacement);
    return FVM_OK;
}

/* EN/RU: Contract / Договор — byte_array_shared.hpp. */
FVM_Result publish_byte_transform(Script &script, ByteArray &bytes, const Bytes &input,
    Bytes &output, bool decompress)
{
    bytes.domain_subscribed();
    const size_t size = output.size();
    FVM_Result status;
    {
        ByteArrayWriteAccess access(bytes);
        status = access.replace_if_equal(script, input, output);
        if (status == FVM_OK)
        {
            bytes.position = decompress ? 0 : size;
        }
    }
    if (status == FVM_NOT_FOUND)
    {
        return raise_error(script.context, NativeIllegalOperationError, "Shared ByteArray changed during compression", 0);
    }
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(script.context, NativeRangeError, "Shared domainMemory cannot shrink below its minimum",
            FVM_AVM2_BYTES_RANGE_ERROR);
    }
    return status;
}

}
