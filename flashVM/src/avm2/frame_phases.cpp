/* Copyright (c) 2026 bhgv
 * [GC:] EN: Run AS3 frame phases on the host's retained display roots.
 * RU: Выполнять кадровые фазы AS3 на удерживаемых корнях сцены хоста.
 */
#include "frame_phases.hpp"
#include "display_events.hpp"
#include "events.hpp"
#include "stage.hpp"
#include "timeline.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_scene.hpp"
#include "flashvm/movieclip.h"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FramePhases::FramePhases(FVM_Context *context, FVM_ExecutionWorkScope &work, FVM_NativeCallGuard &guard)
    : context_(context), work_(work), guard_(guard), roots_(context, retained_)
{
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
void FramePhases::schedule(FVM_Object &clip, FVM_Object &data, unsigned long frame)
{
    retained_.push_back(object(&clip));
    retained_.push_back(object(&data));
    const Frame item = {&clip, &data, frame};
    pending_.push_back(item);
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::broadcast(FVM_Object &root, LoaderEvent id)
{
    fvm_detail::vector<FVM_Value> nodes;
    FVM_ValueVectorRootScope retained(context_, nodes);
    FVM_Result result = capture_display_subtree(root, nodes, work_);
    for (size_t i = 0; result == FVM_OK && i < nodes.size(); ++i)
    {
        FVM_Object &node = *nodes[i].object;
        if (has_event_table(node))
        {
            bool removed = false;
            result = fvm_movieclip_scene_removed(context_, &node, &removed);
            if (result == FVM_OK && !removed)
            {
                FVM_NativeCallGuard::RootedRegion rooted(guard_);
                result = dispatch_native_event(node, id, work_);
            }
        }
    }
    return result;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::event(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels, LoaderEvent id)
{
    if (!context_)
    {
        return FVM_OK;
    }
    FVM_Result result = broadcast(root, id);
    for (size_t i = 0; result == FVM_OK && i < levels.size(); ++i)
    {
        result = broadcast(*levels[i], id);
    }
    if (result != FVM_OK || &root != context_->swf_root)
    {
        return result;
    }
    FVM_Object *stage = 0;
    result = main_stage(context_, false, stage);
    if (result != FVM_OK || !stage || !has_event_table(*stage))
    {
        return result;
    }
    FVM_ObjectRootScope retained(context_, stage);
    FVM_NativeCallGuard::RootedRegion rooted(guard_);
    return dispatch_native_event(*stage, id, work_);
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::run_scripts()
{
    for (size_t i = 0; i < pending_.size(); ++i)
    {
        const Frame &item = pending_[i];
        FVM_Object *state_now = 0;
        if (state(item.clip, state_now) != FVM_OK || state_now != item.data)
        {
            continue;
        }
        FVM_Value entered, frame;
        FVM_Result result = field(state_now, "entered", entered);
        if (result == FVM_OK)
        {
            result = field(state_now, "frame", frame);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (entered.type == FVM_VALUE_NUMBER && entered.number &&
            frame.type == FVM_VALUE_NUMBER && frame.number == item.frame)
        {
            FVM_NativeCallGuard::RootedRegion rooted(guard_);
            result = dispatch_frame_script(*item.clip, *item.data, item.frame, work_);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::finish(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels)
{
    FVM_Result result = event(root, levels, FrameConstructed);
    if (result == FVM_OK)
    {
        result = run_scripts();
    }
    return result == FVM_OK ? event(root, levels, ExitFrame) : result;
}
}
