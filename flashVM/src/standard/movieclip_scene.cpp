/* EN: Advance and reconstruct SWF display lists.
 * RU: Продвигать и восстанавливать списки отображения SWF. */
#include "movieclip_scene.hpp"
#include "movieclip_button.hpp"
#include "movieclip_state.hpp"
#include "../avm2/domain_resource.hpp"
#include "../avm2/timeline_events.hpp"
#include "movieclip_tab_focus.hpp"
#include "movieclip_video.hpp"
#include "movieclip_constants.h"
#include "scene_constants.h"
#include "../swf/format_constants.h"
#include "../swf/button_constants.h"
#include "../core/execution_work_scope.hpp"
#include "../swf/clip_action_constants.h"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/stage.h"
#include <cmath>
#include <cstring>

#include "movieclip_scene_controls.inc"


/* [GC:] EN/RU: See movieclip_scene.hpp. / См. movieclip_scene.hpp. */
FVM_Result fvm_movieclip_scene_prepare_removals(FVM_Object &clip, FVM_ExecutionWorkScope &work,
                                               FVM_NativeCallGuard &guard, FVM_SceneRemovals &removals)
{
    FVM_Context *context = clip.owner;
    FVM_Object *data = 0;
    FVM_Result result = fvm_movieclip_scene_state(&clip, &data);
    if (result != FVM_OK || !fvm_avm2_timeline_domain(data) ||
        data->properties.find("scene_frame") == data->properties.end() ||
        data->properties.find("button_actions") != data->properties.end() ||
        data->properties.find("button_state_art") != data->properties.end() ||
        data->properties.find("button_probe") != data->properties.end())
    {
        return result;
    }
    FVM_Value entered, playing;
    unsigned long frame = 0, total = 0, projected = 0;
    if (field(data, "entered", entered) != FVM_OK || entered.type != FVM_VALUE_NUMBER || !entered.number ||
        field(data, "playing", playing) != FVM_OK || playing.type != FVM_VALUE_NUMBER || !playing.number ||
        integer(data, "frame", FVM_MOVIECLIP_MAX_FRAMES, frame) != FVM_OK ||
        integer(data, "total", FVM_MOVIECLIP_MAX_FRAMES, total) != FVM_OK || frame >= total ||
        integer(data, "scene_frame", FVM_MOVIECLIP_MAX_FRAMES, projected) != FVM_OK || projected != frame)
    {
        return FVM_OK;
    }
    FVM_Object *frames = 0, *list = 0;
    result = object(context, data, "frames", frames);
    if (result == FVM_OK)
    {
        result = controls(context, frames, frame + 1, list);
    }
    if (result != FVM_OK || !list)
    {
        return result;
    }
    const Slots::const_iterator first = list->indexed.find(0);
    unsigned long first_op = 0;
    if (first == list->indexed.end() || first->second.type != FVM_VALUE_OBJECT || !first->second.object ||
        integer(first->second.object, "op", FVM_SWF_TAG_SET_TAB_INDEX, first_op) != FVM_OK ||
        (first_op != FVM_SWF_TAG_REMOVE_OBJECT && first_op != FVM_SWF_TAG_REMOVE_OBJECT2))
    {
        return FVM_OK;
    }
    fvm_detail::vector<Properties> snapshot;
    result = snapshot_controls(context, list, snapshot, work);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t count = 0;
    for (; count < snapshot.size(); ++count)
    {
        unsigned long op = 0;
        if (integer(snapshot[count], "op", FVM_SWF_TAG_SET_TAB_INDEX, op) != FVM_OK ||
            (op != FVM_SWF_TAG_REMOVE_OBJECT && op != FVM_SWF_TAG_REMOVE_OBJECT2))
        {
            break;
        }
    }
    if (!count)
    {
        return FVM_OK;
    }
    FVM_Object *children = 0;
    result = fvm_movieclip_scene_children(&clip, &children);
    unsigned int version = 0;
    const bool notify_first = fvm_movieclip_movie_version(context, &clip, &version) == FVM_OK &&
        version == FVM_SWF_VERSION_9;
    FVM_ObjectRootScope child_slots(context, children);
    FVM_ObjectRootScope clip_state(context, data);
    FVM_Value navigation;
    fvm_value_undefined(&navigation);
    field(data, FVM_MOVIECLIP_NAVIGATION_KEY, navigation);
    fvm_avm2::TimelineEvents events(notify_first ? 0 : &clip, work);
    if (result == FVM_OK)
    {
        result = events.before_frame(true);
    }
    for (size_t i = 0; result == FVM_OK && i < count; ++i)
    {
        FVM_NativeCallGuard::RootedRegion rooted(guard);
        result = apply(context, &clip, children, snapshot[i], true, notify_first ? &work : 0);
        if (notify_first)
        {
            FVM_Object *current = 0;
            FVM_Value updated;
            fvm_value_undefined(&updated);
            field(data, FVM_MOVIECLIP_NAVIGATION_KEY, updated);
            if (fvm_movieclip_scene_state(&clip, &current) != FVM_OK || current != data ||
                updated.type != navigation.type || (updated.type == FVM_VALUE_NUMBER && updated.number != navigation.number))
            {
                return result;
            }
        }
    }
    if (result == FVM_OK)
    {
        result = events.after_projection();
    }
    if (result != FVM_OK)
    {
        return result;
    }
    removals.frame = frame + 1;
    removals.count = count;
    FVM_NativeCallGuard::RootedRegion rooted(guard);
    return events.deliver();
}


/* [GC:] EN/RU: See movieclip_scene.hpp. / См. movieclip_scene.hpp. */
FVM_Result fvm_movieclip_scene_departing(FVM_Object &clip, unsigned long frame, FVM_ExecutionWorkScope &work,
                                         fvm_detail::vector<FVM_Value> &departing)
{
    FVM_Context *context = clip.owner;
    FVM_Object *data = 0, *frames = 0, *children = 0, *list = 0;
    FVM_Result result = fvm_movieclip_scene_state(&clip, &data);
    if (result == FVM_OK)
    {
        result = object(context, data, "frames", frames);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_scene_children(&clip, &children);
    }
    if (result != FVM_OK || children->indexed.empty())
    {
        return result;
    }
    Display desired;
    for (unsigned long current = 1; result == FVM_OK && current <= frame; ++current)
    {
        result = work.step();
        if (result == FVM_OK)
        {
            result = controls(context, frames, current, list);
        }
        fvm_detail::vector<Properties> snapshot;
        if (result == FVM_OK)
        {
            result = snapshot_controls(context, list, snapshot, work);
        }
        for (size_t i = 0; result == FVM_OK && i < snapshot.size(); ++i)
        {
            result = work.step();
            if (result == FVM_OK)
            {
                result = accumulate(context, snapshot[i], desired, true);
            }
        }
    }
    for (Slots::const_iterator i = children->indexed.begin();
         result == FVM_OK && i != children->indexed.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            break;
        }
        FVM_Object *state = 0;
        if (i->second.type != FVM_VALUE_OBJECT || fvm_movieclip_scene_state(i->second.object, &state) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Properties::const_iterator token = state->properties.find("scene_token");
        if (token == state->properties.end() || token->second.number == 0)
        {
            continue;
        }
        Display::iterator next = desired.find(i->first);
        const Properties::const_iterator symbol = state->properties.find("scene_symbol");
        if (next == desired.end() || next->second["token"].number != token->second.number ||
            symbol == state->properties.end() || next->second["symbol"].object != symbol->second.object)
        {
            departing.push_back(i->second);
        }
    }
    return result;
}


/* EN/RU: See movieclip_scene.hpp. / См. movieclip_scene.hpp. */
FVM_Result fvm_movieclip_scene_run(FVM_Context *c, FVM_Object *parent, unsigned long frame, bool loop, size_t consumed)
{
    if (!c || !parent || parent->owner != c || frame < 1 || frame > FVM_MOVIECLIP_MAX_FRAMES)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Temporary projections retain managed pointers while constructors execute. */
    FVM_NativeCallGuard guard(c);


    FVM_ExecutionWorkScope work(c);
    FVM_Object *data = 0, *frames = 0, *children = 0;
    FVM_Result r = fvm_movieclip_scene_state(parent, &data);
    if (r != FVM_OK || data->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool authored_button = data->properties.find("button_actions") != data->properties.end();
    const bool probe = data->properties.find("button_probe") != data->properties.end();
    const bool avm2 = c->avm2_domains && fvm_avm2_timeline_domain(data);
    if (authored_button && !probe && avm2)
    {
        return fvm_movieclip_project_button(*parent, static_cast<unsigned>(frame));
    }
    r = object(c, data, "frames", frames);
    if (r != FVM_OK)
    {
        return r;
    }
    unsigned long previous = 0;
    if (data->properties.find("scene_frame") != data->properties.end())
    {
        r = integer(data, "scene_frame", FVM_MOVIECLIP_MAX_FRAMES, previous);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    r = fvm_movieclip_scene_children(parent, &children);
    if (r != FVM_OK)
    {
        return r;
    }
    const bool button = authored_button || data->properties.find("button_state_art") != data->properties.end() ||
        (probe && frame == FVM_BUTTON_HIT_FRAME);
    if (!button && !loop && frame == previous + 1)
    {
        FVM_Object *list = 0;
        r = controls(c, frames, frame, list);
        if (r != FVM_OK)
        {
            return r;
        }
        fvm_detail::vector<Properties> snapshot;
        r = snapshot_controls(c, list, snapshot, work);
        if (r != FVM_OK)
        {
            return r;
        }
        if (consumed > snapshot.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (size_t i = consumed; i < snapshot.size(); ++i)
        {
            r = work.step();
            if (r != FVM_OK)
            {
                return r;
            }
            r = apply(c, parent, children, snapshot[i], avm2);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    else
    {
        Display desired;
        for (unsigned long current = button ? frame : 1; current <= frame; ++current)
        {
            r = work.step();
            if (r != FVM_OK)
            {
                return r;
            }
            FVM_Object *list = 0;
            r = controls(c, frames, current, list);
            if (r != FVM_OK)
            {
                return r;
            }
            fvm_detail::vector<Properties> snapshot;
            r = snapshot_controls(c, list, snapshot, work);
            if (r != FVM_OK)
            {
                return r;
            }
            for (size_t i = 0; i < snapshot.size(); ++i)
            {
                r = work.step();
                if (r != FVM_OK)
                {
                    return r;
                }
                r = accumulate(c, snapshot[i], desired, avm2);
                if (r != FVM_OK)
                {
                    return r;
                }
            }
        }
        /* [GC:] Snapshot child edges before unlinking changes the live table. */
        if (children->owner != c || children->indexed.size() > FVM_MOVIECLIP_ADVANCE_MAX_CHILDREN)
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_detail::map<size_t, bool> seen;
        for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
        {
            r = work.step();
            if (r != FVM_OK)
            {
                return r;
            }
            /* Reject the whole local topology before removing even its first old instance.
             * [GC:] These identities stay rooted by the enclosing native scene barrier. */
            FVM_Object *candidate = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
            FVM_Object *candidate_state = 0;
            if (!candidate || candidate == parent || candidate->owner != c ||
                fvm_movieclip_scene_state(candidate, &candidate_state) != FVM_OK || candidate_state->owner != c ||
                seen.find(reinterpret_cast<size_t>(candidate)) != seen.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            seen[reinterpret_cast<size_t>(candidate)] = true;
        }
        Slots old = children->indexed;
        for (Slots::iterator i = old.begin(); i != old.end(); ++i)
        {
            r = work.step();
            if (r != FVM_OK)
            {
                return r;
            }
            if (i->second.type != FVM_VALUE_OBJECT || !i->second.object || i->second.object->owner != c)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Object *state = 0;
            r = fvm_movieclip_scene_state(i->second.object, &state);
            if (r != FVM_OK)
            {
                return r;
            }
            if (state->properties.find("scene_token") == state->properties.end())
            {
                continue;
            }
            unsigned long token = 0;
            r = integer(state, "scene_token", FVM_SCENE_MAX_TOKEN, token);
            if (r != FVM_OK)
            {
                return r;
            }
            if (!token)
            {
                continue;
            }
            Display::iterator expected = desired.find(i->first);
            if (expected == desired.end() || expected->second["token"].number != token ||
                expected->second["symbol"].object != state->properties["scene_symbol"].object)
            {
                r = fvm_movieclip_scene_remove(c, i->second.object);
                if (r != FVM_OK)
                {
                    return r;
                }
            }
        }
        for (Display::iterator i = desired.begin(); i != desired.end(); ++i)
        {
            r = work.step();
            if (r != FVM_OK)
            {
                return r;
            }
            FVM_Object *placement = 0;
            r = record(c, i->second, &placement);
            if (r != FVM_OK)
            {
                return r;
            }
            FVM_Object *existing = child(children, i->first), *state = 0;
            bool reusable = false;
            if (existing && fvm_movieclip_scene_state(existing, &state) == FVM_OK &&
                state->properties.find("scene_token") != state->properties.end())
            {
                reusable = state->properties["scene_token"].number == i->second["token"].number &&
                           state->properties["scene_symbol"].object == i->second["symbol"].object;
            }
            if (reusable)
            {
                /* Restore optional display effects when seeking before the first authored change. */
                const char *numeric_fields[] = {"clip_depth", "swf_blend", "swf_cache", "ratio"};
                for (size_t index = 0; index < sizeof(numeric_fields) / sizeof(numeric_fields[0]); ++index)
                {
                    const char *key = numeric_fields[index];
                    if (state->properties.find(key) != state->properties.end() &&
                        placement->properties.find(key) == placement->properties.end())
                    {
                        placement->properties[key] = number(0);
                    }
                }
                if (state->properties.find("swf_filters") != state->properties.end() &&
                    placement->properties.find("swf_filters") == placement->properties.end())
                {
                    FVM_Value empty;
                    fvm_value_undefined(&empty);
                    empty.type = FVM_VALUE_NULL;
                    placement->properties["swf_filters"] = empty;
                }
                if (state->properties.find("swf_tab_index") != state->properties.end() &&
                    placement->properties.find("swf_tab_index") == placement->properties.end())
                {
                    FVM_Value empty;
                    fvm_value_undefined(&empty);
                    placement->properties["swf_tab_index"] = empty;
                }
                r = fvm_movieclip_scene_update(c, existing, placement);
            }
            else
            {
                r = fvm_movieclip_scene_insert(c, parent, placement, &existing);
            }
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    data->properties["scene_frame"] = number(frame);
    return FVM_OK;
}
