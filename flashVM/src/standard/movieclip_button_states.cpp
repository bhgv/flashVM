/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share native button state objects with painter, bounds and input.
 * RU: Использовать объекты состояний кнопки в отрисовке, геометрии и вводе.
 */
#include "movieclip_pointer_dirty.hpp"
#include "movieclip_button_states.hpp"
#include "movieclip_order.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../swf/button_constants.h"
#include "flashvm/affine.h"

namespace
{
using namespace fvm_movieclip_storage;
const char States[] = "avm2_button_states"; /* Managed table of optional state objects. */
const char Selected[] = "avm2_button_selected"; /* Current visual selector in the button state. */
const char AuthoredHit[] = "authored_hit";       /* Original, unassigned hit slot with SWF fallback. */


/* EN: Borrow the object in a state slot, or null when empty.
 * RU: Заимствовать объект из слота либо вернуть null для пустого. */
FVM_Object *item(const Slots &items, unsigned int slot)
{
    const Slots::const_iterator value = items.find(slot);
    return value != items.end() && value->second.type == FVM_VALUE_OBJECT ? value->second.object : 0;
}


/* [GC:] EN: Make next the only rendered child. Stage previous detachment before
 * transferring next, so a failed allocation or attach retains the current scene.
 * RU: Сделать next единственным видимым потомком. Подготовить снятие предыдущего
 * состояния до присоединения next, чтобы ошибка сохраняла текущую сцену. */
FVM_Result project(FVM_Object &clip, FVM_Object *next)
{
    FVM_Context *context = clip.owner;
    FVM_NativeCallGuard guard(context);
    FVM_Object *children = 0;
    FVM_Result result = fvm_movieclip_scene_children(&clip, &children);
    if (result != FVM_OK || children->indexed.size() > 1)
    {
        return result != FVM_OK ? result : FVM_INVALID_ARGUMENT;
    }
    const Slots::const_iterator old = children->indexed.begin();
    FVM_Object *previous = old != children->indexed.end() ? old->second.object : 0;
    if (previous == next)
    {
        return FVM_OK;
    }
    const unsigned long old_key = previous ? old->first : 0;
    FVM_Object *previous_data = 0;
    Properties detached;
    if (previous)
    {
        if (state(previous, previous_data) != FVM_OK || parent(previous) != &clip)
        {
            return FVM_INVALID_ARGUMENT;
        }
        detached = previous_data->properties;
        detached["parent"] = object(0);
        detached["depth"] = number(0);
    }
    if (next)
    {
        FVM_ExecutionWorkScope work(context);
        fvm_scene_order::Order order;
        result = fvm_scene_order::read(*children, order, work);
        if (result == FVM_OK)
        {
            result = fvm_scene_order::attach(clip, *children, *next, order, 0, work, false);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (previous)
    {
        children->indexed.erase(old_key);
        fvm_pointer::structure(*children);
        previous_data->properties.swap(detached);
    }
    context->stage_update_pending = true;
    return FVM_OK;
}
}


/* [GC:] EN/RU: See movieclip_button_states.hpp. / См. movieclip_button_states.hpp. */
FVM_Object *fvm_button_states(FVM_Object *clip)
{
    FVM_Object *data = 0, *states = 0;
    return state(clip, data) == FVM_OK && private_object(data, States, states) == FVM_OK ? states : 0;
}


/* [GC:] EN/RU: See movieclip_button_states.hpp. / См. movieclip_button_states.hpp. */
FVM_Result fvm_button_init_states(FVM_Object &clip, FVM_Object *const *items, bool authored)
{
    FVM_Object *data = 0, *states = 0;
    FVM_Result result = state(&clip, data);
    if (result == FVM_OK)
    {
        result = fvm_object_create(clip.owner, &states);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(clip.owner, states);
    for (unsigned int slot = FVM_BUTTON_UP_FRAME; slot <= FVM_BUTTON_HIT_FRAME; ++slot)
    {
        states->indexed[slot] = object(items[slot - FVM_BUTTON_UP_FRAME]);
    }
    if (authored)
    {
        states->properties[AuthoredHit] = number(1);
    }
    Properties next = data->properties;
    next[States] = object(states);
    next[Selected] = number(FVM_BUTTON_UP_FRAME);
    next["playing"] = number(FVM_MOVIECLIP_PLAYBACK_STOPPED);
    Properties flags;
    if (!authored)
    {
        FVM_Value enabled;
        fvm_value_boolean(&enabled, 1);
        flags = clip.properties;
        flags["enabled"] = enabled;
    }
    result = project(clip, items[0]);
    if (result == FVM_OK)
    {
        data->properties.swap(next);
        if (!authored)
        {
            clip.properties.swap(flags);
        }
    }
    return result;
}


/* [GC:] EN/RU: See movieclip_button_states.hpp. / См. movieclip_button_states.hpp. */
FVM_Result fvm_button_write_state(FVM_Object &clip, unsigned int slot, FVM_Object *child)
{
    FVM_Object *states = fvm_button_states(&clip);
    unsigned long selected = 0;
    if (!states || slot < FVM_BUTTON_UP_FRAME || slot > FVM_BUTTON_HIT_FRAME ||
        integer_field(clip.resource_result.object, Selected, FVM_BUTTON_DOWN_FRAME, selected) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Slots::iterator cell = states->indexed.find(slot);
    if (cell == states->indexed.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result result = selected == slot ? project(clip, child) : FVM_OK;
    if (result == FVM_OK)
    {
        cell->second = object(child);
        if (slot == FVM_BUTTON_HIT_FRAME)
        {
            states->properties.erase(AuthoredHit);
        }
    }
    return result;
}


/* [GC:] EN/RU: See movieclip_button_states.hpp. / См. movieclip_button_states.hpp. */
FVM_Result fvm_button_select_state(FVM_Object &clip, unsigned int frame)
{
    FVM_Object *states = fvm_button_states(&clip);
    if (!states || frame < FVM_BUTTON_UP_FRAME || frame > FVM_BUTTON_DOWN_FRAME)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = clip.resource_result.object;
    Properties::iterator selected = data->properties.find(Selected);
    if (selected == data->properties.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result result = project(clip, item(states->indexed, frame));
    if (result == FVM_OK)
    {
        selected->second = number(frame);
    }
    return result;
}


/* [GC:] EN/RU: See movieclip_button_states.hpp. / См. movieclip_button_states.hpp. */
FVM_Result fvm_button_state_hit(FVM_Object &clip, double x, double y, bool &hit)
{
    FVM_Object *states = fvm_button_states(&clip);
    FVM_Object *shape = states ? item(states->indexed, FVM_BUTTON_HIT_FRAME) : 0;
    hit = false;
    if (!shape)
    {
        return FVM_OK;
    }
    if (states->properties.find(AuthoredHit) != states->properties.end())
    {
        FVM_Object *children = 0;
        FVM_Result result = fvm_movieclip_scene_children(shape, &children);
        if (result != FVM_OK)
        {
            return result;
        }
        if (children->indexed.empty())
        {
            FVM_Object *paths = 0;
            result = private_object(shape->resource_result.object, "paths", paths);
            if (result != FVM_OK)
            {
                return result;
            }
            if (paths->indexed.empty())
            {
                return fvm_movieclip_world_shape_hit(clip.owner, &clip, x, y, hit);
            }
        }
    }
    FVM_Result result = fvm_movieclip_grid_point(clip.owner, &clip, x, y);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *origin = parent(shape);
    if (origin != &clip)
    {
        FVM_Affine world;
        result = fvm_movieclip_world_matrix(clip.owner, &clip, world);
        if (result != FVM_OK)
        {
            return result;
        }
        double local_x, local_y;
        if (fvm_affine_inverse_point(&world, FVM_AFFINE_POINT, x, y, &local_x, &local_y) != FVM_OK)
        {
            return FVM_OK;
        }
        x = local_x;
        y = local_y;
        if (origin)
        {
            result = fvm_movieclip_world_matrix(clip.owner, origin, world);
            if (result != FVM_OK)
            {
                return result;
            }
            result = fvm_affine_transform_point(&world, local_x, local_y, &x, &y);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return fvm_movieclip_world_shape_hit(clip.owner, shape, x, y, hit);
}
