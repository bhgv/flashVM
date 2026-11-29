/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind the declared reference slots of one owned named graph snapshot.
 * RU: Привязать объявленные ссылочные слоты собственного снимка именованного графа.
 */
#include "session_named_values.hpp"
#include "../core/table_access.hpp"
#include "session_named_member_data.hpp"
#include "../avm1/handlers/support.hpp"
#include "../capi/table_constants.h"
#include "../capi/variable_refs.hpp"
#include <cstdio>
#include <cstring>
#include <new>

namespace
{
struct Target
{
    FVM_Object *owner;           /* [GC:] Held by the rooted, detached graph. */
    StyxRpcCellPathKey terminal; /* Borrowed exact selector from the frame. */
};


/* EN: Check the three own-data kinds supported as attachment owners and parents.
 * RU: Проверить три вида собственных данных для родителей и владельцев слотов. */
bool container(const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object && !value.object->metatable &&
        (value.object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT ||
         value.object->resource_kind == FVM_RESOURCE_ARRAY || value.object->resource_kind == FVM_RESOURCE_OBJECT);
}


/* EN: Lookup the exact decoded placeholder. No getter, proxy or script code runs.
 * RU: Найти точный заполнитель. Не выполнять getter, прокси или код сценария. */
const FVM_Value *placeholder(const Target &slot)
{
    const StyxRpcCellPathKey &key = slot.terminal;
    if (key.kind == STYXRPC_CELL_PATH_INDEX)
    {
        fvm_detail::map<unsigned long, FVM_Value>::const_iterator found = slot.owner->indexed.find(key.index);
        return found == slot.owner->indexed.end() ? NULL : &found->second;
    }
    const fvm_detail::string name(reinterpret_cast<const char *>(key.name.bytes), key.name.size);
    if (key.kind != STYXRPC_CELL_PATH_NAME || name == "__proto__" || name == "__constructor__" ||
        (slot.owner->resource_kind == FVM_RESOURCE_ARRAY && name == "length"))
    {
        return NULL;
    }
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator found = slot.owner->properties.find(name);
    return found == slot.owner->properties.end() ? NULL : &found->second;
}


/* EN: Follow an attachment path within graph and require one existing undefined slot.
 * RU: Пройти путь внутри graph и потребовать существующую запись undefined. */
bool locate(FVM_Context *context, const FVM_Value &graph, const StyxRpcNamedField &path, Target &out)
{
    StyxRpcCellPathKey parts[STYXRPC_CELL_PATH_KEYS];
    size_t count;
    if (!styxrpc_named_cell_path_read(path.bytes, path.size, parts, STYXRPC_CELL_PATH_KEYS, &count) || !count)
    {
        return false;
    }
    FVM_Value current = graph;
    for (size_t i = 0; i + 1 < count; ++i)
    {
        if (!container(current) || parts[i].kind == STYXRPC_CELL_PATH_LEGACY)
        {
            return false;
        }
        FVM_NamedMemberKey key;
        key.kind = parts[i].kind;
        key.index = parts[i].index;
        if (key.kind == STYXRPC_CELL_PATH_NAME)
        {
            key.name = fvm_detail::string(reinterpret_cast<const char *>(parts[i].name.bytes), parts[i].name.size);
        }
        if (fvm_named_read_member(context, current.object, key, &current) != FVM_OK)
        {
            return false;
        }
    }
    if (!container(current))
    {
        return false;
    }
    out.owner = current.object;
    out.terminal = parts[count - 1];
    const FVM_Value *found = placeholder(out);
    return found && found->type == FVM_VALUE_UNDEFINED;
}


/* [GC:] EN: Replace one private placeholder with the supplied reference operand.
 * RU: Заменить один частный заполнитель заданным ссылочным операндом. */
FVM_Result bind(FVM_Context *context, const Target &slot, const FVM_Value &ref)
{
    const FVM_Value *found = placeholder(slot);
    if (!found || found->type != FVM_VALUE_UNDEFINED)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *owner = slot.owner;
    const StyxRpcCellPathKey &key = slot.terminal;
    if (key.kind == STYXRPC_CELL_PATH_INDEX)
    {
        if (fvm_table_locked_index(*owner, key.index))
        {
            return FVM_INVALID_ARGUMENT;
        }
        owner->indexed.erase(key.index);
        if (owner->resource_kind == FVM_RESOURCE_PLAIN_OBJECT)
        {
            return fvm_table_set_index(context, owner, key.index, &ref);
        }
        char name[FVM_TABLE_INDEX_KEY_BYTES];
        std::sprintf(name, "%lu", static_cast<unsigned long>(key.index));
        return fvm_bind_variable_ref(context, owner, name, std::strlen(name), &ref);
    }
    const char *name = reinterpret_cast<const char *>(key.name.bytes);
    const fvm_detail::string text(name, key.name.size);
    if (fvm_table_locked_name(NULL, *owner, text))
    {
        return FVM_INVALID_ARGUMENT;
    }
    owner->properties.erase(text);
    return fvm_bind_variable_ref(context, owner, name, key.name.size, &ref);
}
}


/* [GC:] EN/RU: See session_named_values.hpp. / См. session_named_values.hpp. */
FVM_Result fvm_named_decode_structured(FVM_Context *context, const FVM_NamedRoute &route,
    const unsigned char *bytes, size_t size, FVM_Value *out)
{
    StyxRpcNamedField snapshot;
    StyxRpcNamedAttachment items[STYXRPC_NAMED_ATTACHMENTS];
    size_t count;
    if (!styxrpc_named_structured_read(bytes, size, &snapshot, items, STYXRPC_NAMED_ATTACHMENTS, &count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionRoots roots(context, count + 1);
        FVM_Value &graph = roots.values[0];
        FVM_Result status = fvm_named_decode(context, route, snapshot.bytes, snapshot.size, &graph);
        if (status != FVM_OK)
        {
            return status;
        }
        Target slots[STYXRPC_NAMED_ATTACHMENTS];
        for (size_t i = 0; i < count; ++i)
        {
            if (!locate(context, graph, items[i].path, slots[i]))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        for (size_t i = 0; i < count; ++i)
        {
            const StyxRpcNamedField &frame = items[i].reference;
            status = fvm_named_decode(context, route, frame.bytes, frame.size, &roots.values[i + 1]);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        for (size_t i = 0; i < count; ++i)
        {
            status = bind(context, slots[i], roots.values[i + 1]);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        *out = graph;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
