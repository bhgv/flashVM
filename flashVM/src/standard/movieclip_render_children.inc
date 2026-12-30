/* Copyright (c) 2026 bhgv
 * EN: Traverse a retained child snapshot and record authored mask intervals.
 * RU: Обход снимка дочерних клипов с учётом диапазонов масок SWF.
 */


/* [GC:] EN: Retained BitmapData.draw source and caller matrix. These
 * are borrowed for a single render call under its native barrier.
 * RU: Удерживаемый источник BitmapData.draw и матрица вызывающего.
 * Заимствуются для одного вывода под нативным барьером. */
struct SpatialDrawingBasis
{
    FVM_Object *root;  /* [GC:] EN: Drawing source. / RU: Источник. */
    FVM_Affine device; /* EN: Post-projection bitmap matrix. / RU: Матрица растра после проекции. */
};


/* EN: See render's definition for the two drawing paths and projection.
 * RU: См. в render пути отрисовки и проекцию. */
FVM_Result render(FVM_Context *c, FVM_Object *o, FVM_RasterSurface *surface, const ColorAffine &parent_color,
    unsigned int depth, const FVM_Affine *drawing_base = 0, FVM_RasterSurface *coverage = 0,
    const FVM_Affine *viewport = 0, FVM_MoviePathSink sink = 0, void *sink_data = 0, FVM_MovieRaster *recording = 0,
    bool inside_grid = false, bool inside_mask = false, bool silhouette = false,
    const SpatialDrawingBasis *basis = 0);


/* EN: Hold a silhouette and the last affected slot in its own parent.
 * RU: Хранить контур-маску и последний затрагиваемый слот её родителя. */
struct ClipMask
{
    unsigned long start;      /* Exclusive lower mask slot. */
    unsigned long end;        /* Inclusive slot after translating the raw ClipDepth. */
    unsigned long prefix_end; /* Largest end among this and earlier masks in a sorted capture. */
    FVM_MovieRaster *picture; /* Borrowed recording owned by the parent render job. */
};


/* EN: Release the recording used only by synchronous rendering after the last child.
 * RU: Освободить запись для синхронной отрисовки после последнего ребёнка. */
struct MaskRecording
{
    FVM_MovieRaster *job; /* Owned temporary job, or null for a supplied recording. */


    /* EN: Prepare an inactive recording. / RU: Подготовить пустую запись. */
    MaskRecording() : job(0)
    {
    }


    /* EN: Free a temporary job even after a capture error.
     * RU: Освободить временную запись и при ошибке сборки. */
    ~MaskRecording()
    {
        fvm_movie_raster_destroy(job);
    }
};


/* EN: Capture one authored silhouette and its native interval.
 * RU: Снять контур авторской маски и нативный диапазон её действия. */
FVM_Result capture_clip_mask(FVM_Context *context, FVM_Object *child, FVM_Object *data, FVM_Object *child_data,
    unsigned long slot, FVM_RasterSurface *surface, const ColorAffine &color, unsigned int depth,
    const FVM_Affine *drawing_base, const FVM_Affine *viewport, bool direct_geometry,
    MaskRecording &temporary, FVM_MovieRaster *&recording, ClipMask &mask, const SpatialDrawingBasis *basis)
{
    unsigned long end;
    FVM_Result result = integer_field(child_data, "clip_depth", FVM_MOVIECLIP_MAX_AUTHORED_DEPTH, end);
    if (result != FVM_OK || !end)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (direct_geometry)
    {
        return FVM_UNSUPPORTED;
    }
    unsigned long end_slot;
    result = slot_key(data, (long)end - FVM_MOVIECLIP_SWF_DEPTH_OFFSET, end_slot);
    if (result != FVM_OK || end_slot <= slot)
    {
        return result;
    }
    if (!recording)
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        if (!surface->pixels || !surface->width || !surface->height || surface->stride / 4 < surface->width)
        {
            return FVM_INVALID_ARGUMENT;
        }
        temporary.job = fvm_movie_raster_create(surface->width, surface->height, transparent);
        if (!temporary.job)
        {
            return FVM_OUT_OF_MEMORY;
        }
        recording = temporary.job;
    }
    mask.start = slot;
    mask.end = mask.prefix_end = end_slot;
    result = fvm_movie_raster_mask(recording, &mask.picture);
    if (result == FVM_OK)
    {
        result = render(context, child, surface, color, depth + 1, drawing_base, 0, viewport, 0, 0, mask.picture, false, false, false, basis);
    }
    return result;
}


/* [GC:] EN: Capture just the live mask slots before visiting a reordered sibling list.
 * RU: Снять нативные маски до обхода списка с изменённым порядком. */
FVM_Result prepare_visual_masks(FVM_Context *context, FVM_Object *parent_clip, FVM_Object *data,
    const Slots &descendants, FVM_RasterSurface *surface, const ColorAffine &color, unsigned int depth,
    const FVM_Affine *drawing_base, const FVM_Affine *viewport, bool direct_geometry,
    MaskRecording &temporary, FVM_MovieRaster *&recording, fvm_detail::vector<ClipMask> &masks,
    FVM_ExecutionWorkScope &work, const SpatialDrawingBasis *basis)
{
    fvm_scene_order::Order keys;
    for (Slots::const_iterator i = descendants.begin(); i != descendants.end(); ++i)
    {
        FVM_Object *child = i->second.object;
        FVM_Object *child_data = child->resource_result.object;
        if (parent(child) == parent_clip && child_data->properties.find("clip_depth") != child_data->properties.end())
        {
            keys.push_back(i->first);
        }
    }
    FVM_Result result = fvm_depth_order::sort(keys, work);
    for (size_t i = 0; result == FVM_OK && i < keys.size(); ++i)
    {
        FVM_Object *child = descendants.find(keys[i])->second.object;
        bool removed = false;
        result = fvm_movieclip_scene_removed_until(context, child, basis ? basis->root : 0, &removed);
        if (result != FVM_OK || removed)
        {
            continue;
        }
        ClipMask mask = {0, 0, 0, 0};
        result = capture_clip_mask(context, child, data, child->resource_result.object, keys[i], surface, color,
            depth, drawing_base, viewport, direct_geometry, temporary, recording, mask, basis);
        if (result == FVM_OK && mask.picture)
        {
            if (!masks.empty() && masks.back().prefix_end > mask.end)
            {
                mask.prefix_end = masks.back().prefix_end;
            }
            masks.push_back(mask);
        }
    }
    return result;
}


/* EN: Find masks covering slot and report changes to the composition group.
 * RU: Найти маски для слота и сообщить об изменении группы композиции. */
bool select_visual_masks(const fvm_detail::vector<ClipMask> &masks, unsigned long slot,
    fvm_detail::vector<FVM_MovieRaster *> &active, fvm_detail::vector<FVM_MovieRaster *> &wanted)
{
    size_t first = 0, end = masks.size();
    while (first < end)
    {
        const size_t middle = first + (end - first) / 2;
        if (masks[middle].prefix_end < slot)
        {
            first = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    wanted.clear();
    for (size_t i = first; i < masks.size() && masks[i].start < slot; ++i)
    {
        if (slot <= masks[i].end)
        {
            wanted.push_back(masks[i].picture);
        }
    }
    bool changed = wanted.size() != active.size();
    for (size_t i = 0; !changed && i < wanted.size(); ++i)
    {
        changed = wanted[i] != active[i];
    }
    if (changed)
    {
        active.swap(wanted);
    }
    return changed;
}


/* [GC:] EN: Render copied identities in painter order. PlaceObject masks only
 * clip later siblings through their inclusive depth; the mask itself supplies
 * silhouette geometry. All borrowed object edges live under the caller's barrier.
 * RU: Нарисовать снимок клипов по глубине. Маска действует на следующих соседей
 * до последней глубины включительно. Сам клип даёт контур. Объекты защищены барьером. */
FVM_Result render_children(FVM_Context *c, FVM_Object *o, FVM_Object *data, FVM_Object *children,
    FVM_RasterSurface *surface, const ColorAffine &transform, unsigned int depth,
    const FVM_Affine *drawing_base, FVM_RasterSurface *coverage, const FVM_Affine *viewport,
    FVM_MoviePathSink sink, void *sink_data, FVM_MovieRaster *recording, bool silhouette, const SpatialDrawingBasis *basis)
{
    if (!children || children->owner != c || children->indexed.size() > FVM_MOVIECLIP_RENDER_MAX_CHILDREN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Slots descendants = children->indexed;
    fvm_detail::vector<unsigned long> order;
    fvm_detail::map<size_t, bool> seen;
    for (Slots::const_iterator i = descendants.begin(); i != descendants.end(); ++i)
    {
        FVM_Object *child = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
        FVM_Object *child_data = 0;
        if (!child || child == o || child->owner != c || state(child, child_data) != FVM_OK || !child_data ||
            child_data->owner != c || seen.find(reinterpret_cast<size_t>(child)) != seen.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        seen[reinterpret_cast<size_t>(child)] = true;
        order.push_back(i->first);
    }

    /* Preserve capture order without entering the instruction meter. */
    FVM_ExecutionWorkScope unmetered(c, false);
    bool reordered = false;
    FVM_Result result = fvm_scene_order::sort(*children, descendants, order, unmetered, &reordered);
    if (result != FVM_OK)
    {
        return result;
    }

    MaskRecording temporary;
    fvm_detail::vector<ClipMask> masks;
    fvm_detail::vector<FVM_MovieRaster *> active, wanted;
    if (reordered)
    {
        result = prepare_visual_masks(c, o, data, descendants, surface, transform, depth, drawing_base, viewport,
            coverage || sink, temporary, recording, masks, unmetered, basis);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_MovieRaster *group = 0;
    unsigned long first_end = 0;
    for (size_t index = 0; index < order.size(); ++index)
    {
        const unsigned long slot = order[index];
        FVM_Object *child = descendants.find(slot)->second.object;
        if (parent(child) != o)
        {
            continue;
        }
        bool removed = false;
        result = fvm_movieclip_scene_removed_until(c, child, basis ? basis->root : 0, &removed);
        if (result != FVM_OK)
        {
            return result;
        }
        if (removed)
        {
            continue;
        }

        /* Remove expired intervals, including crossing spans. Only start a
         * new isolated group when the set of silhouettes actually changes. */
        if (!reordered && !masks.empty() && slot > first_end)
        {
            size_t used = 0;
            first_end = 0;
            for (size_t mask = 0; mask < masks.size(); ++mask)
            {
                if (slot <= masks[mask].end)
                {
                    if (!used || masks[mask].end < first_end)
                    {
                        first_end = masks[mask].end;
                    }
                    masks[used++] = masks[mask];
                }
            }
            masks.resize(used);
            group = 0;
        }
        FVM_Object *child_data = 0;
        result = state(child, child_data);
        if (result != FVM_OK)
        {
            return result;
        }
        if (child_data->properties.find("clip_depth") != child_data->properties.end())
        {
            fvm_preview_layers_discard(c->preview_layers);
            if (reordered)
            {
                continue;
            }
            ClipMask mask = {0, 0, 0, 0};
            result = capture_clip_mask(c, child, data, child_data, slot, surface, transform, depth, drawing_base,
                viewport, coverage || sink, temporary, recording, mask, basis);
            if (result != FVM_OK)
            {
                return result;
            }
            if (!mask.picture)
            {
                continue;
            }
            if (masks.empty() || mask.end < first_end)
            {
                first_end = mask.end;
            }
            masks.push_back(mask);
            group = 0;
            continue;
        }
        if (reordered && !masks.empty() && select_visual_masks(masks, slot, active, wanted))
        {
            group = 0;
        }
        if (!reordered && !group)
        {
            active.clear();
            for (size_t mask = 0; mask < masks.size(); ++mask)
            {
                active.push_back(masks[mask].picture);
            }
        }
        if (!group && !active.empty())
        {
            result = fvm_movie_raster_masked(recording, active.begin(), active.size(), &group);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        result = render(c, child, surface, transform, depth + 1, drawing_base, coverage, viewport, sink, sink_data,
            group ? group : recording, false, false, silhouette, basis);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return temporary.job ? fvm_movieclip_composite_owner(c, temporary.job, surface) : FVM_OK;
}
