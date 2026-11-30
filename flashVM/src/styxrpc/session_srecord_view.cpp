/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read-only ActionScript views over owned S-record bytes.
 * RU: Представления ActionScript над собственными байтами S-записей.
 */
#include "session_srecord.hpp"
#include "../capi/userdata_internal.h"
#include "../core/object_root_scope.hpp"
#include "../core/runtime.hpp"
#include "../core/table_access.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/metamethod.h"
#include "flashvm/property.h"
#include <cstdlib>
#include <cstring>
#include <new>

namespace
{


/* [GC:] EN: One immutable payload owned by the ActionScript wrapper.
 * RU: Неизменяемый буфер во владении обёртки ActionScript. */
struct Record
{
    FVM_SUnified view; /* Byte spans point at the bytes appended to this object. */
    bool body;         /* Show just the body when true. */
    bool containers;   /* Interpret typed container tags in the nested profile. */
};


/* [GC:] EN: Release the wrapper's native allocation.
 * RU: Освободить нативный буфер обёртки. */
void release(void *state)
{
    std::free(state);
}


/* EN: Select the visible bytes and their size without allocating.
 * RU: Выбрать видимые байты и их длину без выделений. */
void bytes(const Record &record, const unsigned char **data, size_t *size)
{
    *data = record.body ? record.view.body : record.view.wire;
    *size = record.body ? record.view.body_size : record.view.size;
}


/* [GC:] EN: Resolve a native index hook's canonical decimal property name.
 * RU: Разрешить десятичный индекс из нативного обработчика свойств. */
FVM_Result read_index(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    const unsigned char *data;
    size_t size;
    bytes(*static_cast<Record *>(state), &data, &size);
    unsigned long index;
    fvm_value_undefined(out);
    const FVM_Value *key = argc == 3 ? args + 2 : NULL;
    if (key && key->type == FVM_VALUE_STRING && key->string &&
        std::strlen(key->string) == fvm_value_string_size(key) &&
        fvm_as_index(key->string, &index) && index < size)
    {
        fvm_value_number(out, data[index]);
    }
    return FVM_OK;
}


/* [GC:] EN: Return a snapshot of the visible bytes as a dense ordinary Array.
 * RU: Вернуть снимок видимых байтов в плотном обычном Array. */
FVM_Result as_bytes(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *state)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t size;
    const unsigned char *data;
    bytes(*static_cast<Record *>(state), &data, &size);
    FVM_Object *array;
    FVM_Result status = fvm_array_create_like(context, NULL, size, &array, context->swf_loaded);
    if (status == FVM_OK)
    {
        FVM_ObjectRootScope keep(context, array);
        for (size_t i = 0; i < size && status == FVM_OK; ++i)
        {
            FVM_Value item;
            fvm_value_number(&item, data[i]);
            status = fvm_array_store_own(context, array, i, item);
        }
        if (status == FVM_OK)
        {
            fvm_value_undefined(out);
            out->type = FVM_VALUE_OBJECT;
            out->object = array;
        }
    }
    return status;
}


/* [GC:] EN: Snapshot the same record as a body-only view.
 * RU: Сделать представление тела этой же записи. */
FVM_Result as_body(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *state)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Record &record = *static_cast<Record *>(state);
    if (record.body && self && fvm_userdata_get_bound(context, self, release) == state)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = self;
        return FVM_OK;
    }
    return fvm_record_object(context, record.view, true, out, record.containers);
}


/* [GC:] EN: Expose the children named by the container schema as complete records.
 * RU: Выдать дочерние записи по схеме контейнера целиком. */
FVM_Result as_nested(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *state)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Record &source = *static_cast<Record *>(state);
    const FVM_SUnified &record = source.view;
    const bool children = record.tag == STYXRPC_SRECORD_SEQUENCE ||
        (source.containers && styxrpc_named_srecord_has_children(record.tag));
    const size_t size = children ? record.body_size : 0;
    FVM_SUnified child;
    size_t count = 0;
    for (size_t at = 0; at < size; at += child.size)
    {
        if (fvm_sunified_read(record.body + at, size - at, STYXRPC_NAMED_MAX, &child) != FVM_S_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        ++count;
    }
    FVM_Object *array;
    FVM_Result status = fvm_array_create_like(context, NULL, count, &array, context->swf_loaded);
    if (status == FVM_OK)
    {
        FVM_ObjectRootScope keep(context, array);
        size_t at = 0;
        for (size_t i = 0; i < count && status == FVM_OK; ++i)
        {
            if (fvm_sunified_read(record.body + at, size - at, STYXRPC_NAMED_MAX, &child) != FVM_S_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Value item;
            status = fvm_record_object(context, child, false, &item, source.containers);
            if (status == FVM_OK)
            {
                FVM_ObjectRootScope child_root(context, item.object);
                status = fvm_array_store_own(context, array, i, item);
            }
            at += child.size;
        }
        if (status == FVM_OK)
        {
            fvm_value_undefined(out);
            out->type = FVM_VALUE_OBJECT;
            out->object = array;
        }
    }
    return status;
}


/* [GC:] EN: Define one immutable diagnostic property on a newly rooted object.
 * RU: Определить неизменяемое диагностическое свойство на новом объекте. */
FVM_Result define(FVM_Context *context, FVM_Object *object, const char *name, const FVM_Value &value)
{
    FVM_Result status = fvm_object_set(context, object, name, &value);
    if (status == FVM_OK)
    {
        status = fvm_object_set_property_flags(context, object, name,
            FVM_PROPERTY_READ_ONLY | FVM_PROPERTY_DONT_DELETE, 0);
    }
    return status;
}


/* [GC:] EN: Publish lengths, optional wire metadata and schema text.
 * RU: Выдать длину, метаданные записи при наличии и текст схемы. */
FVM_Result metadata(FVM_Context *context, FVM_Object *object, const FVM_SUnified &view, bool body, bool containers)
{
    static const char *const keys[] = {"length", "recordLength", "crc5", "crc", "crcWidth", "tagId"};
    const double numbers[] = {static_cast<double>(body ? view.body_size : view.size),
        static_cast<double>(view.length), static_cast<double>(view.crc5), static_cast<double>(view.crc),
        static_cast<double>(view.crc_width), static_cast<double>(view.tag)};
    FVM_Result status = FVM_OK;
    for (unsigned i = 0; i < sizeof(keys) / sizeof(*keys) && status == FVM_OK; ++i)
    {
        FVM_Value value;
        fvm_value_undefined(&value);
        if (i == 0 || view.wire)
        {
            fvm_value_number(&value, numbers[i]);
        }
        status = define(context, object, keys[i], value);
    }
    if (status == FVM_OK)
    {
        FVM_Value value;
        fvm_value_undefined(&value);
        const char *name = view.wire ? styxrpc_named_srecord_name(view.tag) : "SRecordData";
        if (view.wire && !containers && view.tag >= STYXRPC_SRECORD_VECTOR)
        {
            name = NULL;
        }
        if (name)
        {
            status = fvm_value_string(&value, name);
        }
        if (status == FVM_OK)
        {
            status = define(context, object, "typeName", value);
        }
    }
    return status;
}
}


/* [GC:] EN/RU: See session_srecord.hpp. / См. session_srecord.hpp. */
const FVM_SUnified *fvm_record_view(FVM_Context *context, const FVM_Value *value, bool *body)
{
    if (value->type != FVM_VALUE_OBJECT)
    {
        return NULL;
    }
    Record *record = static_cast<Record *>(fvm_userdata_get_bound(context, value->object, release));
    if (record)
    {
        *body = record->body;
        return &record->view;
    }
    return NULL;
}


/* [GC:] EN/RU: See session_srecord.hpp. / См. session_srecord.hpp. */
FVM_Result fvm_record_object(FVM_Context *context, const FVM_SUnified &view, bool body, FVM_Value *out, bool containers)
{
    const size_t size = view.wire ? view.size : view.body_size;
    Record *record = static_cast<Record *>(std::malloc(sizeof(Record) + size));
    if (!record)
    {
        return FVM_OUT_OF_MEMORY;
    }
    unsigned char *owned = reinterpret_cast<unsigned char *>(record + 1);
    if (size)
    {
        std::memcpy(owned, view.wire ? view.wire : view.body, size);
    }
    record->body = body;
    record->containers = containers;
    record->view = view;
    record->view.wire = view.wire ? owned : NULL;
    record->view.body = view.wire ? owned + (view.body - view.wire) : owned;
    FVM_Object *object;
    FVM_Result status = fvm_object_create(context, &object);
    if (status != FVM_OK)
    {
        release(record);
        return status;
    }
    FVM_ObjectRootScope keep(context, object);
    status = fvm_userdata_attach(context, object, record, release);
    if (status != FVM_OK)
    {
        release(record);
        return status;
    }
    status = metadata(context, object, record->view, body, containers);
    if (status == FVM_OK)
    {
        FVM_Object *meta;
        status = fvm_object_create(context, &meta);
        if (status == FVM_OK)
        {
            object->metatable = meta;
            status = fvm_meta_register_rooted(context, meta, "__index", read_index, record, object);
        }
    }
    static const char *const names[] = {"bytes", "data", "nested"};
    static const FVM_NativeFunction functions[] = {as_bytes, as_body, as_nested};
    for (unsigned i = 0; i < sizeof(names) / sizeof(*names) && status == FVM_OK; ++i)
    {
        status = fvm_object_define_method_rooted(context, object, names[i], functions[i], record, object);
    }
    if (status == FVM_OK)
    {
        try
        {
            object->attributes[""] |= FVM_TABLE_READONLY;
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = object;
    }
    return status;
}
