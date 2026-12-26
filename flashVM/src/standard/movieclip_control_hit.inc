/* Copyright (c) 2026 bhgv
 * EN: Check depth masks, visibility and ancestor grids for authored controls.
 * RU: Проверка масок, видимости и сеток предков авторских элементов.
 */

/* [GC:] EN: Check ClipDepth masks in the current parent coordinate path.
 * RU: Проверить маски ClipDepth в текущей системе координат предков. */
FVM_Result fvm_movieclip_point_in_masks(FVM_Context *context, FVM_Object *clip, double x, double y, bool &inside, bool spatial)
{
    FVM_Result result = fvm_movieclip_script_mask_hit(context, clip, x, y, inside, spatial);
    if (result != FVM_OK || !inside)
    {
        return result;
    }
    inside = false;
    FVM_Object *data = 0;
    result = fvm_movieclip_scene_state(clip, &data);
    if (result != FVM_OK || data->properties.find("clip_depth") != data->properties.end())
    {
        return result;
    }
    bool visible = false;
    result = fvm_movieclip_viewport_hit(context, clip, data, x, y, visible, spatial);
    if (result != FVM_OK || !visible)
    {
        return result;
    }
    FVM_Object *container = parent(clip);
    if (!container)
    {
        inside = true;
        return FVM_OK;
    }
    long depth = 0;
    result = depth_field(data, depth);
    FVM_Object *children = 0;
    if (result == FVM_OK)
    {
        result = fvm_movieclip_scene_children(container, &children);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    /* [GC:] The input snapshot holds sibling identities through shape and visibility lookups. */
    const Slots siblings = children->indexed;
    for (Slots::const_iterator i = siblings.begin(); i != siblings.end(); ++i)
    {
        FVM_Object *mask = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
        FVM_Object *properties = 0;
        result = state(mask, properties);
        if (result != FVM_OK)
        {
            return result;
        }
        if (properties->properties.find("clip_depth") == properties->properties.end())
        {
            continue;
        }
        unsigned long end = 0;
        long start = 0;
        result = depth_field(properties, start);
        if (result == FVM_OK)
        {
            result = integer_field(properties, "clip_depth", FVM_MOVIECLIP_MAX_AUTHORED_DEPTH, end);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (depth <= start || depth > (long)end - FVM_MOVIECLIP_SWF_DEPTH_OFFSET)
        {
            continue;
        }
        bool show = false;
        result = flag(context, mask, "_visible", show);
        if (result != FVM_OK || !show)
        {
            return result;
        }
        bool hit = false;
        result = fvm_movieclip_world_shape_hit(context, mask, x, y, hit, spatial);
        if (result != FVM_OK || !hit)
        {
            return result;
        }
    }
    inside = true;
    return FVM_OK;
}


/* [GC:] EN/RU: See movieclip_control_input.hpp. / См. movieclip_control_input.hpp. */
FVM_Result fvm_movieclip_pointer_visible(FVM_Context *context, FVM_Object *clip, double &x, double &y, bool &visible)
{
    visible = false;
    bool removed = false;
    FVM_Result result = fvm_movieclip_scene_removed(context, clip, &removed);
    if (result != FVM_OK || removed)
    {
        return result;
    }
    fvm_detail::vector<FVM_Object *> ancestry;
    for (FVM_Object *node = clip; node; node = parent(node))
    {
        if (ancestry.size() >= FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
        {
            return FVM_INVALID_ARGUMENT;
        }
        ancestry.push_back(node);
    }
    for (size_t i = ancestry.size(); i; --i)
    {
        bool show = false;
        FVM_Object *node = ancestry[i - 1];
        result = flag(context, node, "_visible", show);
        if (result != FVM_OK || !show)
        {
            return result;
        }
        result = fvm_movieclip_point_in_masks(context, node, x, y, show);
        if (result != FVM_OK || !show)
        {
            return result;
        }
        if (i > 1)
        {
            result = fvm_movieclip_grid_point(context, node, x, y);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    visible = true;
    return FVM_OK;
}
