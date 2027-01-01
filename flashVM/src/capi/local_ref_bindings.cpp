/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind existing AS data slots and received Ref wrappers to local cells.
 * RU: Связывать существующие слоты AS и полученные Ref с локальными ячейками.
 */
#include "../standard/movieclip_pointer_dirty.hpp"
#include "local_cells.hpp"
#include "local_class_cell.hpp"
#include "graph_slot_reader.hpp"
#include "table_constants.h"
#include "table_index_binding.hpp"
#include "variable_refs.hpp"
#include "../core/property_key.hpp"
#include "../core/prototype_data.hpp"
#include "../core/table_access.hpp"
#include "../core/transfer_resource.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/property.h"
#include <cstdio>

namespace
{


/* [GC:] EN: Restore current cell data in context for a native slot getter.
 * RU: Восстановить данные ячейки в context для нативного чтения слота. */
FVM_Result cell_get(FVM_Context *context, FVM_Object *holder, unsigned int,
                   const FVM_Value *, FVM_Value *out, void *state)
{
    return fvm_local_cell_read(context, static_cast<FVM_LocalCell *>(state), holder, out);
}


/* [GC:] EN: Publish the borrowed argument as one complete cell replacement.
 * RU: Опубликовать заимствованный аргумент как полную замену ячейки. */
FVM_Result cell_set(FVM_Context *context, FVM_Object *, unsigned int argc,
                   const FVM_Value *args, FVM_Value *out, void *state)
{
    fvm_value_undefined(out);
    return argc == 1 ? fvm_local_cell_write(context, static_cast<FVM_LocalCell *>(state), args) :
        FVM_INVALID_ARGUMENT;
}


struct Slot
{
    FVM_Object *owner;               /* Same-context object rooted by the original Ref. */
    const fvm_detail::string *name;  /* Exact captured name, borrowed from Ref. */
    unsigned long index;            /* Raw numeric entry when numeric is true. */
    bool numeric;                   /* Numeric keys of Table are independent of its names. */
};


/* EN: Locate raw data with the same own-index precedence as ordinary reads.
 * RU: Выбрать данные с тем же приоритетом собственных индексов, что и при чтении. */
Slot select_slot(const FVM_Object *ref)
{
    Slot slot = {ref->resource_result.object, &ref->resource_path, 0, false};
    const unsigned long *index = fvm_variable_ref_index(ref);
    if (index)
    {
        slot.index = *index;
        slot.numeric = true;
    }
    else if ((slot.owner->resource_kind == FVM_RESOURCE_ARRAY ||
              slot.owner->resource_kind == FVM_RESOURCE_OBJECT) &&
             fvm_property_terminated(*slot.name) && fvm_as_index(slot.name->c_str(), &slot.index))
    {
        slot.numeric = slot.owner->indexed.find(slot.index) != slot.owner->indexed.end();
    }
    return slot;
}


/* EN: Borrow the cell from exactly this runtime's native accessor.
 * RU: Заимствовать ячейку только у нативного аксессора этого механизма. */
FVM_LocalCell *accessor_cell(const FVM_AccessorEntry &entry)
{
    return entry.getter == cell_get ? static_cast<FVM_LocalCell *>(entry.userdata) : NULL;
}


/* [GC:] EN: Find a published backing for the selected slot. Borrow its native
 * lease while the slot's owner remains rooted.
 * RU: Найти хранилище опубликованного слота. Аренда доступна, пока владелец
 * слота удерживается корнем. */
FVM_LocalCell *slot_cell(const Slot &slot)
{
    FVM_Object *object = slot.owner;
    if (slot.numeric)
    {
        const fvm_detail::map<unsigned long, FVM_Value>::const_iterator entry = object->indexed.find(slot.index);
        object = entry == object->indexed.end() ? NULL : fvm_table_index_binding(entry->second);
        if (!object)
        {
            return NULL;
        }
        const fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator backing =
            object->accessors.find(FVM_TABLE_INDEX_VALUE);
        return backing == object->accessors.end() ? NULL : accessor_cell(backing->second);
    }
    const fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator value =
        object->accessors.find(*slot.name);
    return value == object->accessors.end() ? NULL : accessor_cell(value->second);
}


/* EN: Check write policy and reject watches before replacing native storage.
 * RU: Проверить право записи и отсутствие watch перед заменой хранилища. */
bool writable(FVM_Context *context, const Slot &slot)
{
    FVM_Object *owner = slot.owner;
    if (slot.numeric && fvm_table_locked_index(*owner, slot.index))
    {
        return false;
    }
    char decimal[FVM_TABLE_INDEX_KEY_BYTES];
    if (slot.numeric)
    {
        std::sprintf(decimal, "%lu", slot.index);
    }
    const fvm_detail::string key = slot.numeric ? fvm_detail::string(decimal) : *slot.name;
    if (fvm_property_find(context, owner->watchers, key) != owner->watchers.end())
    {
        return false;
    }
    if (slot.numeric && (owner->resource_kind == FVM_RESOURCE_PLAIN_OBJECT ||
        owner->resource_kind == FVM_RESOURCE_AVM2_INSTANCE || owner->resource_kind == FVM_RESOURCE_AVM2_ACTIVATION))
    {
        return true;
    }
    unsigned int flags = 0;
    return !fvm_object_prototype_name(context, key) && !fvm_table_locked_name(context, *owner, key) &&
        fvm_object_property_flags_bytes(context, owner, key.data(), key.size(), &flags) == FVM_OK &&
        !(flags & FVM_PROPERTY_READ_ONLY);
}


/* EN: Select a plain, existing data value without calling an accessor.
 * RU: Выбрать существующее простое значение без вызова аксессора. */
const FVM_Value *plain_value(const Slot &slot)
{
    if (slot.numeric)
    {
        const fvm_detail::map<unsigned long, FVM_Value>::const_iterator item =
            slot.owner->indexed.find(slot.index);
        return item == slot.owner->indexed.end() || fvm_table_index_binding(item->second) ?
            NULL : &item->second;
    }
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator item =
        slot.owner->properties.find(*slot.name);
    return item == slot.owner->properties.end() ? NULL : &item->second;
}


/* [GC:] EN: Create one same-context backing object and grant its own lease.
 * RU: Создать объект-хранилище в контексте и выдать ему собственную аренду. */
FVM_Result make_holder(FVM_Context *context, FVM_LocalCell *cell, FVM_Object **out)
{
    FVM_Result status = fvm_local_cell_retain(cell);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object *holder = NULL;
    status = fvm_object_create(context, &holder);
    FVM_ObjectRootScope keep(context, holder);
    if (status == FVM_OK)
    {
        status = fvm_object_define_accessor_rooted(context, holder, FVM_TABLE_INDEX_VALUE,
            cell_get, cell_set, cell, holder);
    }
    if (status == FVM_OK)
    {
        status = fvm_local_cell_bind(context, cell, *holder);
    }
    if (status == FVM_OK)
    {
        holder->resource_kind = FVM_RESOURCE_TABLE_INDEX_BINDING;
        *out = holder;
    }
    else
    {
        fvm_local_cell_release(cell);
    }
    return status;
}


/* [GC:] EN: Give the source slot a traced link to holder without disturbing its
 * attributes or enumeration order. The old value stays in place on failure.
 * RU: Привязать исходный слот к holder с сохранением атрибутов и порядка.
 * При ошибке исходные данные остаются на месте. */
FVM_Result bind_slot(const Slot &slot, FVM_Object *holder)
{
    if (slot.numeric)
    {
        FVM_Value &value = slot.owner->indexed.find(slot.index)->second;
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = holder;
        return FVM_OK;
    }
    const fvm_detail::string &key = *slot.name;
    const uint64_t position = slot.owner->properties.find(key)->insertion_order;
    const FVM_AccessorEntry &entry = holder->accessors.find(FVM_TABLE_INDEX_VALUE)->second;
    try
    {
        slot.owner->accessors[key] = entry;
        fvm_pointer::property(*slot.owner, key);
        slot.owner->accessors.find(key)->insertion_order = position;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    slot.owner->properties.erase(key);
    return FVM_OK;
}


struct Samples
{
    fvm_detail::map<size_t, size_t> slots; /* Shared cells already sampled in this graph. */
    fvm_detail::vector<FVM_Value> values; /* [GC:] Keep restored data rooted during encoding. */
};


/* [GC:] EN: Copy local slot data once per graph, preserving aliases between
 * two slots backed by the same cell. The serializer handles other accessors.
 * RU: Прочитать локальный слот один раз на граф, сохранив общие данные
 * для ссылок на одну ячейку. Остальные аксессоры обрабатывает кодек. */
FVM_Result sample_slot(FVM_Context *context, FVM_Object *, const FVM_AccessorEntry &entry,
                      void *state, FVM_Value *out)
{
    FVM_LocalCell *cell = accessor_cell(entry);
    FVM_Object *ref = NULL;
    if (!cell)
    {
        ref = fvm_variable_ref_accessor(entry);
        cell = ref ? slot_cell(select_slot(ref)) : NULL;
    }
    if (!cell)
    {
        return FVM_NOT_FOUND;
    }
    Samples &samples = *static_cast<Samples *>(state);
    const size_t key = reinterpret_cast<size_t>(cell);
    const fvm_detail::map<size_t, size_t>::const_iterator prior = samples.slots.find(key);
    if (prior != samples.slots.end())
    {
        *out = samples.values[prior->second];
        return FVM_OK;
    }
    const FVM_Result status = ref ? fvm_variable_ref_get(context, ref, out) :
        fvm_local_cell_read(context, cell, entry.root, out);
    if (status == FVM_OK)
    {
        samples.slots[key] = samples.values.size();
        samples.values.push_back(*out);
    }
    return status;
}
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_ref_export(FVM_Context *context, FVM_Object *ref, FVM_LocalCell **out,
                               FVM_LocalCellPublish publish, void *state)
{
    FVM_ObjectRootScope root(context, ref);
    try
    {
        const Slot slot = select_slot(ref);
        if (slot.owner->resource_kind == FVM_RESOURCE_STYXRPC_CELL_VIEW || !writable(context, slot))
        {
            return FVM_UNSUPPORTED;
        }
        FVM_LocalCell *cell = slot_cell(slot);
        if (cell)
        {
            const FVM_Result status = fvm_local_cell_retain(cell);
            if (status != FVM_OK)
            {
                return status;
            }
            const FVM_Result issued = publish ? publish(context, *cell, state) : FVM_OK;
            if (issued != FVM_OK)
            {
                fvm_local_cell_release(cell);
                return issued;
            }
            *out = cell;
            return FVM_OK;
        }
        const FVM_Value *initial = plain_value(slot);
        if (!initial)
        {
            return FVM_UNSUPPORTED;
        }
        FVM_Result status = fvm_local_cell_create(context, initial, fvm_variable_ref_conversion(ref),
            fvm_variable_ref_constraint(ref), &cell);
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Object *holder = NULL;
        status = publish ? publish(context, *cell, state) : FVM_OK;
        if (status == FVM_OK)
        {
            status = make_holder(context, cell, &holder);
        }
        if (status == FVM_OK)
        {
            FVM_ObjectRootScope keep(context, holder);
            status = bind_slot(slot, holder);
        }
        if (status != FVM_OK)
        {
            fvm_local_cell_release(cell);
            return status;
        }
        *out = cell;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
bool fvm_local_ref_shared(const FVM_Object *ref)
{
    return slot_cell(select_slot(ref)) != NULL;
}


/* [GC:] EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_LocalCell *fvm_local_ref_backing(const FVM_Object &ref)
{
    return ref.resource_kind == FVM_RESOURCE_VARIABLE_REF ? slot_cell(select_slot(&ref)) : NULL;
}


/* [GC:] EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_ref_discover_published(const FVM_Object &ref, const fvm_avm2::WorkerGraphCapture &graph)
{
    FVM_LocalCell *cell = slot_cell(select_slot(&ref));
    return cell ? fvm_class_cell_discover(*cell, graph) : FVM_NOT_FOUND;
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_ref_import(FVM_Context *context, FVM_LocalCell *cell, FVM_Value *out)
{
    try
    {
        FVM_Object *holder = NULL;
        FVM_RefConstraint constraint;
        const FVM_Result typed = fvm_local_cell_constraint(context, cell, constraint);
        if (typed != FVM_OK && typed != FVM_NOT_FOUND)
        {
            return typed;
        }
        FVM_ObjectRootScope keep_type(context, typed == FVM_OK ? constraint.domain : NULL);
        const FVM_Result status = make_holder(context, cell, &holder);
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_ObjectRootScope keep(context, holder);
        if (typed == FVM_OK)
        {
            FVM_Object *storage = NULL;
            const FVM_Result created = fvm_object_create(context, &storage);
            if (created != FVM_OK)
            {
                return created;
            }
            FVM_ObjectRootScope keep_storage(context, storage);
            FVM_Value entry;
            fvm_value_undefined(&entry);
            entry.type = FVM_VALUE_OBJECT;
            entry.object = holder;
            const unsigned long slot = 0; /* Private index which holds the cell's local backing. */
            storage->indexed[slot] = entry;
            return fvm_capture_index_ref(context, storage, slot, out, 0, FVM_REF_ANY, &constraint);
        }
        FVM_Value args[2];
        fvm_value_undefined(args);
        args[0].type = FVM_VALUE_OBJECT;
        args[0].object = holder;
        fvm_value_string(args + 1, FVM_TABLE_INDEX_VALUE);
        return fvm_capture_variable_ref(context, NULL, 2, args, out, NULL);
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_snapshot(FVM_Context *context, const FVM_Value *value,
                             unsigned char **bytes, size_t *size, bool data_only,
                             const fvm_avm2::WorkerGraphCapture *arrays)
{
    Samples samples;
    FVM_ValueVectorRootScope roots(context, samples.values);
    const FVM_GraphSlotReader reader = {sample_slot, NULL, &samples, false, data_only, arrays};
    return fvm_serialize_graph_slots(context, value, bytes, size, &reader);
}


/* [GC:] EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_worker_probe(FVM_Context *context, const FVM_Value &value, FVM_ExecutionWorkScope &work,
                                 const fvm_avm2::WorkerGraphCapture &graph, bool data_only)
{
    Samples samples;
    FVM_ValueVectorRootScope roots(context, samples.values);
    const FVM_GraphSlotReader reader = {sample_slot, NULL, &samples, false, data_only, &graph};
    return fvm_worker_value_probe(context, value, work, &graph, &reader);
}
