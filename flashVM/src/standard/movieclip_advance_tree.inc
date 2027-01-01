/* Copyright (c) 2027 bhgv
 * EN: Advance the timeline and visit attached child timelines.
 * RU: Продвигать временную шкалу и обходить шкалы дочерних клипов.
 */


/* [GC:] EN: Project and enter one timeline frame. The caller retains o, data and
 * frames. Use the shared work budget and lift root_guard for rooted constructors.
 * Honor already applied removals and return the entered AS3 frame through
 * avm2_frame, or zero when none ran.
 * RU: Построить и запустить один кадр. Вызывающий удерживает o, data и frames.
 * Использовать общий бюджет и приостановить root_guard в удерживаемых конструкторах.
 * Учесть уже выполненные удаления и записать номер кадра AS3 в avm2_frame либо ноль. */
FVM_Result advance_frame(FVM_Context *c, FVM_Object *o, FVM_Object *data, FVM_Object *frames,
                         FVM_ExecutionWorkScope &work, FVM_NativeCallGuard *root_guard,
                         const FVM_SceneRemovals &removals, unsigned long &avm2_frame,
                         const unsigned long *selected = 0)
{
    unsigned long current = 0, total = 0;
    FVM_Result r = integer_field(data, "frame", FVM_MOVIECLIP_MAX_FRAMES, current);
    if (r != FVM_OK)
    {
        return r;
    }
    r = integer_field(data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (r != FVM_OK || !total || current < 1 || current > total)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *domain = c->avm2_domains ? fvm_avm2_timeline_domain(data) : 0;
    FVM_AVM2Movie *movie = domain ? fvm_avm2_domain_plan(domain) : 0;
    if (movie && movie->fault != FVM_OK)
    {
        return movie->fault;
    }
    r = run_initializers(c, data, work);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value entered, playing;


    /* Computation / Вычисление и обновление состояния. */
    field(data, "entered", entered);
    field(data, "playing", playing);
    const bool continuing = removals.count && current < total && removals.frame == current + 1;
    const bool advances = selected ? *selected != 0 : (playing.number && total > 1) || continuing;
    const bool entered_this_tick = !entered.number || advances;
    if (entered_this_tick)
    {
        const unsigned long target = entered.number ? (selected ? *selected : (current == total ? 1 : current + 1)) : current;
        const fvm_avm2::FrameConstruction *construction = movie ? fvm_avm2::FramePhases::construction(*c) : 0;
        const bool projected = construction && construction->prepared(*o, target);
        fvm_avm2::TimelineEvents events(movie && !projected ? o : 0, work);
        r = events.before_frame(entered.number != 0);
        if (r != FVM_OK)
        {
            return r;
        }
        if (entered.number)
        {
            current = target;
            data->properties.set("frame", number(current));
        }
        bool loop = entered.number && current == 1;
        if (!projected && (entered.number || !movie || !fvm_avm2_scene_prepared(data, current)))
        {
            const size_t consumed = removals.frame == current ? removals.count : 0;
            r = fvm_movieclip_scene_run(c, o, current, loop, consumed);
        }
        if (r == FVM_OK)
        {
            r = events.after_projection();
        }
        if (r != FVM_OK)
        {
            return r;
        }
        data->properties.set("entered", number(1));
        r = fvm_movieclip_sound_run(c, o, frames, current);
        if (r == FVM_OK)
        {
            r = fvm_movieclip_stream_run(c, o, frames, current);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (movie && root_guard)
        {
            FVM_NativeCallGuard::RootedRegion rooted(*root_guard);
            r = fvm_avm2_enter_frame(c, o, domain, current, work);
            if (r == FVM_OK)
            {
                r = events.deliver();
            }
        }
        else if (movie)
        {
            r = fvm_avm2_enter_frame(c, o, domain, current, work);
            if (r == FVM_OK)
            {
                r = events.deliver();
            }
        }
        if (r != FVM_OK)
        {
            return r;
        }
        Slots::iterator entry = frames->indexed.find(current);
        if (entry != frames->indexed.end())
        { /* [GC:] Capture immutable code values before the first block can replace its frame. */
            fvm_detail::vector<FVM_Value> blocks;
            bool segmented = false;
            r = snapshot_frame_blocks(
                c, entry->second.type == FVM_VALUE_OBJECT ? entry->second.object : 0, blocks, segmented, work);
            if (r != FVM_OK)
            {
                return r;
            }
            for (size_t index = 0; index < blocks.size(); ++index)
            { /* Keep native single-code tick accounting unchanged; segmented frames charge entry. */
                if (segmented)
                {
                    r = work.step();
                    if (r != FVM_OK)
                    {
                        return r;
                    }
                }
                r = execute_frame_block(c, o, blocks[index]);
                if (r != FVM_OK)
                {
                    return r;
                }
            }
        }
    }
    avm2_frame = movie && entered_this_tick ? current : 0;
    return FVM_OK;
}


/* [GC:] EN: Advance clip o at depth under work and queue its AVM2 frame script.
 * root_guard identifies the traversal barrier lifted during rooted constructors.
 * RU: Продвинуть o на глубине depth с бюджетом work и отложить кадровый скрипт AVM2.
 * root_guard указывает барьер обхода, приостанавливаемый в удерживаемых конструкторах. */
FVM_Result advance(FVM_Context *c, FVM_Object *o, unsigned int depth, FVM_ExecutionWorkScope &work,
                   FVM_NativeCallGuard *root_guard, fvm_avm2::FramePhases &phases)
{
    FVM_Result charged = work.step();
    if (charged != FVM_OK)
    {
        return charged;
    }
    FVM_Object *checked = 0;
    if (!o || o->owner != c || state(o, checked) != FVM_OK || checked->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (static_art(o))
    {
        return fvm_textfield_pull(c, fvm_movieclip_text_field(o));
    }
    if (depth > FVM_MOVIECLIP_ADVANCE_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *frames = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "frames", frames);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    if (!frames || frames->owner != c || !children || children->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] A descendant may reach an AVM2 safe point after a callback replaces this content. */
    FVM_Context *root_context = root_guard ? c : 0;
    FVM_ObjectRootScope clip_root(root_context, o), data_root(root_context, data);
    FVM_ObjectRootScope frames_root(root_context, frames), children_root(root_context, children);
    unsigned long current = phases.early_frame(*o, *data);
    if (!current && !phases.frame_held(*o, *data))
    {
        const FVM_SceneRemovals removals = phases.early_removals(*o, *data);
        unsigned long selected = 0;
        const bool planned = phases.selected_frame(*o, *data, selected);
        r = advance_frame(c, o, data, frames, work, root_guard, removals, current, planned ? &selected : 0);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (current)
    {
        phases.schedule(*o, *data, current);
    }
    /* Retained onClipEvent(enterFrame) bytecode precedes the optional named handler.
     * No table means no additional work, preserving native-only tick accounting. */
    r = dispatch_clip_actions(c, o, FVM_CLIP_EVENT_ENTER_FRAME, 0, work);
    if (r != FVM_OK)
    {
        return r;
    }
    /* Resolve once through the method dispatcher, retaining the defining owner for super.
     * Missing/noncallable handlers are ignored without global fallback. */
    r = work.step();
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_object_call_optional(c, o, "onEnterFrame");
    if (r != FVM_OK)
    {
        return r;
    }
    /* Charge before allocating a snapshot; callbacks have already committed the parent tick. */
    if (children->owner != c || children->indexed.size() > FVM_MOVIECLIP_ADVANCE_MAX_CHILDREN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        r = work.step();
        if (r != FVM_OK)
        {
            return r;
        }
    }
    Slots snapshot = children->indexed;
    fvm_detail::vector<unsigned long> order;
    fvm_detail::vector<FVM_Value> retained_children;
    if (root_guard)
    {
        retained_children.reserve(snapshot.size());
    }
    fvm_detail::map<size_t, bool> seen;
    /* Validate the complete local snapshot before the first child callback, without script lookup. */
    for (Slots::const_iterator i = snapshot.begin(); i != snapshot.end(); ++i)
    {
        FVM_Object *child = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
        FVM_Object *child_data = 0;
        if (!child || child == o || child->owner != c || state(child, child_data) != FVM_OK || child_data->owner != c ||
            seen.find(reinterpret_cast<size_t>(child)) != seen.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        seen[reinterpret_cast<size_t>(child)] = true;
        order.push_back(i->first);
        if (root_guard)
        {
            retained_children.push_back(i->second);
        }
    }
    r = fvm_depth_order::sort(order, work);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Keep captured siblings valid while any descendant runs AVM2. */
    FVM_ValueVectorRootScope sibling_roots(root_context, retained_children);
    for (size_t i = 0; i < order.size(); ++i)
    {
        FVM_Object *child = snapshot.find(order[i])->second.object;
        if (parent(child) != o)
        {
            continue;
        }
        /* A parent may remove itself; physical child links alone do not reveal that detachment. */
        r = work.step();
        if (r != FVM_OK)
        {
            return r;
        }
        bool removed = false;
        r = fvm_movieclip_scene_removed(c, child, &removed);
        if (r != FVM_OK)
        {
            return r;
        }
        if (removed)
        {
            continue;
        }
        r = advance(c, child, depth + 1, work, root_guard, phases);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return fvm_movie_loader_init_frame(c, o, data);
}
