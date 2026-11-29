/* Copyright (c) 2026 bhgv
 * EN: Resolve direct Array and Object members and retry only confirmed conflicts.
 * RU: Разрешать непосредственные члены Array и Object, повторяя только подтверждённые конфликты.
 */
#include "session_named_members.hpp"
#include "session_methods.h"
#include "../capi/variable_refs.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/numeric_constants.h"
#include "../core/property_key.hpp"
#include "../core/property_lookup.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/metamethod.h"
#include "flashvm/property.h"
#include "flashvm/worker.h"
#include <cstdlib>

extern "C"
{
#include "managed_values.h"
#include "wire_wait.h"
}

#define FVM_NAMED_EDIT_ATTEMPTS 8U /* Maximum compare-and-commit attempts for one assignment. */

namespace
{


/* EN: Recognize the single intrinsic hidden Object constructor property.
 * RU: Распознать единственное встроенное скрытое свойство конструктора Object. */
bool object_data(const FVM_Object &object)
{
    if (!object.accessors.empty())
    {
        return false;
    }
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator constructor =
        object.properties.find("__constructor__");
    if (constructor == object.properties.end())
    {
        return object.attributes.empty();
    }
    return object.attributes.size() == 1 && object.attributes.begin()->first == "__constructor__" &&
        object.attributes.begin()->second == FVM_PROPERTY_DONT_ENUM &&
        constructor->second.type == FVM_VALUE_OBJECT &&
        constructor->second.object->resource_kind == FVM_RESOURCE_OBJECT_CLASS;
}


/* EN: Accept ordinary own Object data and undecorated Array storage.
 * RU: Принимать обычные собственные данные Object и хранилище Array без расширений. */
bool plain_container(const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    const FVM_Object *object = value.object;
    if (object->metatable || !object->methods.empty() || !object->watchers.empty())
    {
        return false;
    }
    if (object->resource_kind == FVM_RESOURCE_OBJECT)
    {
        return object_data(*object);
    }
    uint64_t length;
    if (object->resource_kind != FVM_RESOURCE_ARRAY || !object->resource_result_valid ||
        !fvm_styxrpc_number(&object->resource_result, FVM_INT32_MAX_LONG, &length) ||
        !object->properties.empty())
    {
        return false;
    }
    fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator accessor = object->accessors.find("length");
    return object->accessors.size() == 1 && accessor != object->accessors.end() &&
        fvm_base_array_length_accessor(accessor->second) && object->attributes.size() == 1 &&
        object->attributes.begin()->first == "length" && object->attributes.begin()->second == FVM_PROPERTY_BUILTIN_FLAGS;
}


/* [GC:] EN: Read one own data key into out. A hole or absent key yields undefined.
 * RU: Прочитать один собственный ключ в out. Пропуск либо отсутствие даёт undefined. */
FVM_Result read_member(FVM_Context *context, FVM_Object *object, const fvm_detail::string &key, FVM_Value *out)
{
    fvm_value_undefined(out);
    if (object->resource_kind == FVM_RESOURCE_ARRAY &&
        fvm_property_find(context, object->accessors, key) != object->accessors.end())
    {
        *out = object->resource_result;
        return FVM_OK;
    }
    unsigned long index;
    if (fvm_property_terminated(key) && fvm_as_index(key.c_str(), &index))
    {
        fvm_detail::map<unsigned long, FVM_Value>::const_iterator slot = object->indexed.find(index);
        if (slot != object->indexed.end())
        {
            *out = slot->second;
        }
        return FVM_OK;
    }
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator slot =
        fvm_property_find(context, object->properties, key);
    if (slot != object->properties.end() && slot->first != "__constructor__")
    {
        *out = slot->second;
    }
    return FVM_OK;
}


/* [GC:] EN: Store one borrowed value on a detached candidate without invoking
 * user getters, setters or watchers. Array writes can extend logical length.
 * RU: Записать заимствованное значение в независимого кандидата без вызова
 * сторонних геттеров, сеттеров и наблюдателей. Запись в Array может увеличить длину. */
FVM_Result write_member(FVM_Context *context, FVM_Object *object, const fvm_detail::string &key,
    const FVM_Value &value)
{
    if (fvm_is_variable_ref(&value) || fvm_avm1_folded_name_equal(key, "__proto__") ||
        fvm_avm1_folded_name_equal(key, "__constructor__"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (object->resource_kind == FVM_RESOURCE_ARRAY)
    {
        unsigned long index;
        if (!fvm_property_terminated(key) || !fvm_as_index(key.c_str(), &index) || index >= FVM_INT32_MAX_LONG)
        {
            return fvm_styxrpc_managed_fail(context, "shared Array assignment needs an index below 2147483647");
        }
        FVM_Result status = fvm_array_store_own(context, object, index, value);
        if (status == FVM_OK && object->resource_result.number < static_cast<double>(index + 1))
        {
            fvm_value_number(&object->resource_result, static_cast<double>(index + 1));
        }
        return status;
    }
    return fvm_base_store_data(context, object, key, value, false);
}


/* [ASINC] [GC:] EN: Read the current own member named by args[2] into out.
 * state borrows the cell through the metatable's retained holder.
 * RU: Прочитать текущий собственный член args[2] в out. state заимствует
 * ячейку через владельца, удерживаемого метатаблицей. */
FVM_Result get_member(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args, FVM_Value *out, void *state)
{
    if (argc != 3 || args[2].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NamedCell &cell = *static_cast<FVM_NamedCell *>(state);
    FVM_Value value;
    FVM_Result status = fvm_named_cell_value(context, cell, false, &value);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!plain_container(value))
    {
        return fvm_styxrpc_managed_fail(context, "shared cell no longer holds a plain container");
    }
    return read_member(context, value.object, fvm_detail::string(args[2].string, fvm_value_string_size(args + 2)), out);
}


/* [ASINC] [GC:] EN: Apply one own member assignment from args[2..3] to cell in
 * state. Retry after a confirmed conflict only. Publish undefined on success.
 * RU: Применить присваивание члена из args[2..3] к ячейке state. Повторять
 * только подтверждённый конфликт. При успехе выдать undefined. */
FVM_Result set_member(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args, FVM_Value *out, void *state)
{
    if (argc != 4 || args[2].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NamedCell &cell = *static_cast<FVM_NamedCell *>(state);
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcNamedStop stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    const fvm_detail::string key(args[2].string, fvm_value_string_size(args + 2));
    for (unsigned i = 0; i < FVM_NAMED_EDIT_ATTEMPTS; ++i)
    {
        uint64_t revision;
        unsigned char *frame;
        size_t size;
        StyxRpcIoOutcome outcome = styxrpc_cell_sample_until(cell.route.client, cell.token,
            &revision, &frame, &size, stop, worker);
        if (outcome != STYXRPC_IO_OK)
        {
            return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
                "shared cell read cancelled" : "cannot read shared cell revision");
        }
        FVM_Value candidate;
        FVM_Result status = fvm_named_decode(context, cell.route, frame, size, &candidate);
        free(frame);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!plain_container(candidate))
        {
            return fvm_styxrpc_managed_fail(context, "shared cell no longer holds a plain container");
        }
        FVM_ObjectRootScope keep(context, candidate.object);
        status = write_member(context, candidate.object, key, args[3]);
        if (status != FVM_OK)
        {
            return status;
        }
        status = fvm_named_encode(context, cell.route, &candidate, &frame, &size);
        if (status != FVM_OK)
        {
            return status;
        }
        int applied = 0;
        outcome = styxrpc_cell_commit_until(cell.route.client, cell.token, revision, frame, size, &applied, stop, worker);
        free(frame);
        if (outcome != STYXRPC_IO_OK)
        {
            return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_UNCERTAIN ?
                "shared member assignment is uncertain" : outcome == STYXRPC_IO_CANCELLED ?
                "shared member assignment cancelled" : "cannot assign shared member");
        }
        if (applied)
        {
            fvm_value_undefined(out);
            return FVM_OK;
        }
    }
    return fvm_styxrpc_managed_fail(context, "shared member assignment conflicted repeatedly");
}


/* [GC:] EN: Give out a view cached on cell's holder. Both the view and its
 * callbacks root the holder independently. No extra network fid.
 * RU: Выдать представление, сохранённое у владельца cell. Представление
 * и его колбэки независимо удерживают владельца. Без нового fid. */
FVM_Result view(FVM_Context *context, FVM_NamedCell &cell, FVM_Value *out)
{
    if (cell.holder->resource_result_valid)
    {
        *out = cell.holder->resource_result;
        return FVM_OK;
    }
    FVM_Object *object = NULL;
    FVM_Result result = fvm_object_create(context, &object);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope keep(context, object);
    FVM_Object *meta = NULL;
    result = fvm_object_create(context, &meta);
    if (result != FVM_OK)
    {
        return result;
    }
    object->metatable = meta;
    result = fvm_meta_register_rooted(context, meta, "__index", get_member, &cell, cell.holder);
    if (result == FVM_OK)
    {
        result = fvm_meta_register_rooted(context, meta, "__newindex", set_member, &cell, cell.holder);
    }
    if (result == FVM_OK)
    {
        object->resource_kind = FVM_RESOURCE_STYXRPC_CELL_VIEW;
        object->resource = &cell;
        object->resource_result.type = FVM_VALUE_OBJECT;
        object->resource_result.object = cell.holder;
        object->resource_result_valid = true;
        FVM_Value &stored = cell.holder->resource_result;
        fvm_value_undefined(&stored);
        stored.type = FVM_VALUE_OBJECT;
        stored.object = object;
        cell.holder->resource_result_valid = true;
        *out = stored;
    }
    return result;
}
}


/* [ASINC] [GC:] EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_cell_frame(FVM_Context *context, const FVM_NamedCell &cell,
    unsigned char **frame, size_t *size)
{
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcIoOutcome outcome = worker ?
        styxrpc_cell_read_until(cell.route.client, cell.token, frame, size, fvm_styxrpc_worker_stopped, worker) :
        styxrpc_cell_get(cell.lease, frame, size);
    if (outcome != STYXRPC_IO_OK)
    {
        return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
            "shared cell read cancelled" : "cannot read the shared cell");
    }
    return FVM_OK;
}


/* [ASINC] [GC:] EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_cell_value(FVM_Context *context, FVM_NamedCell &cell, bool live, FVM_Value *out)
{
    unsigned char *frame;
    size_t size;
    FVM_Result status = fvm_named_cell_frame(context, cell, &frame, &size);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value value;
    status = fvm_named_decode(context, cell.route, frame, size, &value);
    free(frame);
    if (status == FVM_OK)
    {
        if (live && plain_container(value))
        {
            return view(context, cell, out);
        }
        *out = value;
    }
    return status;
}


/* [GC:] EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
const FVM_NamedCell *fvm_named_member_cell(const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object->resource_kind == FVM_RESOURCE_STYXRPC_CELL_VIEW ?
        static_cast<const FVM_NamedCell *>(value.object->resource) : NULL;
}
