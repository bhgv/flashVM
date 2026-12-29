/* Copyright (c) 2026 bhgv
 * [GC:] EN: Pick AS3 input targets from the same clips, depths and masks used for display.
 * RU: Выбирать цели ввода AS3 по клипам, глубинам и маскам нативной сцены.
 */
#include "input_target.hpp"
#include "pointer_bounds.h"
#include "graphics.hpp"
#include "loader_state.hpp"
#include "stage.hpp"
#include "tab_navigation.hpp"
#include "../avm1/display_property_ids.h"
#include "../core/execution_work_scope.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/connection/connections.hpp"
#include "../standard/movieclip_button.hpp"
#include "../standard/movieclip_control_input.hpp"
#include "../standard/movieclip_mask.hpp"
#include "../standard/movieclip_order.hpp"
#include "../standard/movieclip_state.hpp"
#include "../standard/movieclip_viewport.hpp"
#include "flashvm/scene3d.h"
#include "../standard/text_edit.hpp"
#include <limits>
#include <new>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const char MouseEnabled[] = "avm2_mouse_enabled";   /* Native switch for an individual target. */
const char MouseChildren[] = "avm2_mouse_children"; /* Native switch for descendant targeting. */
const char DoubleClickEnabled[] = "avm2_double_click"; /* Native switch for a paired click. */
const char UseHandCursor[] = "avm2_use_hand_cursor"; /* Cursor preference of button-like objects. */
const char HitArea[] = "avm2_hit_area"; /* Traced optional Sprite edge in private input state. */
const fvm_detail::string PointerBounds("desktop_pointer_bounds"); /* Optional owner-authored subtree envelope. */


/* EN: Borrow the input flag storage for a Stage or a native clip.
 * RU: Заимствовать хранилище переключателей ввода сцены или клипа. */
FVM_Object *input_storage(FVM_Object &clip)
{
    if (clip.resource_kind == FVM_RESOURCE_AVM2_STAGE)
    {
        return &clip;
    }
    FVM_Object *data = 0;
    return state(&clip, data) == FVM_OK ? data : 0;
}


/* [GC:] EN: Borrow the optional hit geometry of a rooted Sprite.
 * RU: Заимствовать необязательную область попадания удерживаемого Sprite. */
FVM_Object *hit_area(FVM_Object &clip)
{
    FVM_Object *data = input_storage(clip);
    FVM_Object *area = 0;
    return data && private_object(data, HitArea, area) == FVM_OK ? area : 0;
}


/* [GC:] EN: Test the independent button hit state, editable text layout or own paths of clip.
 * x and y already reflect ancestor grids. Return the result in hit.
 * RU: Проверить HitTest кнопки, разметку редактируемого текста либо свои контуры clip.
 * x и y уже учитывают сетки предков. Результат записать в hit. */
FVM_Result own_hit(FVM_Object &clip, double x, double y, bool &hit)
{
    FVM_Context *context = clip.owner;
    if (fvm_movieclip_is_button(&clip))
    {
        return fvm_movieclip_button_hit(context, &clip, x, y, hit);
    }
    if (FVM_Object *field = fvm_movieclip_text_field(&clip))
    {
        const char *const keys[] = {"_x", "_y", "_width", "_height"}; /* Native field viewport in clip coordinates. */
        double box[4];
        FVM_Result result = target_local(clip, x, y);
        for (size_t i = 0; result == FVM_OK && i < sizeof(keys) / sizeof(*keys); ++i)
        {
            FVM_Value value;
            result = fvm_object_get(context, field, keys[i], &value);
            if (result == FVM_OK && value.type != FVM_VALUE_NUMBER)
            {
                return FVM_INVALID_ARGUMENT;
            }
            box[i] = result == FVM_OK ? value.number : 0;
        }
        hit = result == FVM_OK && box[2] > 0 && box[3] > 0 && x >= box[0] && y >= box[1] &&
            x < box[0] + box[2] && y < box[1] + box[3];
        return result;
    }
    int found = 0;
    const FVM_Result result = fvm_scene3d_clip_hit_own_shape(context, &clip, x, y, &found);
    if (result == FVM_OK)
    {
        hit = found != 0;
    }
    return result;
}


/* [GC:] EN: Reject a subtree only on a definite miss. Read the current
 * transform so moving or scaling a pane does not invalidate its local rectangle.
 * RU: Пропустить поддерево лишь при гарантированном промахе. Читать текущее
 * преобразование, чтобы перенос или масштаб окна сохранял локальные границы. */
bool outside_pointer_bounds(FVM_Object &clip, FVM_Object &data, double x, double y)
{
    const Properties::const_iterator bounds = data.properties.find(PointerBounds);
    if (bounds == data.properties.end())
    {
        return false;
    }
    const Slots &edges = bounds->second.object->indexed;
    if (target_local(clip, x, y) != FVM_OK)
    {
        return false;
    }
    return x < edges.find(0)->second.number || y < edges.find(1)->second.number ||
           x > edges.find(2)->second.number || y > edges.find(3)->second.number;
}


/* [GC:] EN: Snapshot child identities in painter order while the caller's guard keeps
 * the managed graph alive. Capture whether this parent has a ClipDepth mask.
 * RU: Снять снимок потомков в порядке рисования под барьером, удерживающим граф.
 * Отметить наличие у родителя маски ClipDepth. */
FVM_Result pointer_children(FVM_Object &table, FVM_ExecutionWorkScope &work,
                            fvm_detail::vector<FVM_Object *> &snapshot, bool &masks)
{
    fvm_scene_order::Order order;
    FVM_Result result = fvm_scene_order::read(table, order, work);
    if (result != FVM_OK)
    {
        return result;
    }
    const Slots &entries = table.indexed;
    for (Slots::const_iterator i = entries.begin(); !masks && i != entries.end(); ++i)
    {
        FVM_Object *data = 0;
        result = i->second.type == FVM_VALUE_OBJECT ? state(i->second.object, data) : FVM_INVALID_ARGUMENT;
        if (result != FVM_OK)
        {
            return result;
        }
        masks = data->properties.find("clip_depth") != data->properties.end();
    }
    snapshot.reserve(order.size());
    for (size_t i = 0; i < order.size(); ++i)
    {
        const Slots::const_iterator entry = entries.find(order[i]);
        if (entry == entries.end() || entry->second.type != FVM_VALUE_OBJECT || !entry->second.object)
        {
            return FVM_INVALID_ARGUMENT;
        }
        snapshot.push_back(entry->second.object);
    }
    return FVM_OK;
}


/* [GC:] EN: Search painter order front to back. fallback receives noninteractive art.
 * When targets is false, all matching art goes to fallback. Work and level bound traversal.
 * RU: Искать от передних объектов к задним. fallback получает неинтерактивную графику.
 * При targets=false вся найденная графика относится к fallback. Work и level ограничивают обход. */
FVM_Result pick(FVM_Object &clip, FVM_Object *fallback, double x, double y, bool targets, bool sibling_masks,
                unsigned int level, FVM_ExecutionWorkScope &work, FVM_Object *&out, FVM_Object *excluded = 0)
{
    if (&clip == excluded)
    {
        return FVM_OK;
    }
    if (level > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = work.step();
    FVM_Object *data = 0;
    FVM_Object *children = 0;
    if (result != FVM_OK || state(&clip, data) != FVM_OK || private_object(data, "children", children) != FVM_OK)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    if (data->properties.find("clip_depth") != data->properties.end() || outside_pointer_bounds(clip, *data, x, y))
    {
        return FVM_OK;
    }
    FVM_Value visibility;
    result = fvm_movieclip_get_action_property(clip.owner, &clip, FVM_AVM1_PROPERTY_VISIBLE, &visibility);
    if (result != FVM_OK || !visibility.boolean)
    {
        return result;
    }
    bool visible = false;
    result = sibling_masks ? fvm_movieclip_point_in_masks(clip.owner, &clip, x, y, visible, true) :
        fvm_movieclip_script_mask_hit(clip.owner, &clip, x, y, visible, true);
    if (!sibling_masks && result == FVM_OK && visible)
    {
        /* EN: Admit children through the parent's projected viewport even
         * when no timeline sibling mask is present.
         * RU: Допускать потомков через проекцию viewport предка даже
         * при отсутствии соседней маски шкалы кадров. */
        result = fvm_movieclip_viewport_hit(clip.owner, &clip, data, x, y, visible, true);
    }
    if (result != FVM_OK || !visible)
    {
        return result;
    }
    if (targets && display_matches(&clip, InteractiveObjectType))
    {
        const Properties::const_iterator enabled = clip.properties.find("enabled");
        const bool disabled_button = fvm_movieclip_is_as3_button(&clip) && enabled != clip.properties.end() &&
            enabled->second.type == FVM_VALUE_BOOLEAN && !enabled->second.boolean;
        if (disabled_button)
        {
            return FVM_OK;
        }
        fallback = input_enabled(&clip, MouseEnabled) ? &clip : 0;
        targets = input_enabled(&clip, MouseChildren);
    }
    if (!children->indexed.empty() && !fvm_movieclip_is_button(&clip))
    {
        double child_x = x, child_y = y;
        result = fvm_movieclip_grid_point(clip.owner, &clip, child_x, child_y, true);
        fvm_detail::vector<FVM_Object *> entries;
        bool masks = false;
        if (result == FVM_OK)
        {
            result = pointer_children(*children, work, entries, masks);
        }
        for (size_t i = entries.size(); result == FVM_OK && !out && i; --i)
        {
            FVM_Object *child = entries[i - 1];
            if (parent(child) == &clip)
            {
                result = pick(*child, fallback, child_x, child_y, targets, masks, level + 1, work, out, excluded);
            }
        }
    }
    if (result == FVM_OK && !out && fallback)
    {
        bool hit = false;
        FVM_Object *area = hit_area(clip);
        result = area ? fvm_movieclip_world_shape_hit(clip.owner, area, x, y, hit, true) : own_hit(clip, x, y, hit);
        if (result == FVM_OK && hit)
        {
            out = fallback;
        }
    }
    return result;
}


/* [GC:] EN: Accumulate painted accessible descendants. Set inaccessible for
 * a hit with different source provenance. Bound the traversal by depth and work.
 * RU: Собрать доступных закрашенных потомков. Отметить недоступное попадание
 * с другим происхождением. Ограничить обход по depth и work. */
FVM_Result collect_hits(FVM_Object &clip, const fvm_connections::Origin &source, double x, double y,
                        unsigned int depth, FVM_ExecutionWorkScope &work,
                        fvm_detail::vector<FVM_Value> &hits, bool &inaccessible)
{
    if (depth > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = work.step();
    FVM_Object *data = 0, *children = 0;
    if (result != FVM_OK || state(&clip, data) != FVM_OK || private_object(data, "children", children) != FVM_OK)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    if (data->properties.find("clip_depth") != data->properties.end())
    {
        return FVM_OK;
    }
    FVM_Value visible;
    result = fvm_movieclip_get_action_property(clip.owner, &clip, FVM_AVM1_PROPERTY_VISIBLE, &visible);
    if (result != FVM_OK || !visible.boolean)
    {
        return result;
    }
    bool allowed = false;
    result = fvm_movieclip_point_in_masks(clip.owner, &clip, x, y, allowed, true);
    if (result != FVM_OK || !allowed)
    {
        return result;
    }
    if (depth)
    {
        bool hit = false;
        result = own_hit(clip, x, y, hit);
        if (result != FVM_OK)
        {
            return result;
        }
        if (hit)
        {
            const fvm_connections::Origin target = fvm_connections::origin(clip.owner, &clip);
            if (fvm_connections::same_origin(source, target))
            {
                hits.push_back(object(&clip));
            }
            else
            {
                inaccessible = true;
            }
        }
    }
    if (children->indexed.empty() || fvm_movieclip_is_button(&clip))
    {
        return FVM_OK;
    }
    result = fvm_movieclip_grid_point(clip.owner, &clip, x, y, true);
    fvm_scene_order::Order order;
    if (result == FVM_OK)
    {
        result = fvm_scene_order::read(*children, order, work);
    }
    for (size_t i = 0; result == FVM_OK && i < order.size(); ++i)
    {
        const Slots::const_iterator placed = children->indexed.find(order[i]);
        if (placed != children->indexed.end() && placed->second.type == FVM_VALUE_OBJECT &&
            parent(placed->second.object) == &clip)
        {
            result = collect_hits(*placed->second.object, source, x, y, depth + 1, work, hits, inaccessible);
        }
    }
    return result;
}
}


/* [GC:] EN/RU: See input_target.hpp. / См. input_target.hpp. */
FVM_Result objects_at_point(FVM_Object &container, FVM_Object *caller, double x, double y, bool restricted,
                           FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Context *context = container.owner;
    fvm_detail::vector<FVM_Value> hits;
    FVM_ValueVectorRootScope retained(context, hits);
    bool inaccessible = false;
    FVM_Result result = collect_hits(container, fvm_connections::origin(context, caller), x, y, 0, work, hits, inaccessible);
    if (result != FVM_OK || restricted)
    {
        fvm_value_boolean(&out, inaccessible);
        return result;
    }
    FVM_Object *array = 0;
    result = fvm_array_create_like(context, 0, hits.size(), &array, true);
    FVM_ObjectRootScope array_root(context, array);
    for (size_t i = 0; result == FVM_OK && i < hits.size(); ++i)
    {
        result = fvm_array_store_own(context, array, i, hits[i]);
    }
    if (result == FVM_OK)
    {
        out = object(array);
    }
    return result;
}


/* [GC:] EN/RU: See input_target.hpp. / См. input_target.hpp. */
FVM_Result read_hit_area(FVM_Object &target, FVM_Value &out)
{
    out = object(hit_area(target));
    return FVM_OK;
}


/* [GC:] EN/RU: See input_target.hpp. / См. input_target.hpp. */
FVM_Result write_hit_area(FVM_Object &target, FVM_Value value)
{
    FVM_Result result = coerce(target.owner, value, SpriteType);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *data = input_storage(target);
    if (!data)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (value.type == FVM_VALUE_NULL)
    {
        data->properties.erase(HitArea);
    }
    else
    {
        data->properties[HitArea] = value;
    }
    return FVM_OK;
}


/* EN/RU: See input_target.hpp. / См. input_target.hpp. */
const char *input_property(const FVM_Value &name, FVM_Object *clip)
{
    if (load_name(name, "useHandCursor"))
    {
        return !clip || display_matches(clip, SpriteType) || display_matches(clip, SimpleButtonType) ? UseHandCursor : 0;
    }
    if (load_name(name, "mouseChildren"))
    {
        return !clip || display_matches(clip, DisplayContainerType) ? MouseChildren : 0;
    }
    if (clip && !display_matches(clip, InteractiveObjectType))
    {
        return 0;
    }
    if (load_name(name, "mouseEnabled"))
    {
        return MouseEnabled;
    }
    return load_name(name, "doubleClickEnabled") ? DoubleClickEnabled : 0;
}


/* EN/RU: See input_target.hpp. / См. input_target.hpp. */
bool input_enabled(FVM_Object *clip, const char *key)
{
    FVM_Object *data = input_storage(*clip);
    FVM_Value value;
    return data && field(data, key, value) == FVM_OK ? value.boolean : key != DoubleClickEnabled;
}


/* EN/RU: See input_target.hpp. / См. input_target.hpp. */
FVM_Result write_input_property(FVM_Object &target, const char *key, FVM_Value value)
{
    const FVM_Result result = coerce(target.owner, value, BooleanType);
    FVM_Object *data = input_storage(target);
    if (result == FVM_OK && data)
    {
        data->properties[key] = value;
    }
    return data ? result : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See input_target.hpp. / См. input_target.hpp. */
bool double_click_enabled(FVM_Object &target)
{
    return input_enabled(&target, DoubleClickEnabled);
}


/* [GC:] EN/RU: See input_target.hpp. / См. input_target.hpp. */
FVM_Result pointer_target(FVM_Object &stage, double x, double y, FVM_ExecutionWorkScope &work, FVM_Object *&out)
{
    out = 0;
    if (!stage_document(stage))
    {
        return FVM_NOT_FOUND;
    }
    FVM_NativeCallGuard guard(stage.owner);
    const FVM_Result result = pick(stage, &stage, x, y, true, false, 0, work, out);
    if (result == FVM_OK && (!out || (out != &stage && !attached_to_stage(out))))
    {
        out = &stage;
    }
    return result;
}


/* [GC:] EN/RU: See input_target.hpp. / См. input_target.hpp. */
FVM_Result read_drop_target(FVM_Object &sprite, FVM_ExecutionWorkScope &work, FVM_Value &out, bool remember)
try
{
    static const char key[] = "$avm2DropTarget";
    FVM_Context *context = sprite.owner;
    FVM_Object *hit = 0;
    FVM_Result result = FVM_OK;
    if (context->drag_clip == &sprite)
    {
        FVM_NativeCallGuard guard(context);
        FVM_Object *stage = 0;
        result = main_stage(context, false, stage);
        if (result == FVM_OK && stage && attached_to_stage(&sprite))
        {
            result = pick(*stage, stage, context->pointer_world_x, context->pointer_world_y, true, false,
                          0, work, hit, &sprite);
            if (hit && (hit == stage || !attached_to_stage(hit) ||
                !fvm_connections::same_origin(fvm_connections::origin(context, &sprite),
                                              fvm_connections::origin(context, hit))))
            {
                hit = 0;
            }
        }
        if (result == FVM_OK && remember)
        {
            if (hit)
            {
                sprite.properties[key] = object(hit);
            }
            else
            {
                sprite.properties.erase(key);
            }
        }
    }
    else
    {
        private_object(&sprite, key, hit);
    }
    out = object(hit);
    return result;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}


/* [GC:] EN/RU: See input_target.hpp. / См. input_target.hpp. */
FVM_Result pointer_focus_target(FVM_Object &stage, FVM_Object *node, FVM_ExecutionWorkScope &work, FVM_Object *&out)
{
    out = 0;
    for (; node && node != &stage; node = parent(node))
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (!input_enabled(node, MouseEnabled))
        {
            continue;
        }
        FVM_ObjectRootScope retained(stage.owner, node);
        FVM_Value eligible;
        result = read_tab_property(*node, "tabEnabled", eligible);
        if (result != FVM_OK && result != FVM_NOT_FOUND)
        {
            return result;
        }
        if (fvm_textfield_is_input(fvm_movieclip_text_field(node)) ||
            (result == FVM_OK && eligible.type == FVM_VALUE_BOOLEAN && eligible.boolean))
        {
            out = node;
            break;
        }
    }
    return FVM_OK;
}


/* EN/RU: See input_target.hpp. / См. input_target.hpp. */
bool attached_to_stage(FVM_Object *clip)
{
    if (!clip)
    {
        return false;
    }
    FVM_Context *context = clip->owner;
    FVM_Object *root = presented_scene(context, context->swf_root);
    for (unsigned int level = 0; clip && level <= FVM_MOVIECLIP_ADVANCE_MAX_DEPTH; ++level)
    {
        if (clip == root)
        {
            return true;
        }
        clip = parent(clip);
    }
    return false;
}


/* [GC:] EN/RU: See input_target.hpp. / См. input_target.hpp. */
FVM_Result input_focus(FVM_Object &stage, FVM_Object *&out)
{
    out = 0;
    FVM_Result status = FVM_OK;
    if (stage_document(stage))
    {
        status = fvm_input_get_keyboard_focus(stage.owner, &out);
        if (status == FVM_OK && out && out != &stage && !attached_to_stage(out))
        {
            out = 0;
        }
    }
    return status;
}


/* [GC:] EN/RU: See input_target.hpp. / См. input_target.hpp. */
FVM_Result target_local(FVM_Object &target, double &x, double &y)
{
    if (is_stage(target.owner, object(&target)))
    {
        return FVM_OK;
    }
    const FVM_Result result = fvm_scene3d_clip_stage_to_local(target.owner, &target, x, y, &x, &y);
    if (result == FVM_NOT_FOUND)
    {
        x = y = std::numeric_limits<double>::quiet_NaN();
        return FVM_OK;
    }
    return result;
}
}


/* [GC:] EN/RU: See pointer_bounds.h. / См. pointer_bounds.h. */
extern "C" FVM_Result fvm_avm2_set_pointer_bounds(FVM_Context *context, FVM_Object *clip, const FVM_Value *edges)
try
{
    using namespace fvm_movieclip_storage;
    FVM_Object *data = 0;
    if (!context || !clip || clip->owner != context || state(clip, data) != FVM_OK ||
        clip->resource_kind != FVM_RESOURCE_MOVIECLIP)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!edges)
    {
        data->properties.erase(fvm_avm2::PointerBounds);
        return FVM_OK;
    }
    const double finite = std::numeric_limits<double>::max();
    for (unsigned i = 0; i < 4; ++i)
    {
        if (edges[i].type != FVM_VALUE_NUMBER || !(edges[i].number >= -finite && edges[i].number <= finite))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (edges[0].number > edges[2].number || edges[1].number > edges[3].number)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Properties::iterator current = data->properties.find(fvm_avm2::PointerBounds);
    if (current != data->properties.end())
    {
        Slots &stored = current->second.object->indexed;
        for (unsigned i = 0; i < 4; ++i)
        {
            stored.find(i)->second = edges[i];
        }
        return FVM_OK;
    }
    FVM_Object *record = 0;
    FVM_Result result = fvm_object_create(context, &record);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, record);
    for (unsigned i = 0; i < 4; ++i)
    {
        record->indexed[i] = edges[i];
    }
    data->properties[fvm_avm2::PointerBounds] = object(record);
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
