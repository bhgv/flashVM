/* Copyright (c) 2026 bhgv
 * EN: Traverse a retained child snapshot and record authored mask intervals.
 * RU: Обход снимка дочерних клипов с учётом диапазонов масок SWF.
 */


/* EN: See render's definition for the two drawing paths and projection.
 * RU: См. в render пути отрисовки и проекцию. */
FVM_Result render(FVM_Context *c, FVM_Object *o, FVM_RasterSurface *surface, const ColorAffine &parent_color,
    unsigned int depth, const FVM_Affine *drawing_base = 0, FVM_RasterSurface *coverage = 0,
    const FVM_Affine *viewport = 0, FVM_MoviePathSink sink = 0, void *sink_data = 0, FVM_MovieRaster *recording = 0,
    bool inside_grid = false, bool inside_mask = false, bool silhouette = false);


/* EN: Hold a silhouette and the last affected slot in its own parent.
 * RU: Хранить контур-маску и последний затрагиваемый слот её родителя. */
struct ClipMask
{
    unsigned long end;        /* Inclusive slot after translating the raw ClipDepth. */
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


/* [GC:] EN: Render copied identities in painter order. PlaceObject masks only
 * clip later siblings through their inclusive depth; the mask itself supplies
 * silhouette geometry. All borrowed object edges live under the caller's barrier.
 * RU: Нарисовать снимок клипов по глубине. Маска действует на следующих соседей
 * до последней глубины включительно. Сам клип даёт контур. Объекты защищены барьером. */
FVM_Result render_children(FVM_Context *c, FVM_Object *o, FVM_Object *data, FVM_Object *children,
    FVM_RasterSurface *surface, const ColorAffine &transform, unsigned int depth,
    const FVM_Affine *drawing_base, FVM_RasterSurface *coverage, const FVM_Affine *viewport,
    FVM_MoviePathSink sink, void *sink_data, FVM_MovieRaster *recording, bool silhouette)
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
    FVM_Result result = fvm_depth_order::sort(order, unmetered);
    if (result != FVM_OK)
    {
        return result;
    }

    MaskRecording temporary;
    fvm_detail::vector<ClipMask> masks;
    fvm_detail::vector<FVM_MovieRaster *> active;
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
        result = fvm_movieclip_scene_removed(c, child, &removed);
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
        if (!masks.empty() && slot > first_end)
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
            unsigned long end;
            result = integer_field(child_data, "clip_depth", FVM_MOVIECLIP_MAX_AUTHORED_DEPTH, end);
            if (result != FVM_OK || !end)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (coverage || sink)
            {
                return FVM_UNSUPPORTED;
            }
            unsigned long end_slot;
            result = slot_key(data, (long)end - FVM_MOVIECLIP_SWF_DEPTH_OFFSET, end_slot);
            if (result != FVM_OK)
            {
                return result;
            }
            if (end_slot <= slot)
            {
                continue;
            }
            if (!recording)
            {
                const FVM_RasterColor transparent = {0, 0, 0, 0};
                if (!surface->pixels || !surface->width || !surface->height ||
                    surface->stride / 4 < surface->width)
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
            ClipMask mask = {end_slot, 0};
            result = fvm_movie_raster_mask(recording, &mask.picture);
            if (result == FVM_OK)
            {
                result = render(c, child, surface, transform, depth + 1, drawing_base, 0, viewport, 0, 0, mask.picture);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            if (masks.empty() || end_slot < first_end)
            {
                first_end = end_slot;
            }
            masks.push_back(mask);
            group = 0;
            continue;
        }
        if (!masks.empty() && !group)
        {
            active.clear();
            for (size_t mask = 0; mask < masks.size(); ++mask)
            {
                active.push_back(masks[mask].picture);
            }
            result = fvm_movie_raster_masked(recording, active.begin(), active.size(), &group);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        result = render(c, child, surface, transform, depth + 1, drawing_base, coverage, viewport, sink, sink_data,
            group ? group : recording, false, false, silhouette);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return temporary.job ? fvm_movie_raster_composite(temporary.job, surface) : FVM_OK;
}
