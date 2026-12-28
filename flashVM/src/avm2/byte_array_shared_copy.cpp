/* Copyright (c) 2026 bhgv
 * EN: Shared ByteArray copy using a bounded detached range between access scopes.
 * RU: Копирование общей ByteArray через ограниченный снимок между областями доступа.
 */
#include "activation.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "host_bindings.hpp"
#include "../core/numeric_constants.h"
#include <algorithm>
#include <cstring>

namespace fvm_avm2
{

/* EN: Copy read/write range after argument coercion. Snapshot source under its
 * guard; mutate destination under a second guard. Cursor advances only on success.
 * No two arena locks, no native DMA callback while a shared pointer is borrowed.
 * RU: Копировать диапазон после приведения аргументов. Снять источник под его
 * lock; изменить назначение под вторым lock. Курсор меняется лишь при успехе.
 * Нет одновременных lock двух арен и DMA callback при заимствовании. */
FVM_Result ByteArrayOperation::shared_copy(ByteArray &bytes, ByteArray &other, bool read,
    size_t offset, size_t requested)
{
    Script &script = frame_.script_;
    ByteArray &source = read ? bytes : other;
    ByteArray &target = read ? other : bytes;
    const size_t destination = read ? offset : bytes.position;
    Bytes snapshot;
    bool short_source = false;
    bool outside = false;
    FVM_Result status = FVM_OK;
    {
        ByteArrayReadAccess access(source);
        const Bytes &data = access.data();
        const size_t start = read ? bytes.position : std::min(offset, data.size());
        const size_t available = read ? access.available() : data.size() - start;
        const size_t amount = requested ? requested : available;
        short_source = amount > available;
        outside = amount > FVM_UINT32_MASK - destination;
        if (!short_source && !outside && amount)
        {
            if (amount > byte_array_limit(script))
            {
                return FVM_OUT_OF_MEMORY;
            }
            status = charge_byte_array(script, amount);
            if (status == FVM_OK)
            {
                snapshot.assign(data.begin() + start, data.begin() + start + amount);
            }
        }
    }
    if (short_source)
    {
        return read ? raise_error(script.context, NativeEOFError, "End of ByteArray", FVM_AVM2_BYTES_EOF) :
            raise_error(script.context, NativeRangeError, "ByteArray source range is invalid", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    if (outside)
    {
        return raise_error(script.context, NativeRangeError, "ByteArray destination range is invalid", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    if (status != FVM_OK || (!read && snapshot.empty()))
    {
        return status;
    }
    target.domain_subscribed();
    const size_t end = destination + snapshot.size();
    {
        ByteArrayWriteAccess access(target);
        Bytes &data = access.data();
        if (end > data.size())
        {
            status = access.resize(script, end);
            if (status == FVM_OK && read && &source != &target)
            {
                target.position = std::min(target.position, end);
            }
        }
        if (status == FVM_OK && !snapshot.empty())
        {
            std::memcpy(data.begin() + destination, snapshot.begin(), snapshot.size());
        }
    }
    if (status == FVM_OK)
    {
        bytes.position += snapshot.size();
    }
    return status == FVM_INVALID_ARGUMENT ?
        raise_error(script.context, NativeRangeError, "Shared domainMemory cannot shrink below its minimum", FVM_AVM2_BYTES_RANGE_ERROR) : status;
}
}
