/* Copyright (c) 2026 bhgv
 * EN: Share a plain AS slot and reconstruct aliases without crossing VM heaps.
 * RU: Разделять простой слот AS и восстанавливать ссылки без доступа к чужой куче.
 */
#include "session_named_refs.hpp"
#include "session_named_class.hpp"
#include "session_named_offers.hpp"
#include "session_named_members.hpp"
#include "../core/runtime.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/property_key.hpp"
#include "../core/property_lookup.hpp"
#include "../standard/base_state.hpp"
#include "../capi/variable_refs.hpp"
#include "../capi/table_index_binding.hpp"
#include "flashvm/property.h"
#include "flashvm/worker.h"
#include <cstdlib>
#include <cstring>
#include <new>

extern "C"
{
#include "managed_values.h"
#include "wire_wait.h"
}

namespace
{
/* [GC:] EN: Queue only the native fid release while collecting a proxy.
 * RU: При сборке прокси поставить в очередь только освобождение нативного fid. */
void release(void *state)
{
    FVM_NamedCell *proxy = static_cast<FVM_NamedCell *>(state);
    styxrpc_vfs_close(proxy->lease, 1);
    delete proxy;
}


/* [ASINC] [GC:] EN: Read current data or return a live container view.
 * RU: Прочитать текущие данные или вернуть живое представление контейнера. */
FVM_Result get(FVM_Context *context, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *out, void *state)
{
    return fvm_named_cell_value(context, *static_cast<FVM_NamedCell *>(state), true, out);
}


/* [ASINC] EN: Replace the leased value. Preserve the old value on argument failure.
 * RU: Заменить арендованное значение. При неверном аргументе сохранить значение. */
FVM_Result set(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_NamedCell *proxy = static_cast<FVM_NamedCell *>(state);
    if (argc != 1 || fvm_is_variable_ref(args))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *frame;
    size_t size;
    FVM_Result status = fvm_named_class_frame(*args, &frame, &size);
    if (status == FVM_NOT_FOUND)
    {
        status = fvm_named_encode(context, proxy->route, args, &frame, &size);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcIoOutcome outcome = worker ?
        styxrpc_cell_write_until(proxy->route.client, proxy->token, frame, size, fvm_styxrpc_worker_stopped, worker) :
        styxrpc_cell_set(proxy->lease, frame, size);
    free(frame);
    if (outcome != STYXRPC_IO_OK)
    {
        const char *message = outcome == STYXRPC_IO_UNCERTAIN ? "shared cell assignment is uncertain" :
            outcome == STYXRPC_IO_CANCELLED ? "shared cell assignment cancelled" : "cannot assign the shared cell";
        return fvm_styxrpc_managed_fail(context, message);
    }
    fvm_value_undefined(out);
    return FVM_OK;
}


/* EN: Recognize only accessors installed by this adapter at the captured own key.
 * RU: Распознать только аксессоры этого адаптера в захваченном собственном ключе. */
FVM_NamedCell *existing(FVM_Object *owner, const fvm_detail::string &key)
{
    fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator found = owner->accessors.find(key);
    return found != owner->accessors.end() && found->second.getter == get ?
        static_cast<FVM_NamedCell *>(found->second.userdata) : NULL;
}


/* [GC:] EN: Give the owning VM object the native state and its deferred disposer.
 * RU: Передать нативное состояние и отложенное освобождение владеющему объекту VM. */
void adopt(FVM_Object *holder, FVM_NamedCell *proxy)
{
    proxy->holder = holder;
    holder->resource = proxy;
    holder->release_resource = release;
}


#ifdef STYXRPC_HAS_TYPED_CELLS
/* EN: Map the declaring VM's primitive kind to the shared registry's type byte.
 * RU: Сопоставить тип примитива объявившей VM с байтом типа общего реестра. */
unsigned cell_type(FVM_RefKind kind)
{
    switch (kind)
    {
    case FVM_REF_BOOLEAN: return STYXRPC_CELL_BOOLEAN;
    case FVM_REF_NUMBER: return STYXRPC_CELL_NUMBER;
    case FVM_REF_INT32: return STYXRPC_CELL_INT32;
    case FVM_REF_UINT32: return STYXRPC_CELL_UINT32;
    case FVM_REF_STRING: return STYXRPC_CELL_STRING;
    default: return STYXRPC_CELL_ANY;
    }
}
#endif


/* [ASINC] EN: Create a proxy for initial with a registry type check when required.
 * On success out owns the new cell lease.
 * RU: Создать прокси для initial с проверкой типа реестром при необходимости.
 * При успехе out владеет новой арендой ячейки. */
FVM_Result create_proxy(FVM_Context *context, const FVM_NamedRoute &route, const FVM_Value *initial,
    FVM_RefKind kind, FVM_NamedCell **out)
{
    FVM_NamedCell *proxy = new (std::nothrow) FVM_NamedCell;
    if (!proxy)
    {
        return FVM_OUT_OF_MEMORY;
    }
    unsigned char *frame;
    size_t size;
    FVM_Result status = fvm_named_encode(context, route, initial, &frame, &size);
    if (status != FVM_OK)
    {
        delete proxy;
        return status;
    }
    proxy->route = route;
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    const StyxRpcNamedStop stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    StyxRpcIoOutcome outcome = STYXRPC_IO_NOT_OPEN;
    if (kind == FVM_REF_ANY)
    {
        outcome = styxrpc_cell_create_until(route.client, frame, size, proxy->token, &proxy->lease, stop, worker);
    }
#ifdef STYXRPC_HAS_TYPED_CELLS
    else
    {
        outcome = styxrpc_cell_create_typed_until(route.client, cell_type(kind), frame, size, proxy->token,
            &proxy->lease, stop, worker);
    }
#endif
    free(frame);
    if (outcome != STYXRPC_IO_OK)
    {
        delete proxy;
        return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
            "shared cell publication cancelled" : "cannot publish the shared cell");
    }
    *out = proxy;
    return FVM_OK;
}


/* [GC:] EN: Consume proxy. Install the private accessor and adopt its lease, or close it.
 * RU: Принять proxy во владение. Установить внутренний аксессор и удержать аренду
 * либо закрыть её при ошибке. */
FVM_Result install_proxy(FVM_Context *context, FVM_Object *holder, FVM_NamedCell *proxy)
{
    FVM_Result status = fvm_object_define_accessor_rooted(
        context, holder, FVM_TABLE_INDEX_VALUE, get, set, proxy, holder);
    if (status == FVM_OK)
    {
        adopt(holder, proxy);
    }
    else
    {
        release(proxy);
    }
    return status;
}


/* EN: Copy the token of a live proxy only on its issuing connection.
 * RU: Скопировать жетон живого прокси только в выдавшем его соединении. */
FVM_Result forward_proxy(FVM_Context *context, const FVM_NamedRoute &route, FVM_NamedCell *proxy,
    unsigned char *token)
{
    if (proxy->route.client != route.client)
    {
        return fvm_styxrpc_managed_fail(context, "shared cell belongs to another session");
    }
    memcpy(token, proxy->token, STYXRPC_CELL_TOKEN);
    return FVM_OK;
}


/* EN: Return a borrowed indexed value only where ordinary AVM1 member access uses it.
 * RU: Вернуть заимствованный индексированный элемент там, где его читает AVM1. */
const FVM_Value *indexed_value(FVM_Object *owner, const fvm_detail::string &key, unsigned long &index)
{
    if ((owner->resource_kind == FVM_RESOURCE_ARRAY || owner->resource_kind == FVM_RESOURCE_OBJECT) &&
        fvm_property_terminated(key) && fvm_as_index(key.c_str(), &index))
    {
        fvm_detail::map<unsigned long, FVM_Value>::const_iterator item = owner->indexed.find(index);
        if (item != owner->indexed.end())
        {
            return &item->second;
        }
    }
    return NULL;
}


/* [GC:] EN: Replace only a plain data slot. Commit after the traced accessor map can store the entry.
 * RU: Заменить только простой слот данных после записи аксессора с отслеживаемым корнем. */
FVM_Result link_slot(FVM_Object *owner, const fvm_detail::string &key, FVM_Object *holder,
    FVM_NamedCell *proxy, const unsigned long *index)
{
    FVM_AccessorEntry entry;
    entry.root = holder;
    entry.getter = get;
    entry.setter = set;
    entry.userdata = proxy;
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator property = owner->properties.find(key);
    try
    {
        owner->accessors[key] = entry;
        if (property != owner->properties.end())
        {
            owner->accessors.find(key)->insertion_order = property->insertion_order;
        }
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    owner->properties.erase(key);
    if (index)
    {
        owner->indexed.erase(*index);
    }
    return FVM_OK;
}


/* [ASINC] [GC:] EN: Publish the current value and keep the source slot attached to it.
 * RU: Опубликовать текущее значение и удержать подключение исходного слота. */
FVM_Result publish(FVM_Context *context, const FVM_NamedRoute &route, FVM_Object *owner,
    const fvm_detail::string &key, unsigned char *token)
{
    unsigned long index = 0;
    const FVM_Value *indexed = indexed_value(owner, key, index);
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator property = owner->properties.find(key);
    const FVM_Value *value = indexed;
    if (!value && property != owner->properties.end())
    {
        value = &property->second;
    }
    unsigned flags = 0;
    if (!value || fvm_is_variable_ref(value) ||
        fvm_object_property_flags_bytes(context, owner, key.data(), key.size(), &flags) != FVM_OK ||
        (flags & FVM_PROPERTY_READ_ONLY) ||
        fvm_property_find(context, owner->accessors, key) != owner->accessors.end() ||
        fvm_property_find(context, owner->watchers, key) != owner->watchers.end())
    {
        return fvm_styxrpc_managed_fail(context, "ref needs a writable ordinary data slot");
    }
    FVM_ObjectRootScope source(context, owner);
    FVM_Object *holder = NULL;
    FVM_Result status = fvm_object_create(context, &holder);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep(context, holder);
    FVM_NamedCell *proxy;
    status = create_proxy(context, route, value, FVM_REF_ANY, &proxy);
    if (status != FVM_OK)
    {
        return status;
    }
    status = link_slot(owner, key, holder, proxy, indexed ? &index : NULL);
    if (status != FVM_OK)
    {
        release(proxy);
        return status;
    }
    adopt(holder, proxy);
    memcpy(token, proxy->token, STYXRPC_CELL_TOKEN);
    return FVM_OK;
}


/* [ASINC] [GC:] EN: Publish a numeric entry in place without changing the string space.
 * RU: Опубликовать числовую запись на месте, сохранив пространство строковых имён. */
FVM_Result publish_index(FVM_Context *context, const FVM_NamedRoute &route, FVM_Object *owner,
    unsigned long index, FVM_RefKind kind, unsigned char *token)
{
    FVM_ObjectRootScope keep_owner(context, owner);
    fvm_detail::map<unsigned long, FVM_Value>::iterator slot = owner->indexed.find(index);
    if (slot == owner->indexed.end() || fvm_is_variable_ref(&slot->second))
    {
        return fvm_styxrpc_managed_fail(context, "ref needs an existing numeric data slot");
    }
    FVM_Object *holder = fvm_table_index_binding(slot->second);
    if (holder)
    {
        FVM_NamedCell *proxy = existing(holder, FVM_TABLE_INDEX_VALUE);
        return proxy ? forward_proxy(context, route, proxy, token) :
            fvm_styxrpc_managed_fail(context, "numeric reference target changed");
    }
    FVM_Result status = fvm_object_create(context, &holder);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep_holder(context, holder);
    FVM_NamedCell *proxy;
    status = create_proxy(context, route, &slot->second, kind, &proxy);
    if (status == FVM_OK)
    {
        status = install_proxy(context, holder, proxy);
    }
    if (status == FVM_OK)
    {
        holder->resource_kind = FVM_RESOURCE_TABLE_INDEX_BINDING;
        fvm_value_undefined(&slot->second);
        slot->second.type = FVM_VALUE_OBJECT;
        slot->second.object = holder;
        memcpy(token, proxy->token, STYXRPC_CELL_TOKEN);
    }
    return status;
}


}


/* [GC:] EN/RU: See session_named_offers.hpp. / См. session_named_offers.hpp. */
FVM_NamedCell *fvm_named_offer_cell(const FVM_Object &ref)
{
    return ref.resource_kind == FVM_RESOURCE_VARIABLE_REF && !fvm_variable_ref_index(&ref) ?
        existing(ref.resource_result.object, ref.resource_path) : NULL;
}


/* [GC:] EN/RU: See session_named_refs.hpp. / См. session_named_refs.hpp. */
const unsigned char *fvm_named_cell_identity(const FVM_AccessorEntry &entry, struct StyxClient **issuer)
{
    if (entry.getter != get)
    {
        return NULL;
    }
    const FVM_NamedCell *proxy = static_cast<const FVM_NamedCell *>(entry.userdata);
    *issuer = proxy->route.client;
    return proxy->token;
}


/* [ASINC] [GC:] EN/RU: See session_named_refs.hpp. / См. session_named_refs.hpp. */
FVM_Result fvm_named_cell_copied(FVM_Context *context, const FVM_AccessorEntry &entry, FVM_Value *out)
{
    if (entry.getter != get)
    {
        return FVM_NOT_FOUND;
    }
    return fvm_named_cell_value(context, *static_cast<FVM_NamedCell *>(entry.userdata), false, out);
}


/* [GC:] EN/RU: See session_named_refs.hpp. / См. session_named_refs.hpp. */
FVM_Result fvm_named_ref_token(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *ref, unsigned char *token)
{
    if (!route.client || !fvm_is_variable_ref(ref))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fvm_variable_ref_domain(ref->object))
    {
        return fvm_named_class_token(context, route, *ref, token);
    }
    FVM_Object *owner = ref->object->resource_result.object;
    const fvm_detail::string &key = ref->object->resource_path;
    const unsigned long *index = fvm_variable_ref_index(ref->object);
    if (index)
    {
        const FVM_RefKind kind = fvm_variable_ref_kind(ref->object);
#ifdef STYXRPC_HAS_TYPED_CELLS
        if (kind == FVM_REF_ANY && fvm_variable_ref_conversion(ref->object))
#else
        if (kind != FVM_REF_ANY || fvm_variable_ref_conversion(ref->object))
#endif
        {
            return fvm_styxrpc_managed_fail(context, "typed Ref requires a compatible StyxRPC SDK");
        }
        return publish_index(context, route, owner, *index, kind, token);
    }
    FVM_NamedCell *proxy = existing(owner, key);
    return proxy ? forward_proxy(context, route, proxy, token) : publish(context, route, owner, key, token);
}


/* [ASINC] [GC:] EN/RU: See session_named_refs.hpp. / См. session_named_refs.hpp. */
FVM_Result fvm_named_ref_bind(FVM_Context *context, const FVM_NamedRoute &route,
    const void *token, size_t size, FVM_Value *out)
{
    StyxRpcCellPathKey keys[STYXRPC_CELL_PATH_KEYS];
    size_t count;
    if (!route.client || !styxrpc_named_cell_path_read(token, size, keys, STYXRPC_CELL_PATH_KEYS, &count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned char *identity = static_cast<const unsigned char *>(token) + 1;
    if (!count)
    {
        const FVM_Result local = fvm_named_class_alias(context, route, identity, out);
        if (local != FVM_NOT_FOUND)
        {
            return local;
        }
    }
    FVM_Object *holder = NULL;
    FVM_Result status = fvm_object_create(context, &holder);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep(context, holder);
    FVM_NamedCell *proxy = new (std::nothrow) FVM_NamedCell;
    if (!proxy)
    {
        return FVM_OUT_OF_MEMORY;
    }
    proxy->route = route;
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcIoOutcome outcome = styxrpc_cell_attach_until(route.client, identity, &proxy->lease,
        worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    if (outcome != STYXRPC_IO_OK)
    {
        delete proxy;
        return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
            "shared cell attachment cancelled" : "cannot attach to the shared cell");
    }
    memcpy(proxy->token, identity, STYXRPC_CELL_TOKEN);
    status = install_proxy(context, holder, proxy);
    if (status == FVM_OK)
    {
        if (count)
        {
            return fvm_named_member_ref_bind(context, *proxy, keys, count, out);
        }
        FVM_Value capture[2];
        fvm_value_undefined(capture);
        capture[0].type = FVM_VALUE_OBJECT;
        capture[0].object = holder;
        fvm_value_string(capture + 1, FVM_TABLE_INDEX_VALUE);
        FVM_Value ref;
        status = fvm_capture_variable_ref(context, NULL, 2, capture, &ref, NULL);
        if (status == FVM_OK)
        {
            FVM_ObjectRootScope keep_ref(context, ref.object);
            status = fvm_named_peer_offer_methods(context, ref.object);
            if (status == FVM_OK)
            {
                *out = ref;
            }
        }
    }
    return status;
}
