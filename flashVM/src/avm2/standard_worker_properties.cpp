/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bounded counted primitive transport between separate VM heaps.
 * RU: Ограниченный перенос примитивов с длиной между отдельными кучами VM.
 */
#include "standard_worker_state.hpp"
#include "activation.hpp"
#include "host_bindings.hpp"

namespace fvm_avm2
{
/* EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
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
        if (set->type == FVM_VALUE_OBJECT || set->metatable ||
            (set->type == FVM_VALUE_STRING && fvm_value_string_size(set) > StandardWorkerStringLimit))
        {
            return raise_error(context, NativeArgumentError, "Worker transport supports bounded primitives only", 2004);
        }
        item.value.type = set->type;
        item.value.number = set->number;
        item.value.boolean = set->boolean;
        if (set->type == FVM_VALUE_STRING)
        {
            item.value.text = fvm_detail::string(set->string, fvm_value_string_size(set));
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
            const size_t old = exists ? record.properties[i].value.text.size() : 0;
            const size_t add = item.value.text.size() + (exists ? 0 : item.key.size());
            if (add > record.group->limit - record.group->retained + old)
            {
                return FVM_OUT_OF_MEMORY;
            }
            if (exists)
            {
                StandardWorkerPacket &slot = record.properties[i].value;
                slot.text.swap(item.value.text);
                slot.type = item.value.type;
                slot.number = item.value.number;
                slot.boolean = item.value.boolean;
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
    if (!set)
    {
        switch (item.value.type)
        {
        case FVM_VALUE_STRING:
            return fvm_native_result(context, fvm_value_string_bytes(&out, item.value.text.c_str(), item.value.text.size()), &out);
        case FVM_VALUE_NUMBER:
            fvm_value_number(&out, item.value.number);
            break;
        case FVM_VALUE_BOOLEAN:
            fvm_value_boolean(&out, item.value.boolean);
            break;
        case FVM_VALUE_NULL:
            out.type = FVM_VALUE_NULL;
            break;
        default:
            break;
        }
    }
    return FVM_OK;
}
}
