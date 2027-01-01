/* Copyright (c) 2027 bhgv
 * [GC:] EN: Snapshot live siblings and pick the frontmost eligible target.
 * RU: Собрать снимок потомков и выбрать верхнюю доступную цель указателя.
 */


/* [GC:] EN: Reject a subtree only on a definite miss. Read the current
 * transform so moving or scaling a pane does not invalidate its local rectangle.
 * RU: Пропустить поддерево лишь при гарантированном промахе. Читать текущее
 * преобразование, чтобы перенос или масштаб окна сохранял локальные границы. */
bool outside_pointer_bounds(FVM_Object &clip, FVM_Object &data, double x, double y)
{
    const Properties::const_iterator bounds = data.properties.find(PointerBounds);
    if (bounds == data.properties.end())
    {
        return false;
    }
    const Slots &edges = bounds->second.object->indexed;
    if (target_local(clip, x, y) != FVM_OK)
    {
        return false;
    }
    return x < edges.find(0)->second.number || y < edges.find(1)->second.number ||
           x > edges.find(2)->second.number || y > edges.find(3)->second.number;
}


/* [GC:] EN: Snapshot child identities in painter order while the caller's guard keeps
 * the managed graph alive. Capture whether this parent has a ClipDepth mask.
 * RU: Снять снимок потомков в порядке рисования под барьером, удерживающим граф.
 * Отметить наличие у родителя маски ClipDepth. */
FVM_Result pointer_children(FVM_Object &table, FVM_ExecutionWorkScope &work,
                            fvm_detail::vector<FVM_Object *> &snapshot, bool &masks)
{
    fvm_scene_order::Order order;
    FVM_Result result = fvm_scene_order::read(table, order, work);
    if (result != FVM_OK)
    {
        return result;
    }
    const Slots &entries = table.indexed;
    snapshot.reserve(order.size());
    for (size_t i = 0; i < order.size(); ++i)
    {
        const Slots::const_iterator entry = entries.find(order[i]);
        if (entry == entries.end() || entry->second.type != FVM_VALUE_OBJECT || !entry->second.object)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *data = 0;
        result = state(entry->second.object, data);
        if (result != FVM_OK)
        {
            return result;
        }
        masks = masks || data->properties.get_bytes("clip_depth", sizeof("clip_depth") - 1);
        snapshot.push_back(entry->second.object);
    }
    return FVM_OK;
}


/* [GC:] EN: Search painter order front to back. fallback receives noninteractive art.
 * When targets is false, all matching art goes to fallback. Work and level bound traversal.
 * RU: Искать от передних объектов к задним. fallback получает неинтерактивную графику.
 * При targets=false вся найденная графика относится к fallback. Work и level ограничивают обход. */
FVM_Result pick(FVM_Object &clip, FVM_Object *fallback, double x, double y, bool targets, bool sibling_masks,
                unsigned int level, FVM_ExecutionWorkScope &work, FVM_Object *&out, FVM_Object *excluded = 0)
{
    if (&clip == excluded)
    {
        return FVM_OK;
    }
    if (level > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = work.step();
    FVM_Object *data = 0;
    FVM_Object *children = 0;
    if (result != FVM_OK || state(&clip, data) != FVM_OK || private_object(data, "children", children) != FVM_OK)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    if (data->properties.find("clip_depth") != data->properties.end() || outside_pointer_bounds(clip, *data, x, y))
    {
        return FVM_OK;
    }
    FVM_Value visibility;
    result = fvm_movieclip_get_action_property(clip.owner, &clip, FVM_AVM1_PROPERTY_VISIBLE, &visibility);
    if (result != FVM_OK || !visibility.boolean)
    {
        return result;
    }
    bool visible = false;
    result = sibling_masks ? fvm_movieclip_point_in_masks(clip.owner, &clip, x, y, visible, true) :
        fvm_movieclip_script_mask_hit(clip.owner, &clip, x, y, visible, true);
    if (!sibling_masks && result == FVM_OK && visible)
    {
        /* EN: Admit children through the parent's projected viewport even
         * when no timeline sibling mask is present.
         * RU: Допускать потомков через проекцию viewport предка даже
         * при отсутствии соседней маски шкалы кадров. */
        result = fvm_movieclip_viewport_hit(clip.owner, &clip, data, x, y, visible, true);
    }
    if (result != FVM_OK || !visible)
    {
        return result;
    }
    if (targets && display_matches(&clip, InteractiveObjectType))
    {
        const Properties::const_iterator enabled = clip.properties.find("enabled");
        const bool disabled_button = fvm_movieclip_is_as3_button(&clip) && enabled != clip.properties.end() &&
            enabled->second.type == FVM_VALUE_BOOLEAN && !enabled->second.boolean;
        if (disabled_button)
        {
            return FVM_OK;
        }
        fallback = input_enabled(&clip, MouseEnabled) ? &clip : 0;
        targets = input_enabled(&clip, MouseChildren);
    }
    if (!children->indexed.empty() && !fvm_movieclip_is_button(&clip))
    {
        double child_x = x, child_y = y;
        result = fvm_movieclip_grid_point(clip.owner, &clip, child_x, child_y, true);
        fvm_detail::vector<FVM_Object *> entries;
        bool masks = false;
        LayerBorrow borrow(*children);
        PointerLayer *layer = borrow.layer;
        fvm_pointer::Ranks ranks;
        if (result == FVM_OK && layer)
        {
            result = layer->prepare(clip, *children, work);
            masks = layer->masks;
            if (result == FVM_OK && !excluded)
            {
                layer->tree.query(child_x, child_y, ranks);
            }
        }
        else if (result == FVM_OK)
        {
            result = pointer_children(*children, work, entries, masks);
        }
        size_t cursor = layer ? layer->keys.size() : entries.size();
        size_t unknown = layer ? layer->unknown.size() : 0;
        while (result == FVM_OK && !out && cursor)
        {
            /* EN: Merge two ascending lists from their high ends. After a
             * reentrant edit, test every remaining survivor of the snapshot.
             * RU: Объединять два возрастающих списка с конца. После вложенной
             * правки проверять всех оставшихся живых участников снимка. */
            const bool indexed = layer && !excluded && layer->valid && layer->pending.empty();
            const size_t exact = unknown ? layer->unknown[unknown - 1] + 1 : 0;
            const size_t bounded = ranks.empty() ? 0 : ranks.back() + 1;
            const size_t next = indexed ? std::max(exact, bounded) : cursor;
            if (next < cursor)
            {
                /* EN: A rejected bounded subtree used one pick step. Charge only
                 * nodes above the next candidate so early hits keep exact work.
                 * RU: Начислять шаг за отсеянное поддерево лишь до следующего
                 * кандидата, сохраняя точный бюджет при раннем попадании. */
                result = work.step(cursor - next);
                cursor = next;
                continue;
            }
            if (indexed && next == exact)
            {
                --unknown;
            }
            else if (indexed)
            {
                ranks.pop_back();
            }
            --cursor;
            FVM_Object *child = layer ? layer->child(*children, cursor) : entries[cursor];
            if (child && parent(child) == &clip)
            {
                result = pick(*child, fallback, child_x, child_y, targets, masks, level + 1, work, out, excluded);
            }
        }
    }
    if (result == FVM_OK && !out && fallback)
    {
        bool hit = false;
        FVM_Object *area = hit_area(clip);
        result = area ? fvm_movieclip_world_shape_hit(clip.owner, area, x, y, hit, true) : own_hit(clip, x, y, hit);
        if (result == FVM_OK && hit)
        {
            out = fallback;
        }
    }
    return result;
}
