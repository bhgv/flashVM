/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain SWF 9 nested frame seek state across the late script phase.
 * RU: Удерживать состояние вложенных переходов SWF 9 при поздних кадровых скриптах.
 */
#include "frame_phases.hpp"
#include "domain_resource.hpp"
#include "input_target.hpp"
#include "../core/execution_work_scope.hpp"
#include "../standard/movieclip_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../swf/format_constants.h"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;

namespace
{
const char HoldPlayhead[] = "__avm2_hold_playhead"; /* Owner-thread hold on the current timeline state. */
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FramePhases::SeekCaller::SeekCaller(FVM_Context &context, size_t allowance, unsigned int next_depth)
    : phases_(context.avm2_frame_phases), previous_(phases_ ? phases_->seek_caller_ : 0),
      available(allowance), depth(next_depth)
{
    if (phases_)
    {
        phases_->seek_caller_ = this;
    }
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FramePhases::SeekCaller::~SeekCaller()
{
    if (phases_)
    {
        phases_->seek_caller_ = previous_;
    }
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::project_enter_seek(FVM_Context &context, FVM_Object &clip, FVM_Object &data,
    unsigned long frame, bool play)
{
    FramePhases *phases = context.avm2_frame_phases;
    FVM_Object *domain = fvm_avm2_timeline_domain(&data);
    if (!phases || !phases->dispatching_enter_ || !domain || !attached_to_stage(&clip))
    {
        return FVM_OK;
    }
    const FVM_SceneRemovals removals = phases->early_removals(clip, data);
    const SeekCaller *caller = phases->seek_caller_;
    const FVM_Result result = phases->construction_.preview(clip, data, *domain, frame,
        removals.frame == frame ? removals.count : 0, true,
        caller ? caller->available : 0, caller ? caller->depth : 0);
    unsigned long selected;
    if (result == FVM_OK && play && phases->construction_.prepared(clip, frame) &&
        phases->selected_frame(clip, data, selected) && !selected)
    {
        data.properties[HoldPlayhead] = number(1);
    }
    return result;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
void FramePhases::hold_seek_placement(FVM_Object &clip)
{
    FVM_Object *data = 0;
    if (state(&clip, data) == FVM_OK && fvm_avm2_timeline_domain(data) && attached_to_stage(&clip))
    {
        data->properties[HoldPlayhead] = number(1);
    }
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
void FramePhases::hold_constructed_seek(FVM_Context &context, FVM_Object &clip, FVM_Object &data)
{
    unsigned int version = 0;
    if (dispatching_constructed(context) && attached_to_stage(&clip) &&
        fvm_movieclip_movie_version(&context, &clip, &version) == FVM_OK && version == FVM_SWF_VERSION_9)
    {
        data.properties[HoldPlayhead] = number(1);
    }
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
bool FramePhases::pending_frame_hold(FVM_Object &data) const
{
    return data.properties.find(HoldPlayhead) != data.properties.end();
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
bool FramePhases::frame_held(const FVM_Object &clip, const FVM_Object &data) const
{
    const fvm_detail::map<size_t, FVM_Object *>::const_iterator seen =
        held_frames_.find(reinterpret_cast<size_t>(&clip));
    return seen != held_frames_.end() && seen->second == &data;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
bool FramePhases::consume_frame_hold(FVM_Object &clip, FVM_Object &data)
{
    bool hold = pending_frame_hold(data);
    if (hold)
    {
        data.properties.erase(HoldPlayhead);
    }
    else if (!held_frames_.empty())
    {
        FVM_Object *container = parent(&clip);
        FVM_Object *current = 0;
        hold = container && state(container, current) == FVM_OK && frame_held(*container, *current);
    }
    if (hold)
    {
        retained_.push_back(object(&clip));
        retained_.push_back(object(&data));
        held_frames_[reinterpret_cast<size_t>(&clip)] = &data;
    }
    return hold;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
void FramePhases::record_late_script(FVM_Context &context, FVM_Object &clip, FVM_Object &data, unsigned long frame)
{
    FramePhases *phases = context.avm2_frame_phases;
    if (!phases || !phases->replay_late_children_ || phases->late_children_.empty())
    {
        return;
    }
    const fvm_detail::map<size_t, FVM_Object *>::const_iterator constructing =
        phases->late_script_states_.find(reinterpret_cast<size_t>(&clip));
    FVM_Value current;
    if (constructing != phases->late_script_states_.end() && constructing->second == &data &&
        field(&data, "frame", current) == FVM_OK && current.type == FVM_VALUE_NUMBER && current.number == frame)
    {
        phases->retained_.push_back(object(&clip));
        phases->retained_.push_back(object(&data));
        const Frame item = {&clip, &data, frame, false};
        phases->cleanup_.push_back(item);
    }
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::enter_late_children()
{
    const FVM_SceneRemovals none = {0, 0};
    for (size_t i = 0; i < late_children_.size(); ++i)
    {
        FVM_Result result = work_.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const NewChild child = late_children_[i];
        FVM_Object *data = 0;
        if (!attached_to_stage(child.clip) || state(child.clip, data) != FVM_OK || data != child.data)
        {
            continue;
        }
        unsigned long frame = 0;
        result = fvm_movieclip_scene_apply_seek(*child.clip, work_, guard_, none, frame);
        if (result != FVM_OK)
        {
            return result;
        }
        if (frame)
        {
            schedule(*child.clip, *data, frame);
        }
    }
    late_children_.clear();
    late_script_states_.clear();
    return FVM_OK;
}
}
