/* Copyright (c) 2026 bhgv
 * EN: Marshal copied values and explicit Array slots on named RPC channels.
 * RU: Передавать копии и явные ссылочные слоты Array по именованным каналам.
 */
#include "session_named_values.hpp"
#include "../avm1/handlers/support.hpp"
#include "../capi/variable_refs.hpp"
#include "../capi/table_constants.h"
#include "../core/property_key.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/execution.h"
#include "styxrpc/named_cell.h"
#include <cstdio>
#include <cstdlib>

namespace
{
struct Frames
{
    StyxRpcNamedField fields[STYXRPC_NAMED_VECTOR_SLOTS]; /* Views of the owned item frames. */
    size_t count; /* Number of views with owned buffers. */

    /* EN: Start without encoded fields. / RU: Начать без закодированных полей. */
    Frames() : count(0) {}

    /* EN: Free every completed item on either outcome.
     * RU: Освободить все завершённые элементы при любом исходе. */
    ~Frames()
    {
        for (size_t i = 0; i < count; ++i)
        {
            free(const_cast<unsigned char *>(fields[i].bytes));
        }
    }
};


/* EN: Look for explicit reference operands installed as own numeric Array accessors.
 * Ordinary fields linked to published cells still belong to the snapshot profile.
 * RU: Найти явные ссылки в собственных числовых аксессорах Array.
 * Обычные поля, подключённые к ячейкам, остаются частью снимка. */
bool vector_needed(const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT || value.object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return false;
    }
    for (fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator it =
             value.object->accessors.begin(); it != value.object->accessors.end(); ++it)
    {
        unsigned long index;
        if (fvm_property_terminated(it->first) && fvm_as_index(it->first.c_str(), &index) &&
            fvm_variable_ref_accessor(it->second))
        {
            return true;
        }
    }
    return false;
}


/* [GC:] EN: Stage a dense plain Array into the caller's initialized roots.
 * Refuse holes, custom accessors and named members before publishing cells.
 * RU: Подготовить плотный Array в корнях вызывающего. Отклонить пропуски,
 * сторонние аксессоры и именованные члены до публикации ячеек. */
bool collect(FVM_Object *array, FVM_ExecutionRoots &roots, size_t count)
{
    if (!array->properties.empty() || !array->methods.empty() || !array->watchers.empty())
    {
        return false;
    }
    for (fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator it =
             array->accessors.begin(); it != array->accessors.end(); ++it)
    {
        if (it->first == "length" && fvm_base_array_length_accessor(it->second))
        {
            continue;
        }
        unsigned long index;
        if (!fvm_property_terminated(it->first) || !fvm_as_index(it->first.c_str(), &index) ||
            index >= count || !fvm_variable_ref_accessor(it->second))
        {
            return false;
        }
    }
    size_t copied = 0;
    for (size_t i = 0; i < count; ++i)
    {
        char key[FVM_TABLE_INDEX_KEY_BYTES];
        std::sprintf(key, "%lu", static_cast<unsigned long>(i));
        fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator accessor =
            array->accessors.find(key);
        if (accessor != array->accessors.end())
        {
            roots.values[i].type = FVM_VALUE_OBJECT;
            roots.values[i].object = fvm_variable_ref_accessor(accessor->second);
            continue;
        }
        fvm_detail::map<unsigned long, FVM_Value>::const_iterator data = array->indexed.find(i);
        if (data == array->indexed.end())
        {
            return false;
        }
        roots.values[i] = data->second;
        ++copied;
    }
    return copied == array->indexed.size();
}
}


/* [GC:] EN/RU: See session_named_values.hpp. / См. session_named_values.hpp. */
FVM_Result fvm_named_encode_message(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *value, unsigned char **bytes, size_t *size)
{
    const bool vector = vector_needed(*value);
    const FVM_Result structured = fvm_named_encode_structured(context, route, value, vector, bytes, size);
    if (structured != FVM_NOT_FOUND)
    {
        return structured;
    }
    if (!vector)
    {
        return fvm_named_encode(context, route, value, bytes, size);
    }
    FVM_Object *array = value->object;
    const double length = array->resource_result.number;
    if (!array->resource_result_valid || array->resource_result.type != FVM_VALUE_NUMBER ||
        !(length >= 1 && length <= STYXRPC_NAMED_VECTOR_SLOTS))
    {
        return fvm_named_encode_structured(context, route, value, false, bytes, size);
    }
    const size_t count = static_cast<size_t>(length);
    FVM_ExecutionRoots roots(context, count);
    if (count != length || !collect(array, roots, count))
    {
        return fvm_named_encode_structured(context, route, value, false, bytes, size);
    }

    Frames encoded;
    size_t remaining = STYXRPC_NAMED_TYPED_MAX - STYXRPC_NAMED_VECTOR_HEADER - count * STYXRPC_NAMED_VECTOR_LENGTH;
    for (size_t i = 0; i < count; ++i)
    {
        unsigned char *item;
        size_t extent;
        FVM_Result status = fvm_named_encode(context, route, &roots.values[i], &item, &extent);
        if (status != FVM_OK)
        {
            return status;
        }
        encoded.fields[i].bytes = item;
        encoded.fields[i].size = extent;
        ++encoded.count;
        if (extent > remaining)
        {
            return FVM_INVALID_ARGUMENT;
        }
        remaining -= extent;
    }
    const size_t capacity = STYXRPC_NAMED_TYPED_MAX - remaining;
    unsigned char *frame = static_cast<unsigned char *>(malloc(capacity));
    if (!frame)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!styxrpc_named_vector_write(encoded.fields, encoded.count, frame, capacity, size))
    {
        free(frame);
        return fvm_named_encode_structured(context, route, value, false, bytes, size);
    }
    *bytes = frame;
    return FVM_OK;
}


/* [GC:] EN/RU: See session_named_values.hpp. / См. session_named_values.hpp. */
FVM_Result fvm_named_decode_vector(FVM_Context *context, const FVM_NamedRoute &route,
    const unsigned char *frame, size_t size, FVM_Value *out)
{
    StyxRpcNamedField fields[STYXRPC_NAMED_VECTOR_SLOTS];
    size_t count;
    if (!styxrpc_named_vector_read(frame, size, fields, STYXRPC_NAMED_VECTOR_SLOTS, &count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionRoots roots(context, count);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Result status = fvm_named_decode(context, route, fields[i].bytes, fields[i].size, &roots.values[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return fvm_exec_literal_array(context, static_cast<unsigned>(count), roots.values.begin(), out);
}
