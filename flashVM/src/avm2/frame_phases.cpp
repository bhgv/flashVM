/* Copyright (c) 2026 bhgv
 * [GC:] EN: Run AS3 frame phases on the host's retained display roots.
 * RU: Выполнять кадровые фазы AS3 на удерживаемых корнях сцены хоста.
 */
#include "frame_phases.hpp"
#include "display_events.hpp"
#include "events.hpp"
#include "frame_subscriptions.hpp"
#include "stage.hpp"
#include "timeline.hpp"
#include "input_target.hpp"
#include "domain_resource.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_scene.hpp"
#include "../standard/movieclip_state.hpp"
#include "flashvm/movieclip.h"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FramePhases::FramePhases(FVM_Context *context, FVM_ExecutionWorkScope &work, FVM_NativeCallGuard &guard)
    : context_(context), previous_(context ? context->avm2_frame_phases : 0), work_(work), guard_(guard),
      construction_(context, work),
      recording_seeks_(true), recording_late_children_(false), replay_late_children_(false),
      dispatching_enter_(false), dispatching_constructed_(false),
      script_clip_(0), script_seek_(0),
      script_play_(false), next_script_(0),
      roots_(context, retained_), seek_roots_(context, seeks_)
{
    if (context_)
    {
        context_->avm2_frame_phases = this;
    }
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FramePhases::~FramePhases()
{
    if (context_)
    {
        context_->avm2_frame_phases = previous_;
    }
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
void FramePhases::request_seek(FVM_Context &context, FVM_Object &clip)
{
    FramePhases *phases = context.avm2_frame_phases;
    if (phases && phases->recording_seeks_ && attached_to_stage(&clip))
    {
        phases->seeks_.push_back(object(&clip));
        phases->selected_frames_.erase(reinterpret_cast<size_t>(&clip));
        FVM_Object *data = 0;
        if (phases->dispatching_constructed_ && state(&clip, data) == FVM_OK)
        {
            hold_constructed_seek(context, clip, *data);
        }
    }
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
bool FramePhases::dispatching_constructed(const FVM_Context &context)
{
    return context.avm2_frame_phases && context.avm2_frame_phases->dispatching_constructed_;
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FrameConstruction *FramePhases::construction(FVM_Context &context)
{
    return context.avm2_frame_phases ? &context.avm2_frame_phases->construction_ : 0;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
void FramePhases::record_late_child(FVM_Context &context, FVM_Object &clip, FVM_Object &data)
{
    FramePhases *phases = context.avm2_frame_phases;
    if (phases && phases->recording_late_children_)
    {
        const NewChild child = {&clip, &data};
        phases->retained_.push_back(object(&clip));
        phases->retained_.push_back(object(&data));
        phases->late_children_.push_back(child);
        if (phases->replay_late_children_)
        {
            phases->late_script_states_[reinterpret_cast<size_t>(&clip)] = &data;
        }
    }
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
bool FramePhases::queue_script_seek(FVM_Context &context, FVM_Object &clip, unsigned long frame, bool play)
{
    FramePhases *phases = context.avm2_frame_phases;
    if (!phases || phases->script_clip_ != &clip)
    {
        return false;
    }
    phases->script_seek_ = frame;
    phases->script_play_ = play;
    return true;
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
unsigned long FramePhases::early_frame(FVM_Object &clip, FVM_Object &data) const
{
    const fvm_detail::map<size_t, Frame>::const_iterator early =
        early_frames_.find(reinterpret_cast<size_t>(&clip));
    FVM_Value entered, frame;
    if (early == early_frames_.end() || early->second.data != &data ||
        field(&data, "entered", entered) != FVM_OK || entered.type != FVM_VALUE_NUMBER || !entered.number ||
        field(&data, "frame", frame) != FVM_OK || frame.type != FVM_VALUE_NUMBER || frame.number != early->second.frame)
    {
        return 0;
    }
    return early->second.frame;
}


/* EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_SceneRemovals FramePhases::early_removals(FVM_Object &clip, FVM_Object &data) const
{
    const fvm_detail::map<size_t, Removals>::const_iterator early =
        early_removals_.find(reinterpret_cast<size_t>(&clip));
    const FVM_SceneRemovals none = {0, 0};
    return early != early_removals_.end() && early->second.data == &data ? early->second.result : none;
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
FVM_Result FramePhases::prepare_removals(const fvm_detail::vector<FVM_Value> &nodes)
{
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        FVM_Result result = work_.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object &clip = *nodes[i].object;
        FVM_Object *data = 0;
        if (state(&clip, data) != FVM_OK || !fvm_avm2_timeline_domain(data) || !attached_to_stage(&clip) ||
            consume_frame_hold(clip, *data))
        {
            continue;
        }
        FVM_ObjectRootScope retained(context_, data);
        FVM_SceneRemovals prepared = {0, 0};
        if (context_->avm2_frame_subscriptions)
        {
            result = select_frame(clip, *data);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        result = fvm_movieclip_scene_prepare_removals(clip, work_, guard_, prepared);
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


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::event(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels, LoaderEvent id)
{
    if (!context_ || (id != EnterFrame && !context_->avm2_frame_subscriptions))
    {
        return FVM_OK;
    }
    const bool canonical = &root == context_->swf_root;
    fvm_detail::vector<FVM_Value> nodes;
    FVM_ValueVectorRootScope retained_nodes(context_, nodes);
    FVM_Result result = capture_display_subtree(root, nodes, work_);
    for (size_t i = 0; result == FVM_OK && i < levels.size(); ++i)
    {
        result = capture_display_subtree(*levels[i], nodes, work_);
    }
    if (result == FVM_OK && id == EnterFrame)
    {
        result = prepare_removals(nodes);
    }
    if (result != FVM_OK || !context_->avm2_frame_subscriptions)
    {
        return result;
    }
    if (canonical)
    {
        FVM_Object *stage = 0;
        result = main_stage(context_, false, stage);
        if (result != FVM_OK)
        {
            return result;
        }
        if (stage)
        {
            nodes.push_back(object(stage));
        }
    }
    fvm_detail::vector<FVM_Value> receivers;
    FVM_ValueVectorRootScope retained_receivers(context_, receivers);
    fvm_detail::map<size_t, bool> scheduled;
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        FVM_Object &target = *nodes[i].object;
        const size_t key = reinterpret_cast<size_t>(&target);
        if (scheduled.find(key) == scheduled.end() && frame_subscribed(target, id))
        {
            receivers.push_back(nodes[i]);
            scheduled[key] = true;
        }
    }
    if (canonical)
    {
        result = append_frame_subscribers(*context_, id, scheduled, receivers, work_);
    }
    dispatching_enter_ = id == EnterFrame;
    for (size_t i = 0; result == FVM_OK && i < receivers.size(); ++i)
    {
        FVM_NativeCallGuard::RootedRegion rooted(guard_);
        result = dispatch_native_event(*receivers[i].object, id, work_);
    }
    dispatching_enter_ = false;
    return result;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::apply_seeks(bool early)
{
    for (size_t i = 0; i < seeks_.size(); ++i)
    {
        FVM_Result result = work_.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object &clip = *seeks_[i].object;
        if (!attached_to_stage(&clip))
        {
            continue;
        }
        FVM_Object *data = 0;
        result = state(&clip, data);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope retained(context_, data);
        unsigned long frame = 0;
        const FVM_SceneRemovals removals = early_removals(clip, *data);
        recording_late_children_ = !early;
        replay_late_children_ = !early && parent(&clip) && pending_frame_hold(*data);
        result = fvm_movieclip_scene_apply_seek(clip, work_, guard_, removals, frame);
        if (result == FVM_OK && frame && early)
        {
            const Frame item = {&clip, data, frame};
            early_frames_[reinterpret_cast<size_t>(&clip)] = item;
            retained_.push_back(object(&clip));
            retained_.push_back(object(data));
        }
        else if (result == FVM_OK && frame)
        {
            schedule(clip, *data, frame);
            result = enter_late_children();
        }
        recording_late_children_ = replay_late_children_ = false;
        if (result != FVM_OK)
        {
            return result;
        }
    }
    seeks_.clear();
    return FVM_OK;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::construct_pending(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels)
{
    if (seeks_.empty())
    {
        return FVM_OK;
    }
    const size_t first = pending_.size();
    FVM_Result result = apply_seeks(false);
    if (result != FVM_OK || pending_.size() == first)
    {
        return result;
    }
    fvm_detail::vector<FVM_Value> nodes;
    FVM_ValueVectorRootScope nodes_root(context_, nodes);
    result = capture_display_subtree(root, nodes, work_);
    for (size_t i = 0; result == FVM_OK && i < levels.size(); ++i)
    {
        result = capture_display_subtree(*levels[i], nodes, work_);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    typedef fvm_detail::vector<Frame> Frames;
    fvm_detail::map<size_t, Frames> by_clip;
    for (size_t i = 0; i < pending_.size(); ++i)
    {
        result = work_.step();
        if (result != FVM_OK)
        {
            return result;
        }
        by_clip[reinterpret_cast<size_t>(pending_[i].clip)].push_back(pending_[i]);
    }
    Frames ordered;
    ordered.reserve(pending_.size());
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        const size_t key = reinterpret_cast<size_t>(nodes[i].object);
        fvm_detail::map<size_t, Frames>::iterator found = by_clip.find(key);
        if (found != by_clip.end())
        {
            for (size_t j = 0; j < found->second.size(); ++j)
            {
                ordered.push_back(found->second[j]);
            }
            by_clip.erase(key);
        }
    }
    for (size_t i = 0; i < pending_.size(); ++i)
    {
        const size_t key = reinterpret_cast<size_t>(pending_[i].clip);
        if (by_clip.find(key) != by_clip.end())
        {
            ordered.push_back(pending_[i]);
        }
    }
    pending_.swap(ordered);
    return FVM_OK;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::begin(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels)
{
    recording_seeks_ = true;
    FVM_Result result = event(root, levels, EnterFrame);
    recording_seeks_ = false;
    if (result == FVM_OK)
    {
        result = apply_seeks(true);
    }
    if (result == FVM_OK)
    {
        construction_.begin();
    }
    /* EN: Record constructor navigation during the main display projection too.
     * RU: Учитывать навигацию конструкторов и при основном построении сцены. */
    recording_seeks_ = result == FVM_OK;
    return result;
}


/* [GC:] EN/RU: See frame_phases.hpp. / См. frame_phases.hpp. */
FVM_Result FramePhases::run_scripts()
{
    while (next_script_ < pending_.size())
    {
        const Frame item = pending_[next_script_++];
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
            script_clip_ = item.clip;
            script_seek_ = 0;
            {
                FVM_NativeCallGuard::RootedRegion rooted(guard_);
                result = dispatch_frame_script(*item.clip, *item.data, item.frame, work_);
            }
            script_clip_ = 0;
            if (result == FVM_OK && script_seek_ && state(item.clip, state_now) == FVM_OK && state_now == item.data)
            {
                const FVM_Value address = number(script_seek_);
                recording_seeks_ = true;
                result = fvm_movieclip_frame_control(context_, item.clip, FVM_EXEC_GOTO_FRAME, &address, script_play_);
                recording_seeks_ = false;
            }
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
    recording_seeks_ = true;
    FVM_Result result;
    {
        FVM_NativeCallGuard::RootedRegion rooted(guard_);
        result = construction_.finish(root, levels);
    }
    if (result == FVM_OK)
    {
        result = construct_pending(root, levels);
    }
    dispatching_constructed_ = true;
    if (result == FVM_OK)
    {
        result = event(root, levels, FrameConstructed);
    }
    dispatching_constructed_ = false;
    recording_seeks_ = false;
    while (result == FVM_OK)
    {
        result = run_scripts();
        if (result != FVM_OK)
        {
            break;
        }
        if (seeks_.empty())
        {
            if (cleanup_.empty())
            {
                break;
            }
            pending_.swap(cleanup_);
            cleanup_.clear();
            next_script_ = 0;
            continue;
        }
        /* EN: Lifecycle callbacks during a late projection can request another seek.
         * RU: События при позднем построении могут запросить следующий переход. */
        recording_seeks_ = true;
        result = apply_seeks(false);
        recording_seeks_ = false;
    }
    return result == FVM_OK ? event(root, levels, ExitFrame) : result;
}
}
