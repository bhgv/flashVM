/* Copyright (c) 2026 bhgv
 * EN: Merge explicit display order with live timeline placement slots.
 * RU: Совмещать заданный порядок отрисовки с текущими глубинами таймлайна.
 */
#include "movieclip_pointer_dirty.hpp"
#include "movieclip_order.hpp"
#include "../core/depth_order.hpp"
#include "../core/native_call_guard.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace fvm_scene_order
{
namespace
{
using namespace fvm_movieclip_storage;
const char OrderKey[] = "avm2_order"; /* Optional private order on the child-slot table. */
const unsigned long MaxSlot = FVM_MOVIECLIP_MAX_PUBLIC_DEPTH + FVM_MOVIECLIP_CHILD_SLOT_BIAS; /* Valid key bound. */
const size_t InlineOrderSlots = 16; /* Larger permutations use the existing heap-backed lookup. */


/* EN: Find optional order metadata without allocating on the renderer's ordinary path.
 * RU: Найти метаданные порядка без выделения памяти при обычной отрисовке. */
Properties::const_iterator stored_order(const FVM_Object &table)
{
    for (Properties::const_iterator item = table.properties.begin(); item != table.properties.end(); ++item)
    {
        if (item->first.size() == sizeof(OrderKey) - 1 &&
            std::memcmp(item->first.data(), OrderKey, sizeof(OrderKey) - 1) == 0)
        {
            return item;
        }
    }
    return table.properties.end();
}


/* EN: Apply an optional authored permutation to an ascending snapshot of slot keys.
 * RU: Применить записанную перестановку к снимку ключей в порядке возрастания. */
FVM_Result apply_order(const FVM_Object &table, const Slots &slots, Order &order, FVM_ExecutionWorkScope &work, bool *changed)
{
    const Properties::const_iterator field = stored_order(table);
    if (field == table.properties.end())
    {
        return FVM_OK;
    }
    FVM_Object *record = field->second.type == FVM_VALUE_OBJECT ? field->second.object : 0;
    if (!record || record->owner != table.owner || record->indexed.size() > FVM_MOVIECLIP_RENDER_MAX_CHILDREN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool small = record->indexed.size() <= InlineOrderSlots;
    unsigned long retained[InlineOrderSlots];
    size_t kept = 0;
    Order survivors;
    fvm_detail::map<unsigned long, bool> present;
    FVM_Result status = FVM_OK;
    for (unsigned long i = 0; i < record->indexed.size(); ++i)
    {
        status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        const Slots::const_iterator item = record->indexed.find(i);
        if (item == record->indexed.end() || item->second.type != FVM_VALUE_NUMBER ||
            !(item->second.number >= 0 && item->second.number <= MaxSlot) ||
            std::floor(item->second.number) != item->second.number)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned long slot = static_cast<unsigned long>(item->second.number);
        if (slots.find(slot) != slots.end())
        {
            if (small)
            {
                if (std::find(retained, retained + kept, slot) != retained + kept)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                retained[kept++] = slot;
            }
            else
            {
                if (present.find(slot) != present.end())
                {
                    return FVM_INVALID_ARGUMENT;
                }
                present[slot] = true;
                survivors.push_back(slot);
            }
        }
    }
    /* Timeline insertions retain their natural positions among the explicit positions. */
    size_t next = 0;
    for (size_t i = 0; i < order.size(); ++i)
    {
        status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        const bool positioned = small ? std::find(retained, retained + kept, order[i]) != retained + kept :
            present.find(order[i]) != present.end();
        if (positioned)
        {
            const unsigned long slot = small ? retained[next++] : survivors[next++];
            if (changed && order[i] != slot)
            {
                *changed = true;
            }
            order[i] = slot;
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See movieclip_order.hpp. / См. movieclip_order.hpp. */
FVM_Result sort(const FVM_Object &table, const Slots &slots, Order &order, FVM_ExecutionWorkScope &work, bool *changed)
{
    if (changed)
    {
        *changed = false;
    }
    const FVM_Result result = fvm_depth_order::sort(order, work);
    return result == FVM_OK ? apply_order(table, slots, order, work, changed) : result;
}


/* EN/RU: See movieclip_order.hpp. / См. movieclip_order.hpp. */
FVM_Result read(const FVM_Object &table, Order &order, FVM_ExecutionWorkScope &work)
{
    if (table.indexed.size() > FVM_MOVIECLIP_RENDER_MAX_CHILDREN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    order.reserve(table.indexed.size());
    bool ascending = true;
    for (Slots::const_iterator item = table.indexed.begin(); item != table.indexed.end(); ++item)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        ascending = ascending && (order.empty() || order.back() <= item->first);
        order.push_back(item->first);
    }
    return ascending ? apply_order(table, table.indexed, order, work, 0) : sort(table, table.indexed, order, work);
}


/* [GC:] EN/RU: See movieclip_order.hpp. / См. movieclip_order.hpp. */
FVM_Result stage(FVM_Context *context, const Order &order, Properties &fields, FVM_ExecutionWorkScope &work)
{
    /* Natural depth order needs no managed record. */
    bool natural = true;
    for (size_t i = 0; i < order.size(); ++i)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (i && order[i - 1] > order[i])
        {
            natural = false;
        }
    }
    if (natural)
    {
        fields.erase(OrderKey);
        return FVM_OK;
    }
    FVM_Object *record = 0;
    const FVM_Result status = fvm_object_create(context, &record);
    if (status != FVM_OK)
    {
        return status;
    }
    for (size_t i = 0; i < order.size(); ++i)
    {
        record->indexed[static_cast<unsigned long>(i)] = number(order[i]);
    }
    fields[OrderKey] = object(record);
    return FVM_OK;
}


/* EN/RU: See movieclip_order.hpp. / См. movieclip_order.hpp. */
FVM_Result move(Order &order, size_t from, size_t to, FVM_ExecutionWorkScope &work)
{
    const unsigned long slot = order[from];
    while (from != to)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        const size_t next = from < to ? from + 1 : from - 1;
        order[from] = order[next];
        from = next;
    }
    order[to] = slot;
    return FVM_OK;
}


/* [GC:] EN/RU: See movieclip_order.hpp. / См. movieclip_order.hpp. */
FVM_Result publish(FVM_Object &table, const Order &order, FVM_ExecutionWorkScope &work)
{
    FVM_NativeCallGuard guard(table.owner);
    Properties fields = table.properties;
    const FVM_Result status = stage(table.owner, order, fields, work);
    if (status == FVM_OK)
    {
        table.properties.swap(fields);
        fvm_pointer::structure(table);
    }
    return status;
}


/* [GC:] EN/RU: See movieclip_order.hpp. / См. movieclip_order.hpp. */
FVM_Result reorder(FVM_Object &table, Order &order, size_t from, size_t to, FVM_ExecutionWorkScope &work)
{
    if (from == to)
    {
        return FVM_OK;
    }
    const FVM_Result status = move(order, from, to, work);
    return status == FVM_OK ? publish(table, order, work) : status;
}
}
