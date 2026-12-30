/* Copyright (c) 2026 bhgv
 * EN: Instantiate frozen hit geometry and run authored button actions in their timeline scope.
 * RU: Построение геометрии попадания и выполнение действий кнопок в их родительской шкале.
 */
#include "movieclip_button.hpp"
#include "movieclip_button_states.hpp"
#include "../avm2/domain_resource.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_state.hpp"
#include "movieclip_storage.hpp"
#include "stage_update.hpp"
#include "movieclip_sound.hpp"
#include "../core/optional_method.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/source_origin.hpp"
#include "../swf/button_constants.h"
#include "../avm1/block.hpp"
#include "../swf/retained_bytes.hpp"
#include "flashvm/avm1.h"
#include "flashvm/movieclip.h"

namespace
{
using namespace fvm_movieclip_storage;

const fvm_detail::string actions_key("button_actions"); /* Action table and native button identity. */

/* [GC:] EN: Prepare the probe's first-frame geometry without running frame scripts.
 * RU: Подготовить геометрию первого кадра проверки без запуска сценариев. */
FVM_Result prepare_children(FVM_Context *context, FVM_Object *clip, unsigned depth)
{
    if (depth > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *children = 0;
    FVM_Result result = fvm_movieclip_scene_children(clip, &children);
    if (result != FVM_OK)
    {
        return result;
    }
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        FVM_Object *child = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
        FVM_Object *data = 0;
        result = state(child, data);
        if (result == FVM_OK && data->properties.find("static_art") == data->properties.end())
        {
            result = fvm_movieclip_scene_run(context, child, FVM_BUTTON_UP_FRAME, false);
            if (result == FVM_OK)
            {
                result = prepare_children(context, child, depth + 1);
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Build one authored frame in a separate clip. The caller retains
 * the button data and receives the clip on success. A legacy probe follows
 * its button's world matrix without joining the painted tree.
 * RU: Построить авторский кадр в отдельном клипе. Вызывающая сторона
 * удерживает данные кнопки и получает клип при успехе. Проба AVM1 следует
 * мировой матрице кнопки вне дерева отрисовки. */
FVM_Result create_art(FVM_Object &clip, FVM_Object &data, unsigned frame, bool legacy, FVM_Object *&art)
{
    FVM_Context *context = clip.owner;
    FVM_Object *library = 0;
    FVM_Object *frames = 0;
    FVM_Result result = private_object(&data, "library", library);
    if (result == FVM_OK)
    {
        result = private_object(&data, "frames", frames);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_create(context, "", FVM_BUTTON_HIT_FRAME, &art);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *content = 0;
    result = state(art, content);
    if (result != FVM_OK)
    {
        return result;
    }
    if (legacy)
    {
        content->properties.set("parent", object(&clip));
    }
    content->properties.set("library", object(library));
    content->properties.set("frames", object(frames));
    content->properties.set("button_state_art", number(1));
    content->properties.set("entered", number(1));
    content->properties.set("playing", number(0));
    if (frame == FVM_BUTTON_HIT_FRAME)
    {
        content->properties.set("button_probe", number(1));
    }
    result = fvm_movieclip_scene_run(context, art, frame, true);
    if (result == FVM_OK && frame == FVM_BUTTON_HIT_FRAME)
    {
        result = prepare_children(context, art, 0);
    }
    return result;
}


/* [GC:] EN: Build and publish the four authored state objects under a native
 * collector barrier. An empty authored hit frame keeps the SWF visual fallback.
 * RU: Создать и опубликовать четыре авторских объекта под барьером сборщика.
 * Пустой авторский кадр попадания сохраняет проверку видимой графики SWF. */
FVM_Result init_authored_states(FVM_Object &clip, FVM_Object &data)
{
    FVM_NativeCallGuard guard(clip.owner);
    FVM_Object *items[FVM_BUTTON_HIT_FRAME] = {0};
    for (unsigned frame = FVM_BUTTON_UP_FRAME; frame <= FVM_BUTTON_HIT_FRAME; ++frame)
    {
        FVM_Result result = create_art(clip, data, frame, false, items[frame - FVM_BUTTON_UP_FRAME]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return fvm_button_init_states(clip, items, true);
}


/* [GC:] EN: Snapshot matching actions before the first block can change the scene.
 * RU: Скопировать подходящие действия до изменения сцены первым блоком. */
FVM_Result deliver(FVM_Context *context, FVM_Object *clip, unsigned event, unsigned key,
    FVM_ExecutionWorkScope &work)
{
    FVM_Object *data = 0;
    FVM_Object *records = 0;
    if (state(clip, data) != FVM_OK || private_object(data, "button_actions", records) != FVM_OK ||
        !records || records->owner != context || records->indexed.size() > FVM_SWF_BUTTON_MAX_RECORDS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *receiver = parent(clip);
    if (!receiver)
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_Value> blocks;
    for (unsigned long index = 0; index < records->indexed.size(); ++index)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const Slots::const_iterator next = records->indexed.find(index);
        if (next == records->indexed.end() || next->second.type != FVM_VALUE_OBJECT ||
            !next->second.object || next->second.object->owner != context)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *record = next->second.object;
        unsigned long transitions = 0;
        unsigned long selector = 0;
        if (integer_field(record, "events", FVM_SWF_BUTTON_TRANSITIONS, transitions) != FVM_OK ||
            integer_field(record, "key", FVM_SWF_BUTTON_KEY_MAX, selector) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if ((transitions & event) || (key && key == selector))
        {
            const Slots::const_iterator code = record->indexed.find(0);
            if (code == record->indexed.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            blocks.push_back(code->second);
        }
    }
    FVM_StageUpdateEventScope redraw(context, true);
    for (size_t i = 0; i < blocks.size(); ++i)
    {
        fvm_detail::vector<unsigned char> bytes;
        FVM_Result result = fvm_swf::load_block(blocks[i], FVM_SWF_BUTTON_ACTION_BYTES, bytes);
        if (result == FVM_OK)
        {
            const FVM_DebugOrigin origin = fvm_debug_block_origin(context, blocks[i]);
            result = fvm_avm1_execute_block_receiver(context, bytes.begin(), bytes.size(), receiver, &origin);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
void fvm_movieclip_init_button(FVM_Object *clip, FVM_Object *data, FVM_Object *definition)
{
    const Properties::const_iterator actions = definition->properties.find(actions_key);
    if (actions == definition->properties.end())
    {
        return;
    }
    data->properties.set(actions_key, actions->second);
    data->properties.set("playing", number(0));
    const Properties::const_iterator menu = definition->properties.find("button_menu");
    FVM_Value flag;
    fvm_value_boolean(&flag, menu != definition->properties.end() && menu->second.type == FVM_VALUE_BOOLEAN &&
        menu->second.boolean);
    clip->properties.set("trackAsMenu", flag);
    fvm_value_boolean(&flag, 1);
    clip->properties.set("enabled", flag);
    fvm_button_set_prototype(clip);
}


/* EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
bool fvm_movieclip_is_button(FVM_Object *clip)
{
    FVM_Object *data = 0;
    return state(clip, data) == FVM_OK && (data->properties.find(actions_key) != data->properties.end() ||
        fvm_button_states(clip));
}


/* EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
bool fvm_movieclip_is_as3_button(FVM_Object *clip)
{
    FVM_Object *data = 0;
    return state(clip, data) == FVM_OK && (fvm_button_states(clip) ||
        (data->properties.find(actions_key) != data->properties.end() && fvm_avm2_timeline_domain(data)));
}


/* [GC:] EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
FVM_Result fvm_movieclip_prepare_button_states(FVM_Object &clip)
{
    if (fvm_button_states(&clip))
    {
        return FVM_OK;
    }
    return fvm_movieclip_is_as3_button(&clip) ?
        init_authored_states(clip, *clip.resource_result.object) : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
FVM_Result fvm_movieclip_project_button(FVM_Object &clip, unsigned int frame)
{
    if (frame < FVM_BUTTON_UP_FRAME || frame > FVM_BUTTON_DOWN_FRAME)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_movieclip_prepare_button_states(clip);
    if (result == FVM_OK)
    {
        result = fvm_button_select_state(clip, frame);
    }
    if (result == FVM_OK)
    {
        clip.resource_result.object->properties.set("scene_frame", number(frame));
    }
    return result;
}


/* [GC:] EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
FVM_Result fvm_movieclip_button_hit(FVM_Context *context, FVM_Object *clip, double x, double y, bool &hit)
{
    FVM_Object *data = 0;
    FVM_Object *probe = 0;
    hit = false;
    FVM_Result result = state(clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    if (fvm_movieclip_is_as3_button(clip))
    {
        result = fvm_movieclip_prepare_button_states(*clip);
        return result == FVM_OK ? fvm_button_state_hit(*clip, x, y, hit) : result;
    }
    if (private_object(data, "button_hit", probe) != FVM_OK)
    {
        FVM_NativeCallGuard guard(context);
        result = create_art(*clip, *data, FVM_BUTTON_HIT_FRAME, true, probe);
        if (result == FVM_OK)
        {
            data->properties.set("button_hit", object(probe));
        }
    }
    FVM_Object *children = 0;
    if (result == FVM_OK)
    {
        result = fvm_movieclip_scene_children(probe, &children);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (children->indexed.empty())
    {
        return fvm_movieclip_world_shape_hit(context, clip, x, y, hit);
    }
    result = fvm_movieclip_grid_point(context, clip, x, y);
    return result == FVM_OK ? fvm_movieclip_world_shape_hit(context, probe, x, y, hit) : result;
}


/* [GC:] EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
FVM_Result fvm_movieclip_button_frame(FVM_Context *context, FVM_Object *clip, unsigned frame, unsigned sound)
{
    FVM_Object *data = 0;
    FVM_Result result = state(clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool authored = data->properties.find(actions_key) != data->properties.end();
    if (!authored && fvm_button_states(clip))
    {
        return fvm_button_select_state(*clip, frame);
    }
    unsigned long previous = 0;
    result = integer_field(data, "frame", FVM_BUTTON_DOWN_FRAME, previous);
    if (result != FVM_OK)
    {
        return result;
    }
    if (previous != frame || data->properties.find("scene_frame") == data->properties.end())
    {
        result = fvm_movieclip_scene_run(context, clip, frame, true);
        if (result != FVM_OK)
        {
            return result;
        }
        data->properties.set("frame", number(frame));
        data->properties.set("entered", number(1));
        context->stage_update_pending = true;
        if (sound)
        {
            return fvm_movieclip_button_sound(context, clip, sound);
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
FVM_Result fvm_movieclip_button_transition(FVM_Context *context, FVM_Object *clip, unsigned event,
    unsigned frame, const char *method, FVM_ExecutionWorkScope &work)
{
    FVM_Result result = fvm_movieclip_button_frame(context, clip, frame);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *data = clip->resource_result.object;
    if (fvm_button_states(clip) && data->properties.find(actions_key) == data->properties.end())
    {
        return FVM_OK;
    }
    result = fvm_movieclip_button_sound(context, clip, event);
    if (result == FVM_OK)
    {
        result = deliver(context, clip, event, 0, work);
    }
    if (result != FVM_OK || !method)
    {
        return result;
    }
    unsigned version = 0;
    result = fvm_movieclip_movie_version(context, clip, &version);
    if (result == FVM_OK && version >= 6)
    {
        bool removed = false;
        result = fvm_movieclip_scene_removed(context, clip, &removed);
        if (result == FVM_OK && !removed)
        {
            FVM_StageUpdateEventScope redraw(context, true);
            result = fvm_object_call_optional(context, clip, method);
        }
    }
    return result;
}


/* [GC:] EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
FVM_Result fvm_movieclip_button_key(FVM_Context *context, FVM_Object *clip, unsigned key,
    FVM_ExecutionWorkScope &work)
{
    FVM_Object *data = 0;
    if (!key || key > FVM_SWF_BUTTON_KEY_MAX || state(clip, data) != FVM_OK ||
        data->properties.find(actions_key) == data->properties.end())
    {
        return FVM_OK;
    }
    return deliver(context, clip, 0, key, work);
}
