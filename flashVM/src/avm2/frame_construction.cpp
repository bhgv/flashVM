/* Copyright (c) 2026 bhgv
 * [GC:] EN: Walk projected SWF 9 placements before deferred navigation and frame scripts.
 * RU: Обходить размещения SWF 9 перед отложенными переходами и скриптами кадров.
 */
#include "frame_construction.hpp"
#include "display_events.hpp"
#include "domain_resource.hpp"
#include "frame_phases.hpp"
#include "scene.hpp"
#include "timeline_events.hpp"
#include "timeline_fields.hpp"
#include "../core/execution_work_scope.hpp"
#include "../standard/movieclip_constants.h"
#include "../standard/movieclip_scene.hpp"
#include "../standard/movieclip_state.hpp"
#include "../swf/format_constants.h"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* [GC:] EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
FrameConstruction::FrameConstruction(FVM_Context *context, FVM_ExecutionWorkScope &work)
    : context_(context), work_(work), collecting_(false), roots_(context, retained_)
{
}


/* EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
void FrameConstruction::begin()
{
    collecting_ = context_ != 0;
}


/* EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
void FrameConstruction::pause()
{
    collecting_ = false;
}


/* [GC:] EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
FVM_Result FrameConstruction::preview(FVM_Object &clip, FVM_Object &data, FVM_Object &domain,
                                      unsigned long frame, size_t consumed, bool seek, size_t available,
                                      unsigned int depth)
{
    if (prepared(clip, frame))
    {
        return FVM_OK;
    }
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(&domain);
    if (!movie || !movie->registered_frame || data.properties.find("button_actions") != data.properties.end() ||
        data.properties.find("button_state_art") != data.properties.end() ||
        data.properties.find("button_probe") != data.properties.end() || !project(clip, domain, *movie->library))
    {
        return FVM_OK;
    }
    TimelineEvents events(&clip, work_);
    FVM_Result result = FVM_OK;
    if (seek)
    {
        FVM_Value navigation;
        result = field(&data, FVM_MOVIECLIP_NAVIGATION_KEY, navigation);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_detail::vector<FVM_Value> departing;
        FVM_ValueVectorRootScope retained(context_, departing);
        result = fvm_movieclip_scene_departing(clip, frame, work_, departing);
        for (size_t i = 0; result == FVM_OK && i < departing.size(); ++i)
        {
            FVM_Object &child = *departing[i].object;
            if (!pending(child))
            {
                result = remove_timeline_child(clip, child, work_, available, depth);
                FVM_Value current;
                if (!find(clip) || field(&data, FVM_MOVIECLIP_NAVIGATION_KEY, current) != FVM_OK ||
                    current.number != navigation.number)
                {
                    return result;
                }
            }
        }
    }
    if (result == FVM_OK)
    {
        result = events.before_frame(true);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_scene_run(context_, &clip, frame, frame == 1, consumed);
    }
    if (result == FVM_OK)
    {
        result = events.after_projection();
    }
    if (result == FVM_OK)
    {
        Projection &projection = projections_.find(reinterpret_cast<size_t>(&clip))->second;
        projection.preview_frame = frame;
        projection.seek = seek;
        result = events.deliver();
    }
    return result;
}


/* EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
bool FrameConstruction::prepared(FVM_Object &clip, unsigned long frame) const
{
    const Projection *projection = find(clip);
    unsigned long native_frame = 0;
    return projection && projection->preview_frame == frame &&
        integer_field(projection->data, "scene_frame", FVM_MOVIECLIP_MAX_FRAMES, native_frame) == FVM_OK &&
        native_frame == frame;
}


/* EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
bool FrameConstruction::pending(FVM_Object &child) const
{
    const fvm_detail::map<size_t, FVM_Object *>::const_iterator added = additions_.find(reinterpret_cast<size_t>(&child));
    return added != additions_.end() && parent(&child) == added->second;
}


/* [GC:] EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
bool FrameConstruction::project(FVM_Object &clip, FVM_Object &domain, FVM_Object &library)
{
    unsigned int version = 0;
    FVM_Object *data = 0;
    if (fvm_movieclip_library_version(context_, &library, &version) != FVM_OK ||
        version != FVM_SWF_VERSION_9 || state(&clip, data) != FVM_OK)
    {
        return false;
    }
    const Projection *prior = find(clip);
    if (!collecting_)
    {
        unsigned long frame;
        return prior && integer_field(data, "frame", FVM_MOVIECLIP_MAX_FRAMES, frame) == FVM_OK &&
            prepared(clip, frame);
    }
    if (prior)
    {
        return true;
    }
    Projection &projection = projections_[reinterpret_cast<size_t>(&clip)];
    projection = Projection();
    projection.data = data;
    projection.domain = &domain;
    retained_.push_back(object(&clip));
    retained_.push_back(object(data));
    retained_.push_back(object(&domain));
    return true;
}


/* [GC:] EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
bool FrameConstruction::defer(FVM_Object &clip, bool staged, const fvm_detail::vector<FVM_Value> &removed,
    const fvm_detail::vector<FVM_Value> &added, const fvm_detail::vector<FVM_Value> &ancestors)
{
    if (!collecting_)
    {
        return false;
    }
    Projections::iterator found = projections_.find(reinterpret_cast<size_t>(&clip));
    if (found == projections_.end())
    {
        return false;
    }
    Projection &projection = found->second;
    if (projection.removed.empty())
    {
        projection.staged = staged;
        projection.ancestors = ancestors;
    }
    for (size_t i = 0; i < removed.size(); ++i)
    {
        const size_t key = reinterpret_cast<size_t>(removed[i].object);
        if (additions_.erase(key) == 0)
        {
            projection.removed.push_back(removed[i]);
            retained_.push_back(removed[i]);
        }
    }
    for (size_t i = 0; i < ancestors.size(); ++i)
    {
        retained_.push_back(ancestors[i]);
    }
    for (size_t i = 0; i < added.size(); ++i)
    {
        additions_[reinterpret_cast<size_t>(added[i].object)] = &clip;
        retained_.push_back(added[i]);
    }
    return true;
}


/* [GC:] EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
const FrameConstruction::Projection *FrameConstruction::find(FVM_Object &clip) const
{
    const Projections::const_iterator found = projections_.find(reinterpret_cast<size_t>(&clip));
    FVM_Object *data = 0;
    if (found == projections_.end() || state(&clip, data) != FVM_OK || found->second.data != data ||
        found->second.domain != fvm_avm2_timeline_domain(data))
    {
        return 0;
    }
    return &found->second;
}


/* [GC:] EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
FVM_Result FrameConstruction::visit(FVM_Object &clip)
{
    const fvm_detail::map<size_t, FVM_Object *>::const_iterator addition =
        additions_.find(reinterpret_cast<size_t>(&clip));
    FVM_Result result = work_.step();
    if (result == FVM_OK && addition != additions_.end() && parent(&clip) == addition->second)
    {
        FVM_Object &container = *addition->second;
        const Projection *projection = find(container);
        if (projection)
        {
            result = finalize_frame_placement(container, &clip, *projection->domain, work_);
            if (result == FVM_OK)
            {
                if (projection->seek)
                {
                    FramePhases::hold_seek_placement(clip);
                }
                result = deliver_timeline_addition(container, clip, work_);
                additions_.erase(reinterpret_cast<size_t>(&clip));
                projection = result == FVM_OK ? find(container) : 0;
                if (projection && has_timeline_name(clip))
                {
                    result = finalize_frame_placement(container, 0, *projection->domain, work_);
                }
            }
        }
    }
    const Projection *projection = result == FVM_OK ? find(clip) : 0;
    if (projection)
    {
        result = finalize_frame_placement(clip, 0, *projection->domain, work_);
        if (result == FVM_OK)
        {
            result = deliver_timeline_removals(clip, projection->staged,
                projection->removed, projection->ancestors, work_);
        }
    }
    return result;
}


/* [GC:] EN/RU: See frame_construction.hpp. / См. frame_construction.hpp. */
FVM_Result FrameConstruction::finish(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels)
{
    collecting_ = false;
    if (projections_.empty())
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_Value> nodes;
    FVM_ValueVectorRootScope roots(context_, nodes);
    FVM_Result result = capture_display_subtree(root, nodes, work_);
    for (size_t i = 0; result == FVM_OK && i < levels.size(); ++i)
    {
        result = capture_display_subtree(*levels[i], nodes, work_);
    }
    for (size_t i = 0; result == FVM_OK && i < nodes.size(); ++i)
    {
        result = visit(*nodes[i].object);
    }
    return result;
}
}
