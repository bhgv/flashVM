/* Copyright (c) 2027 bhgv
 * EN: Duplicate and remove siblings and change their depths.
 * RU: Копировать и удалять соседние клипы, изменять глубину.
 */


/* Duplicate a sibling at frame 1 with copied display/drawing state and fresh dynamic properties. */
FVM_Result duplicate_instance(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (n < FVM_MOVIECLIP_DUPLICATE_REQUIRED_ARGUMENTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    if (c->avm2_domains && fvm_avm2_timeline_domain(data))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *p = parent(o);
    if (!p)
    {
        return FVM_OK;
    }
    FVM_Value name;
    r = clip_name(c, a + FVM_MOVIECLIP_DUPLICATE_NAME_INDEX, name);
    if (r != FVM_OK)
    {
        return r;
    }
    double depth = 0;
    r = args(c, n, a, FVM_MOVIECLIP_DUPLICATE_DEPTH_INDEX, 0, depth);
    if (r != FVM_OK)
    {
        return r;
    }
    if (depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH || depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long total = 0;
    FVM_Object *frames = 0;
    r = integer_field(data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (r == FVM_OK)
    {
        r = private_object(data, "frames", frames);
    }
    if (r != FVM_OK || !total)
    {
        return FVM_INVALID_ARGUMENT;
    }

    FVM_Object *proto = o->prototype, *constructor = 0, *library = 0;
    FVM_Value linkage;
    bool imported = data->properties.find("library") != data->properties.end();
    bool has_linkage = data->properties.find("linkage") != data->properties.end();
    if (imported)
    {
        r = private_object(data, "library", library);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (has_linkage)
    {
        r = field(data, "linkage", linkage);
        if (r != FVM_OK || !library || linkage.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_movieclip_sprite_class(c, library, linkage.string, proto, constructor);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_Object *child = 0, *child_frames = 0;
    r = make(c, name.string, (unsigned int)total, proto, &child);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(child->resource_result.object, "frames", child_frames);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Frame definitions remain shared, while the duplicate owns its replaceable table. */
    child->movieclip_duplicate = true;
    child_frames->indexed = frames->indexed;
    fvm_movieclip_sound_copy_binding(frames, child_frames);
    fvm_movieclip_copy_content_record(data, child->resource_result.object);
    /* [GC:] Retain the resource library for future descendant attachments and serialization. */
    if (library)
    {
        child->resource_result.object->properties.set("library", object(library));
    }
    /* [GC:] Authored placement handlers are immutable records; duplicates retain their table
     * while later placement updates replace only the receiving instance's edge. */
    if (data->properties.find("clip_actions") != data->properties.end())
    {
        child->resource_result.object->properties["clip_actions"] = data->properties["clip_actions"];
    }
    if (has_linkage)
    {
        r = fvm_object_set(c, child->resource_result.object, "linkage", &linkage);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    const char *display[] = {
        "_x", "_y", "_xscale", "_yscale", "_rotation", "_alpha", "_visible", "enabled", "useHandCursor"};
    for (size_t i = 0; i < sizeof(display) / sizeof(display[0]); ++i)
    {
        FVM_Value value;
        r = fvm_object_get(c, o, display[i], &value);
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, child, display[i], &value);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* [GC:] Color records are immutable; copies retain the record while owning their alpha field.
     */
    if (data->properties.find("swf_color") != data->properties.end())
    {
        child->resource_result.object->properties["swf_color"] = data->properties["swf_color"];
    }
    if (data->properties.find("basis_x") != data->properties.end())
    {
        child->resource_result.object->properties["basis_x"] = data->properties["basis_x"];
        child->resource_result.object->properties["basis_y"] = data->properties["basis_y"];
    }
    r = fvm_movieclip_copy_drawing(c, data, child->resource_result.object);
    if (r != FVM_OK)
    {
        return r;
    }
    r = publish_child(c, p, child, name.string, (long)depth);
    if (r != FVM_OK)
    {
        return r;
    }
    return finish_instance(c,
                           child,
                           constructor,
                           n > FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX ? a + FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX : 0,
                           out);
}


/* Keep the stable script callback while sharing explicit construction with generated bodies. */
FVM_Result duplicate_movie(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (n < FVM_MOVIECLIP_DUPLICATE_REQUIRED_ARGUMENTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_exec_duplicate_clip(c,
                                   o,
                                   a + FVM_MOVIECLIP_DUPLICATE_NAME_INDEX,
                                   a + FVM_MOVIECLIP_DUPLICATE_DEPTH_INDEX,
                                   n > FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX ? a + FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX
                                                                             : 0,
                                   out);
}


/* Adapt the stable native callback signature to the shared forced-detachment operation. */
FVM_Result remove(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = fvm_movieclip_scene_remove(c, o);
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
    }
    return status;
}


/* Read depth. */
FVM_Result get_depth(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    return r == FVM_OK ? field(data, "depth", *out) : r;
}


/* Compute and return next depth. */
FVM_Result next_depth(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    unsigned long next = 0, bias = 0;
    r = slot_bias(data, bias);
    if (r != FVM_OK)
    {
        return r;
    }
    for (Slots::iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        if (i->first > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH + bias)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (i->first >= bias && i->first - bias >= next)
        {
            next = i->first - bias + 1;
        }
    }
    fvm_value_number(out, next);
    return FVM_OK;
}


/* Compute and return at depth. */
FVM_Result at_depth(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    double depth = 0;
    r = args(c, n, a, 0, 0, depth);
    if (r != FVM_OK || depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH ||
        depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long key = 0;
    r = slot_key(data, (long)depth, key);
    if (r == FVM_NOT_FOUND)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    if (r != FVM_OK)
    {
        return r;
    }
    Slots::iterator i = children->indexed.find(key);
    if (i == children->indexed.end())
    {
        fvm_value_undefined(out);
    }
    else
    {
        *out = i->second;
        if (out->type == FVM_VALUE_OBJECT)
        {
            FVM_Object *child = out->object;
            FVM_Object *published = display_value(child);
            if (published == child && static_art(child))
            {
                fvm_value_undefined(out);
            }
            else
            {
                *out = object(published);
            }
        }
    }
    return FVM_OK;
}


/* Exchange depths. */
FVM_Result swap_depths(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    if (!n || !parent(o))
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *pd = 0, *children = 0, *other = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = state(parent(o), pd);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(pd, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    long old = 0;
    unsigned long old_key = 0, desired_key = 0;
    r = depth_field(data, old);
    if (r != FVM_OK)
    {
        return r;
    }
    double desired = 0;
    if (a[0].type == FVM_VALUE_OBJECT)
    {
        other = a[0].object;
        if (parent(other) != parent(o))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *od = 0;
        long d = 0;
        r = state(other, od);
        if (r != FVM_OK)
        {
            return r;
        }
        r = depth_field(od, d);
        if (r != FVM_OK)
        {
            return r;
        }
        desired = d;
    }
    else
    {
        r = args(c, n, a, 0, 0, desired);
        if (r != FVM_OK || desired < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || desired > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH ||
            desired != std::floor(desired))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    r = ensure_slot_bias(pd, children);
    if (r != FVM_OK)
    {
        return r;
    }
    r = slot_key(pd, old, old_key);
    if (r == FVM_OK)
    {
        r = slot_key(pd, (long)desired, desired_key);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    if (!other)
    {
        Slots::iterator i = children->indexed.find(desired_key);
        if (i != children->indexed.end())
        {
            if (i->second.type != FVM_VALUE_OBJECT)
            {
                return FVM_INVALID_ARGUMENT;
            }
            other = i->second.object;
        }
    }
    if (desired_key == old_key)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    Slots next = children->indexed;


    /* Computation / Вычисление и обновление состояния. */
    next.erase(old_key);
    next[desired_key] = object(o);
    if (other && other != o)
    {
        next[old_key] = object(other);
    }
    if (other && other != o)
    {
        FVM_Object *od = 0;
        r = state(other, od);
        if (r != FVM_OK)
        {
            return r;
        }
        od->properties["depth"] = number(old);
        if (od->properties.find("scene_token") != od->properties.end())
        {
            od->properties["scene_token"] = number(0);
        }
    }

    /* Computation / Вычисление и обновление состояния. */
    data->properties.set("depth", number(desired));
    if (data->properties.find("scene_token") != data->properties.end())
    {
        data->properties.set("scene_token", number(0));
    }
    children->indexed.swap(next);
    fvm_pointer::structure(*children);
    fvm_value_undefined(out);
    return FVM_OK;
}
