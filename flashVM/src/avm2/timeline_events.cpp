/* Copyright (c) 2026 bhgv
 * [GC:] EN: Generate display notifications for actual native timeline identity changes.
 * RU: Выдавать события списка отображения при фактической смене объектов на шкале.
 */
#include "timeline_events.hpp"
#include "domain_resource.hpp"
#include "frame_phases.hpp"
#include "input_events.hpp"
#include "input_target.hpp"
#include "stage.hpp"
#include "timeline_fields.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_scene.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
const fvm_detail::string DepartingParent("__avm2_departing_parent"); /* Script-visible ancestor during removal. */


/* [GC:] EN: Preserve the parent seen by AS3 properties after native detachment.
 * RU: Сохранить родителя для свойств AS3 после нативного отсоединения. */
class DepartingLink
{
    FVM_Object &data_; /* Child state, rooted by the caller. */
    FVM_Value previous_; /* Prior observable parent, or undefined outside nested delivery. */
    FVM_ObjectRootScope retained_; /* Keep the prior parent live after replacing the marker. */

    DepartingLink(const DepartingLink &);
    DepartingLink &operator=(const DepartingLink &);

  public:


    /* [GC:] EN: Publish clip on the rooted child state, keeping any older marker live.
     * RU: Записать clip в удерживаемое состояние потомка и удержать предыдущую связь. */
    DepartingLink(FVM_Object &data, FVM_Object &clip)
        : data_(data), previous_(load(data)), retained_(data.owner, previous_.type == FVM_VALUE_OBJECT ? previous_.object : 0)
    {
        data_.properties[DepartingParent] = object(&clip);
    }


    /* EN: Restore the older marker or erase this scope's temporary link without allocation.
     * RU: Восстановить прежнюю связь или удалить временную без выделения памяти. */
    ~DepartingLink()
    {
        const Properties::iterator current = data_.properties.find(DepartingParent);
        if (current != data_.properties.end() && previous_.type == FVM_VALUE_OBJECT)
        {
            current->second = previous_;
        }
        else if (current != data_.properties.end())
        {
            data_.properties.erase(DepartingParent);
        }
    }


    /* EN: Read the current marker value. RU: Прочитать текущую временную связь. */
    static FVM_Value load(FVM_Object &data)
    {
        const Properties::const_iterator current = data.properties.find(DepartingParent);
        if (current != data.properties.end())
        {
            return current->second;
        }
        FVM_Value previous;
        fvm_value_undefined(&previous);
        return previous;
    }
};
}


/* EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Object *observable_display_parent(FVM_Object *child)
{
    FVM_Object *attached = parent(child), *data = 0;
    if (!attached && state(child, data) == FVM_OK)
    {
        const FVM_Value link = DepartingLink::load(*data);
        if (link.type == FVM_VALUE_OBJECT)
        {
            attached = link.object;
        }
    }
    return attached;
}


/* [GC:] EN/RU: See timeline_events.hpp. / См. timeline_events.hpp. */
TimelineEvents::TimelineEvents(FVM_Object *clip, FVM_ExecutionWorkScope &work)
    : clip_(clip), work_(work), staged_(false),
      removed_roots_(clip ? clip->owner : 0, removed_), added_roots_(clip ? clip->owner : 0, added_),
      ancestor_roots_(clip ? clip->owner : 0, ancestors_)
{
}


/* EN/RU: See timeline_events.hpp. / См. timeline_events.hpp. */
FVM_Result TimelineEvents::before_frame(bool entered)
{
    if (!clip_ || !entered)
    {
        return FVM_OK;
    }
    staged_ = attached_to_stage(clip_);
    FVM_Object *children = 0;
    const FVM_Result result = fvm_movieclip_scene_children(clip_, &children);
    if (result == FVM_OK)
    {
        previous_ = children->indexed;
    }
    return result;
}


/* [GC:] EN/RU: See timeline_events.hpp. / См. timeline_events.hpp. */
FVM_Result TimelineEvents::after_projection()
{
    if (!clip_)
    {
        return FVM_OK;
    }
    FVM_Object *children = 0;
    FVM_Result result = fvm_movieclip_scene_children(clip_, &children);
    if (result != FVM_OK)
    {
        return result;
    }
    for (Slots::const_iterator i = previous_.begin(); i != previous_.end(); ++i)
    {
        result = work_.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (i->second.type == FVM_VALUE_OBJECT && parent(i->second.object) != clip_)
        {
            removed_.push_back(i->second);
        }
    }
    if (!removed_.empty())
    {
        ancestors_.push_back(object(clip_));
        result = capture_event_path(*clip_, ancestors_, work_);
    }
    for (Slots::const_iterator i = children->indexed.begin(); result == FVM_OK && i != children->indexed.end(); ++i)
    {
        result = work_.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const Slots::const_iterator old = previous_.find(i->first);
        FVM_Object *data = 0;
        if ((old == previous_.end() || old->second.object != i->second.object) &&
            i->second.type == FVM_VALUE_OBJECT && state(i->second.object, data) == FVM_OK &&
            data->properties.find("scene_token") != data->properties.end())
        {
            added_.push_back(i->second);
        }
    }
    return result;
}


/* [GC:] EN/RU: See timeline_events.hpp. / См. timeline_events.hpp. */
FVM_Result deliver_timeline_removals(FVM_Object &clip, bool staged, const fvm_detail::vector<FVM_Value> &removed,
    const fvm_detail::vector<FVM_Value> &ancestors, FVM_ExecutionWorkScope &work)
{
    if (staged && !removed.empty())
    {
        discard_detached_pointer(clip.owner);
    }
    DisplayEvents events(work);
    FVM_Result result = FVM_OK;
    for (size_t i = 0; result == FVM_OK && i < removed.size(); ++i)
    {
        FVM_Object &child = *removed[i].object;
        result = events.projected_remove(child, ancestors, staged && !attached_to_stage(&child));
    }
    return result;
}


/* [GC:] EN/RU: See timeline_events.hpp. / См. timeline_events.hpp. */
FVM_Result deliver_timeline_addition(FVM_Object &clip, FVM_Object &child, FVM_ExecutionWorkScope &work)
{
    if (parent(&child) != &clip)
    {
        return FVM_OK;
    }
    DisplayEvents events(work);
    return events.after_add(child, attached_to_stage(&child), false);
}


/* [GC:] EN/RU: See timeline_events.hpp. / См. timeline_events.hpp. */
FVM_Result remove_timeline_child(FVM_Object &clip, FVM_Object &child, FVM_ExecutionWorkScope &work,
                                size_t available, unsigned int depth)
{
    if (parent(&child) != &clip)
    {
        return FVM_OK;
    }
    FVM_Object *data = 0, *child_data = 0;
    FVM_Result result = state(&clip, data);
    if (result == FVM_OK)
    {
        result = state(&child, child_data);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *domain = fvm_avm2_timeline_domain(data);
    FVM_ObjectRootScope retained(child.owner, &child), retained_domain(child.owner, domain),
        retained_data(child.owner, child_data);
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope retained_path(child.owner, path);
    result = capture_event_path(child, path, work);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool staged = attached_to_stage(&child);
    DepartingLink visible_parent(*child_data, clip);
    result = fvm_movieclip_scene_remove(child.owner, &child);
    if (result != FVM_OK)
    {
        return result;
    }
    if (staged)
    {
        discard_detached_pointer(child.owner);
    }
    DisplayEvents events(work, available, depth);
    result = events.projected_remove(child, path, staged);
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
    if (parent(&child) != &clip && movie)
    {
        clear_timeline_field(clip, child, *movie);
    }
    return result;
}


/* [GC:] EN/RU: See timeline_events.hpp. / См. timeline_events.hpp. */
FVM_Result TimelineEvents::deliver()
{
    if (!clip_)
    {
        return FVM_OK;
    }
    FrameConstruction *construction = FramePhases::construction(*clip_->owner);
    if (construction && construction->defer(*clip_, staged_, removed_, added_, ancestors_))
    {
        return FVM_OK;
    }
    FVM_Result result = deliver_timeline_removals(*clip_, staged_, removed_, ancestors_, work_);
    for (size_t i = 0; result == FVM_OK && i < added_.size(); ++i)
    {
        result = deliver_timeline_addition(*clip_, *added_[i].object, work_);
    }
    return result;
}
}
