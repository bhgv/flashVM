/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bounded counted primitive transport between separate VM heaps.
 * RU: Ограниченный перенос примитивов с длиной между отдельными кучами VM.
 */
#include "standard_message_channel.hpp"
#include "activation.hpp"
#include "host_bindings.hpp"

namespace fvm_avm2
{
/* EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
FVM_Result standard_worker_property(FVM_Context *context, StandardWorkerRecord &record,
    const FVM_Value &key, const FVM_Value *set, FVM_Value &out)
{
    if (key.type != FVM_VALUE_STRING || fvm_value_string_size(&key) > StandardWorkerStringLimit)
    {
        return raise_error(context, NativeArgumentError, "Worker property requires a bounded string key", 2004);
    }
    StandardWorkerProperty item;
    item.key = fvm_detail::string(key.string, fvm_value_string_size(&key));
    if (set)
    {
        const FVM_Result status = pack_worker_value(context, *context->standard_workers, *set, item.value);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    {
        StandardWorkerLock lock(*record.group);
        size_t i = 0;
        while (i < record.properties.size() && !(record.properties[i].key == item.key))
        {
            ++i;
        }
        const bool exists = i < record.properties.size();
        if (set)
        {
            const size_t old = exists ? record.properties[i].value.bytes() : 0;
            const size_t add = item.value.bytes() + (exists ? 0 : item.key.size());
            if (add > record.group->limit - record.group->retained + old)
            {
                return FVM_OUT_OF_MEMORY;
            }
            if (exists)
            {
                record.properties[i].value.swap(item.value);
            }
            else
            {
                if (record.properties.size() >= StandardWorkerPropertyLimit)
                {
                    return FVM_OUT_OF_MEMORY;
                }
                record.properties.push_back(item);
            }
            record.group->retained = record.group->retained - old + add;
        }
        else if (exists)
        {
            item.value = record.properties[i].value;
        }
    }
    fvm_value_undefined(&out);
    return set ? FVM_OK : unpack_worker_value(context, *context->standard_workers, item.value, out);
}
}
