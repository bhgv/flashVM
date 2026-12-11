/* Copyright (c) 2026 bhgv
 * EN: Owner-thread entry point for a complete ordered host layer frame.
 * RU: Вход в потоке-владельце для полного кадра из упорядоченных слоёв хоста.
 */

/* EN/RU: See movie_layer_capture.hpp. / См. movie_layer_capture.hpp. */
FVM_Result fvm_movie_layers_capture(FVM_Context *context, FVM_Object *root, FVM_MovieLayerSink sink, void *userdata)
{
    if (!context || !root || root->owner != context || root->resource_kind != CLIP ||
        context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    fvm_detail::vector<FVM_Object *> levels;
    fvm_movieclip_levels::snapshot(context, root, levels);
    if (parent(root) || !levels.empty() || display_value(root) != root)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *data = 0, *children = 0, *paths = 0;
    if (state(root, data) != FVM_OK || !data || data->owner != context ||
        private_object(data, "children", children) != FVM_OK ||
        private_object(data, "paths", paths) != FVM_OK || !children || !paths ||
        children->owner != context || paths->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!paths->indexed.empty() || children->indexed.empty() || children->indexed.size() > FVM_HOST_LAYER_LIMIT)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result result = host_layer_isolation(context, root, data);
    if (result != FVM_OK)
    {
        return result;
    }
    double visible = 0;
    result = numeric(context, root, "_visible", visible);
    if (result != FVM_OK || !visible)
    {
        return result == FVM_OK ? FVM_UNSUPPORTED : result;
    }
    const ColorAffine identity;
    ColorAffine color;
    result = display_color(context, root, data, identity, color);
    if (result != FVM_OK)
    {
        return result;
    }
    /* [GC:] The native barrier protects child objects throughout this ordered snapshot. */
    const Slots descendants = children->indexed;
    fvm_detail::vector<unsigned long> order;
    fvm_detail::map<size_t, bool> seen;
    for (Slots::const_iterator item = descendants.begin(); item != descendants.end(); ++item)
    {
        FVM_Object *clip = item->second.type == FVM_VALUE_OBJECT ? item->second.object : 0;
        if (!clip || clip == root || clip->owner != context ||
            seen.find(reinterpret_cast<size_t>(clip)) != seen.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (clip->resource_kind != CLIP || parent(clip) != root || display_value(clip) != clip ||
            clip->properties.find(host_layer_width) == clip->properties.end() ||
            clip->properties.find(host_layer_height) == clip->properties.end())
        {
            return FVM_UNSUPPORTED;
        }
        seen[reinterpret_cast<size_t>(clip)] = true;
        order.push_back(item->first);
    }
    FVM_ExecutionWorkScope unmetered(context, false);
    result = fvm_scene_order::sort(*children, descendants, order, unmetered);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t budget = FVM_HOST_LAYERS_BYTES;
    const unsigned long limit = context->runtime->config.memory_limit_bytes;
    if (limit && limit / 4 < budget)
    {
        budget = limit / 4;
    }
    for (size_t i = 0; i < order.size(); ++i)
    {
        FVM_Object *clip = descendants.find(order[i])->second.object;
        bool removed = false;
        result = fvm_movieclip_scene_removed(context, clip, &removed);
        if (result != FVM_OK || removed || parent(clip) != root)
        {
            return result == FVM_OK ? FVM_UNSUPPORTED : result;
        }
        result = capture_host_layer(context, clip, color, budget, sink, userdata);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
