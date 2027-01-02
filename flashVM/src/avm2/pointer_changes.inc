/* Copyright (c) 2027 bhgv
 * EN: Route owner-side display writes to the affected layer only.
 * RU: Направлять изменения отображения только затронутому слою владельца.
 */
namespace fvm_pointer
{
using namespace fvm_movieclip_storage;


/* EN: Borrow the parent's current child table without invoking guest code.
 * RU: Получить таблицу текущего родителя, не вызывая гостевой код. */
static FVM_Object *containing(FVM_Object &child, FVM_Object *&data)
{
    FVM_Object *table = 0;
    return state(parent(&child), data) == FVM_OK && private_object(data, "children", table) == FVM_OK ?
        table : 0;
}


/* EN/RU: See movieclip_pointer_dirty.hpp. / См. movieclip_pointer_dirty.hpp. */
void structure(FVM_Object &table)
{
    if (fvm_avm2::PointerLayer *layer = fvm_avm2::pointer_layer(table))
    {
        layer->valid = false;
    }
}

/* EN/RU: See movieclip_pointer_dirty.hpp. / См. movieclip_pointer_dirty.hpp. */
FVM_Result cached_child_index(FVM_Object &container, FVM_Object &child, FVM_Object &table,
                              FVM_ExecutionWorkScope &work, size_t &index)
{
    const fvm_avm2::PointerLayer *layer = fvm_avm2::pointer_layer(table);
    if (!layer || !layer->valid || !layer->work || layer->keys.size() != table.indexed.size() ||
        parent(&child) != &container)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *owner_data = 0, *child_data = 0;
    long depth;
    unsigned long key;
    if (state(&container, owner_data) != FVM_OK || state(&child, child_data) != FVM_OK ||
        depth_field(child_data, depth) != FVM_OK || slot_key(owner_data, depth, key) != FVM_OK)
    {
        return FVM_NOT_FOUND;
    }
    const fvm_detail::map<unsigned long, size_t>::const_iterator rank = layer->by_key.find(key);
    if (rank == layer->by_key.end() || layer->child(table, rank->second) != &child)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result charged = work.step(layer->work + rank->second + 1);
    if (charged == FVM_OK)
    {
        index = rank->second;
    }
    return charged;
}


/* EN/RU: See movieclip_pointer_dirty.hpp. / См. movieclip_pointer_dirty.hpp. */
void membership(FVM_Object &child)
{
    FVM_Object *data = 0;
    if (FVM_Object *table = containing(child, data))
    {
        structure(*table);
    }
}


/* EN/RU: See movieclip_pointer_dirty.hpp. / См. movieclip_pointer_dirty.hpp. */
void geometry(FVM_Object &child)
{
    if (child.resource_kind != FVM_RESOURCE_MOVIECLIP)
    {
        return;
    }
    FVM_Object *parent_data = 0;
    FVM_Object *table = containing(child, parent_data);
    fvm_avm2::PointerLayer *layer = table ? fvm_avm2::pointer_layer(*table) : 0;
    if (!layer || !layer->valid)
    {
        return;
    }
    FVM_Object *data = 0;
    unsigned long key = 0;
    long depth = 0;
    if (state(&child, data) != FVM_OK || depth_field(data, depth) != FVM_OK ||
        slot_key(parent_data, depth, key) != FVM_OK)
    {
        layer->valid = false;
        return;
    }
    const fvm_detail::map<unsigned long, size_t>::const_iterator rank = layer->by_key.find(key);
    if (rank == layer->by_key.end() || layer->child(*table, rank->second) != &child)
    {
        layer->valid = false;
        return;
    }
    const size_t z = rank->second;
    if (!layer->queued[z])
    {
        layer->queued[z] = 1;
        layer->pending.push_back(z);
    }
}


/* EN/RU: See movieclip_pointer_dirty.hpp. / См. movieclip_pointer_dirty.hpp. */
bool counters(FVM_Object &table, size_t &builds, size_t &refits)
{
    const fvm_avm2::PointerLayer *layer = fvm_avm2::pointer_layer(table);
    if (!layer)
    {
        return false;
    }
    builds = layer->builds;
    refits = layer->refits;
    return true;
}
}
