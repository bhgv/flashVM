/* Copyright (c) 2026 bhgv
 * [GC:] EN: Reconcile type-checked instance fields with the projected authored display list.
 * RU: Согласовывать типизированные поля экземпляра с построенным авторским списком сцены.
 */
#include "timeline_fields.hpp"
#include "activation.hpp"
#include "class_layout.hpp"
#include "frame_phases.hpp"
#include "instance.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_order.hpp"
#include "../standard/movieclip_scene.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char NameKey[] = "__avm2_timeline_name"; /* Explicit placement name, independent of script renames. */
const char FieldsKey[] = "__avm2_timeline_fields"; /* Previous automatic slots, indexed by field ordinal. */


/* EN: Find a writable public slot accepting child, or return the absent slot sentinel.
 * RU: Найти открытый изменяемый слот, принимающий child, либо вернуть признак отсутствия. */
size_t destination(const FVM_AVM2Movie &movie, size_t index, const FVM_Value &child)
{
    FVM_Object *data = 0;
    FVM_Value name;
    if (child.type != FVM_VALUE_OBJECT || state(child.object, data) != FVM_OK ||
        field(data, NameKey, name) != FVM_OK || name.type != FVM_VALUE_STRING)
    {
        return FVM_AVM2_NO_SLOT;
    }
    const TraitKey key = {movie.public_namespace, name.string, fvm_value_string_size(&name)};
    const ClassMember *member = named_member(movie, index, FVM_AVM2_NO_CLASS, key, WriteMember);
    if (!member || member->binding != SlotBinding)
    {
        return FVM_AVM2_NO_SLOT;
    }
    const Slot &slot = movie.fields[member->target].slot;
    return !slot.constant && matches_type(movie, child, slot.type, slot.value_class) ?
        member->target : FVM_AVM2_NO_SLOT;
}


/* EN: Read matching placements in display order, so a later peer wins a repeated name.
 * RU: Прочитать совместимые размещения в порядке отрисовки. При повторе имени выбрать последнее. */
FVM_Result collect(Script &script, FVM_Object &clip, size_t index, Slots &desired)
{
    FVM_Object *children = 0;
    FVM_Result result = fvm_movieclip_scene_children(&clip, &children);
    fvm_scene_order::Order order;
    if (result == FVM_OK)
    {
        result = fvm_scene_order::read(*children, order, script.work);
    }
    const FrameConstruction *construction = FramePhases::construction(*script.context);
    for (size_t i = 0; result == FVM_OK && i < order.size(); ++i)
    {
        result = script.work.step();
        if (result != FVM_OK)
        {
            break;
        }
        const FVM_Value &child = children->indexed.find(order[i])->second;
        if (construction && child.type == FVM_VALUE_OBJECT && construction->pending(*child.object))
        {
            continue;
        }
        const size_t slot = destination(script.movie, index, child);
        if (slot != FVM_AVM2_NO_SLOT)
        {
            desired[slot] = child;
        }
    }
    return result;
}
}


/* [GC:] EN/RU: See timeline_fields.hpp. / См. timeline_fields.hpp. */
void note_timeline_name(FVM_Object &data, const FVM_Value &name)
{
    data.properties[NameKey] = name;
}


/* EN/RU: See timeline_fields.hpp. / См. timeline_fields.hpp. */
bool has_timeline_name(FVM_Object &child)
{
    FVM_Object *data = 0;
    return state(&child, data) == FVM_OK && data->properties.find(NameKey) != data->properties.end();
}


/* [GC:] EN/RU: See timeline_fields.hpp. / См. timeline_fields.hpp. */
void clear_timeline_field(FVM_Object &container, FVM_Object &child, FVM_AVM2Movie &movie)
{
    const Instance owner = instance(movie, object(&container));
    FVM_Object *previous = 0;
    if (!owner.storage || private_object(owner.storage, FieldsKey, previous) != FVM_OK)
    {
        return;
    }
    const size_t slot = destination(movie, owner.index, object(&child));
    const Slots::iterator bound = previous->indexed.find(slot);
    if (bound != previous->indexed.end() && bound->second.object == &child)
    {
        const Slots::iterator current = owner.storage->indexed.find(slot);
        if (current != owner.storage->indexed.end() && current->second.type == FVM_VALUE_OBJECT &&
            current->second.object == &child)
        {
            current->second = object(0);
        }
        previous->indexed.erase(slot);
    }
}


/* [GC:] EN/RU: See timeline_fields.hpp. / См. timeline_fields.hpp. */
FVM_Result sync_timeline_fields(Script &script, FVM_Object &clip)
{
    const Instance owner = instance(script.movie, object(&clip));
    if (!owner.storage || !script.movie.classes[owner.index].instance.highest_slot)
    {
        return FVM_OK;
    }
    FVM_Object *previous = 0;
    private_object(owner.storage, FieldsKey, previous);
    FVM_ObjectRootScope retained(script.context, owner.storage);
    Slots desired;
    FVM_Result result = collect(script, clip, owner.index, desired);
    if (result != FVM_OK || (!previous && desired.empty()))
    {
        return result;
    }
    Slots fields = owner.storage->indexed;
    if (!previous)
    {
        result = fvm_object_create(script.context, &previous);
        if (result != FVM_OK)
        {
            return result;
        }
        owner.storage->properties[FieldsKey] = object(previous);
    }
    for (Slots::const_iterator prior = previous->indexed.begin(); prior != previous->indexed.end(); ++prior)
    {
        if (desired.find(prior->first) == desired.end())
        {
            fields[prior->first] = object(0);
        }
    }
    for (Slots::const_iterator current = desired.begin(); current != desired.end(); ++current)
    {
        const Slots::const_iterator prior = previous->indexed.find(current->first);
        if (prior == previous->indexed.end() || prior->second.object != current->second.object)
        {
            fields[current->first] = current->second;
        }
    }
    owner.storage->indexed.swap(fields);
    previous->indexed.swap(desired);
    return FVM_OK;
}
}
