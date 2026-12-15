/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain the natural AVM2 playhead selection while broadcasting ENTER_FRAME.
 * RU: Удерживать выбранный кадр шкалы AVM2 во время рассылки ENTER_FRAME.
 */
#include "frame_phases.hpp"
#include "domain_resource.hpp"
#include "input_target.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::select_frame(FVM_Object &clip, FVM_Object &data)
{
    FVM_Value entered;
    if (field(&data, "entered", entered) != FVM_OK || !entered.number)
    {
        return FVM_OK;
    }
    unsigned long total, current;
    FVM_Result result = integer_field(&data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (result != FVM_OK || total <= 1)
    {
        return result;
    }
    result = integer_field(&data, "frame", FVM_MOVIECLIP_MAX_FRAMES, current);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value playing;
    result = field(&data, "playing", playing);
    if (result != FVM_OK)
    {
        return result;
    }
    const unsigned long frame = playing.number ? (current == total ? 1 : current + 1) : 0;
    retained_.push_back(object(&clip));
    retained_.push_back(object(&data));
    const Frame selection = {&clip, &data, frame, false};
    selected_frames_[reinterpret_cast<size_t>(&clip)] = selection;
    return FVM_OK;
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
bool FramePhases::selected_frame(const FVM_Object &clip, const FVM_Object &data, unsigned long &out) const
{
    const fvm_detail::map<size_t, Frame>::const_iterator selection =
        selected_frames_.find(reinterpret_cast<size_t>(&clip));
    if (selection == selected_frames_.end() || selection->second.data != &data)
    {
        return false;
    }
    out = selection->second.frame;
    return true;
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
unsigned long FramePhases::visible_frame(const FVM_Object &clip, const FVM_Object &data)
{
    const FramePhases *phases = clip.owner->avm2_frame_phases;
    unsigned long selected = 0;
    if (phases && phases->dispatching_enter_)
    {
        phases->selected_frame(clip, data, selected);
    }
    return selected;
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Object *FramePhases::visible_child(FVM_Object *child)
{
    const FramePhases *phases = child ? child->owner->avm2_frame_phases : 0;
    return phases && phases->dispatching_enter_ && phases->construction_.pending(*child) ? 0 : child;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::prepare_placements(const fvm_detail::vector<FVM_Value> &nodes)
{
    construction_.begin();
    FVM_Result result = FVM_OK;
    for (size_t i = 0; result == FVM_OK && i < nodes.size(); ++i)
    {
        FVM_Object &clip = *nodes[i].object;
        FVM_Object *data = 0;
        unsigned long frame = 0;
        if (state(&clip, data) != FVM_OK || !selected_frame(clip, *data, frame) || !frame ||
            !attached_to_stage(&clip) || early_frame(clip, *data))
        {
            continue;
        }
        FVM_Object *domain = fvm_avm2_timeline_domain(data);
        if (domain)
        {
            const FVM_SceneRemovals removals = early_removals(clip, *data);
            result = construction_.preview(clip, *data, *domain, frame, removals.frame == frame ? removals.count : 0);
        }
    }
    return result;
}
}
