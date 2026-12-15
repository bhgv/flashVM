/* Copyright (c) 2026 bhgv
 * [GC:] EN: Finish the last frame of authored clips dropped by a natural timeline wrap.
 * RU: Завершать последний кадр авторских клипов, исчезающих при возврате шкалы к первому кадру.
 */
#include "frame_phases.hpp"
#include "display_events.hpp"
#include "domain_resource.hpp"
#include "input_events.hpp"
#include "input_target.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
void FramePhases::remember_early_frame(FVM_Object &clip, FVM_Object &data, unsigned long frame)
{
    const Frame item = {&clip, &data, frame, false};
    early_frames_[reinterpret_cast<size_t>(&clip)] = item;
    retained_.push_back(object(&clip));
    retained_.push_back(object(&data));
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::prepare_wrap(FVM_Object &clip)
{
    fvm_detail::vector<FVM_Value> children;
    FVM_ValueVectorRootScope child_roots(context_, children);
    FVM_Result result = fvm_movieclip_scene_wrap_children(clip, work_, children);
    if (result != FVM_OK || children.empty())
    {
        return result;
    }
    fvm_detail::vector<FVM_Value> descendants;
    FVM_ValueVectorRootScope descendant_roots(context_, descendants);
    for (size_t i = 0; result == FVM_OK && i < children.size(); ++i)
    {
        result = capture_display_subtree(*children[i].object, descendants, work_);
    }
    if (result != FVM_OK)
    {
        return result;
    }

    fvm_detail::vector<Frame> finished;
    for (size_t i = 0; i < descendants.size(); ++i)
    {
        FVM_Object &member = *descendants[i].object;
        FVM_Object *data = 0;
        unsigned long selected = 0;
        if (!attached_to_stage(&member) || state(&member, data) != FVM_OK ||
            !selected_frame(member, *data, selected) || !selected || early_frame(member, *data))
        {
            continue;
        }
        unsigned long entered = 0;
        result = fvm_movieclip_scene_advance_departing(member, *data, selected, work_, guard_, entered);
        if (result != FVM_OK)
        {
            return result;
        }
        if (entered)
        {
            remember_early_frame(member, *data, entered);
            const Frame item = {&member, data, entered, true};
            finished.push_back(item);
        }
    }

    DisplayEvents events(work_);
    for (size_t i = 0; result == FVM_OK && i < children.size(); ++i)
    {
        FVM_Object *child = children[i].object;
        if (parent(child) == &clip)
        {
            FVM_NativeCallGuard::RootedRegion rooted(guard_);
            result = events.before_remove(*child, 0);
            if (result == FVM_OK && parent(child) == &clip)
            {
                result = fvm_movieclip_scene_remove(context_, child);
            }
        }
    }
    discard_detached_pointer(context_);
    for (size_t i = 0; result == FVM_OK && i < finished.size(); ++i)
    {
        const Frame &item = finished[i];
        if (!attached_to_stage(item.clip))
        {
            schedule(*item.clip, *item.data, item.frame, true);
        }
    }
    return result;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::prepare_removals(const fvm_detail::vector<FVM_Value> &nodes)
{
    /* EN: Select every active clip before a parent's removal can detach its current subtree.
     * RU: Выбрать кадры всех активных клипов до возможного отсоединения потомков родителем. */
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        FVM_Result result = work_.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object &clip = *nodes[i].object;
        FVM_Object *data = 0;
        if (state(&clip, data) == FVM_OK && fvm_avm2_timeline_domain(data) &&
            attached_to_stage(&clip) && !consume_frame_hold(clip, *data))
        {
            result = select_frame(clip, *data);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        FVM_Object &clip = *nodes[i].object;
        FVM_Object *data = 0;
        unsigned long selected = 0;
        if (!attached_to_stage(&clip) || state(&clip, data) != FVM_OK ||
            !selected_frame(clip, *data, selected) || !selected || early_frame(clip, *data))
        {
            continue;
        }
        FVM_ObjectRootScope retained(context_, data);
        FVM_SceneRemovals prepared = {0, 0};
        const FVM_Result result = selected == 1 ? prepare_wrap(clip) :
            fvm_movieclip_scene_prepare_removals(clip, work_, guard_, prepared);
        if (result != FVM_OK)
        {
            return result;
        }
        if (prepared.count)
        {
            const Removals item = {data, prepared};
            early_removals_[reinterpret_cast<size_t>(&clip)] = item;
            retained_.push_back(object(&clip));
            retained_.push_back(object(data));
        }
    }
    return FVM_OK;
}
}
