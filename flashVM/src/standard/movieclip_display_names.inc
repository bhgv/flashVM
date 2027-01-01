/* Copyright (c) 2027 bhgv
 * EN: Resolve frame and path properties and publish child names.
 * RU: Читать свойства кадра и пути, публиковать имена дочерних клипов.
 */


/* Read parent. */
FVM_Result parent_get(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *p = 0;
    FVM_Result status = fvm_movieclip_avm1_parent(c, o, &p);
    if (status == FVM_OK)
    {
        FVM_Object *data = 0;
        if (!p && state(o, data) == FVM_OK && data->properties.find(FVM_MOVIECLIP_LEVEL_KEY) != data->properties.end())
        {
            fvm_value_undefined(out);
        }
        else
        {
            *out = object(p);
        }
    }
    return status;
}


/* [GC:] Resolve the versioned native root, retaining loaded removed-instance ancestry. */
FVM_Result root_get(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    unsigned int depth = 0;
    for (;;)
    {
        if (++depth > FVM_MOVIECLIP_ROOT_MAX_ANCESTORS)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bool locked = false;
        FVM_Result status = fvm_movieclip_root_locked(c, o, &locked);
        if (status != FVM_OK)
        {
            return status;
        }
        if (locked)
        {
            break;
        }
        FVM_Object *p = 0;
        status = fvm_movieclip_avm1_parent(c, o, &p);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!p)
        {
            break;
        }
        o = p;
    }
    *out = object(o);
    return FVM_OK;
}


/* [GC:] Read frame. */
FVM_Result frame_get(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    return r == FVM_OK ? field(data, "frame", *out) : r;
}


/* Read total. */
FVM_Result total_get(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    return r == FVM_OK ? field(data, "total", *out) : r;
}


/* Build counted dot/slash display paths without invoking replaceable _name accessors. */
FVM_Result display_path(FVM_Context *c, FVM_Object *clip, FVM_Value *out, bool slash)
{
    if (!c || !clip || clip->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::vector<fvm_detail::string> names;
        FVM_Object *cursor = clip, *root = clip;
        unsigned int visited = 0;
        while (cursor)
        {
            if (++visited > FVM_MOVIECLIP_PATH_MAX_VISITS)
            {
                return FVM_ERROR;
            }
            FVM_Object *data = 0;
            FVM_Result status = state(cursor, data);
            if (status != FVM_OK)
            {
                return status;
            }
            FVM_Object *next = parent(cursor);
            if (!next)
            {
                root = cursor;
                break;
            }
            FVM_Value name;
            status = field(cursor, "_name", name);
            if (status != FVM_OK || name.type != FVM_VALUE_STRING)
            {
                return FVM_INVALID_ARGUMENT;
            }
            names.push_back(fvm_detail::string(name.string, fvm_string_size(name)));
            cursor = next;
        }
        FVM_Object *data = 0;
        long level = 0;
        FVM_Result status = state(root, data);
        if (status == FVM_OK && data->properties.find(FVM_MOVIECLIP_LEVEL_KEY) != data->properties.end())
        {
            unsigned long number = 0;
            status = integer_field(data, FVM_MOVIECLIP_LEVEL_KEY, FVM_AVM1_MOVIE_LEVEL_MAX, number);
            level = static_cast<long>(number);
        }
        else if (status == FVM_OK)
        {
            status = depth_field(data, level);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        fvm_detail::vector<char> bytes;
        if (!slash || (level && !names.empty()))
        {
            char prefix[FVM_MOVIECLIP_PATH_LEVEL_PREFIX_BYTES];
            std::sprintf(prefix, "_level%ld", level);
            for (size_t i = 0; prefix[i]; ++i)
            {
                bytes.push_back(prefix[i]);
            }
        }
        if (slash && names.empty())
        {
            bytes.push_back('/');
        }
        for (size_t i = names.size(); i > 0; --i)
        {
            bytes.push_back(slash ? '/' : '.');
            for (size_t j = 0; j < names[i - 1].size(); ++j)
            {
                bytes.push_back(names[i - 1][j]);
            }
        }
        FVM_Value borrowed;
        status = fvm_value_string_bytes(&borrowed, bytes.begin(), bytes.size());
        /* [GC:] Copy the complete counted path to context-owned string storage. */
        return status == FVM_OK ? fvm_value_to_string(c, &borrowed, out) : status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Return the slash-syntax _target property independently from MovieClip.toString. */
FVM_Result target(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return display_path(c, o, out, true);
}


/* Return the default dot-syntax MovieClip string used by the built-in method. */
FVM_Result clip_string(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return fvm_movieclip_reference_string(c, o, out);
}


/* [GC:] EN: Text slots expose their attached TextField while keeping the internal clip private.
 * RU: Текстовая глубина показывает TextField и скрывает внутренний клип. */
FVM_Object *display_value(FVM_Object *child)
{
    FVM_Object *data = 0;
    FVM_Value field_value;
    if (state(child, data) == FVM_OK && field(data, "text_field", field_value) == FVM_OK &&
        field_value.type == FVM_VALUE_OBJECT && field_value.object && field_value.object->owner == child->owner &&
        field_value.object->resource_kind == FVM_RESOURCE_TEXT_FIELD)
    {
        return field_value.object;
    }
    return child;
}


/* [GC:] Publish a prepared child atomically, detaching any old instance at the depth. */
FVM_Result publish_child(FVM_Context *c, FVM_Object *o, FVM_Object *child, const char *name, long depth)
{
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
    if (depth < 0)
    {
        r = ensure_slot_bias(data, children);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    unsigned long key = 0;
    r = slot_key(data, depth, key);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *child_data = child->resource_result.object;

    /* [GC:] Native clips already have these slots. Stage a copy only for older objects. */
    Properties attached;
    Properties &child_fields = child_data->properties;
    Properties::iterator child_parent = child_fields.find("parent");
    Properties::iterator child_depth = child_fields.find("depth");
    Properties::iterator child_detached = child_fields.find("detached");
    if (child_parent == child_fields.end() || child_depth == child_fields.end() || child_detached == child_fields.end())
    {
        attached = child_fields;
        attached["parent"] = object(0);
        attached["depth"] = number(0);
        attached["detached"] = number(FVM_MOVIECLIP_ATTACHED_STATE);
        child_parent = attached.find("parent");
        child_depth = attached.find("depth");
        child_detached = attached.find("detached");
    }

    /* Initialization / Инициализация локального состояния. */
    Slots next = children->indexed;
    fvm_detail::map<fvm_detail::string, FVM_Value> props = o->properties;
    Slots::iterator old = children->indexed.find(key);
    FVM_Object *replaced =
        old != children->indexed.end() && old->second.type == FVM_VALUE_OBJECT ? old->second.object : 0;
    if (replaced)
    {
        FVM_Value old_name;
        fvm_value_undefined(&old_name);
        if (field(replaced, "_name", old_name) == FVM_OK && old_name.type == FVM_VALUE_STRING)
        {


            /* Preserve embedded NUL bytes when removing the replaced child's binding. */
            fvm_detail::string binding(old_name.string, fvm_string_size(old_name));
            fvm_detail::map<fvm_detail::string, FVM_Value>::iterator p = props.find(binding);
            if (p != props.end() && p->second.type == FVM_VALUE_OBJECT && p->second.object == display_value(replaced))
            {
                props.erase(binding);
            }
        }
    }
    next[key] = object(child);
    FVM_Object *published = display_value(child);
    if ((published != child || !static_art(child)) && props.find(name) == props.end())
    {
        props[name] = object(published);
    }
    /* [GC:] Stage detachment before publishing anything; OOM must preserve the old child graph. */
    FVM_Object *old_data = 0;
    Properties detached;
    if (replaced && replaced != child && state(replaced, old_data) == FVM_OK)
    { /* [GC:] Copy the previous node's retained links before dropping its parent edge. */
        detached = old_data->properties;
        /* [GC:] Preserve the loaded old instance's ancestry in the same atomic replacement. */
        if (c->swf_loaded && parent(replaced))
        {
            detached["avm1_parent"] = object(parent(replaced));
        }
        /* [GC:] Physical detachment is independent of retained AVM1 provenance. */
        detached["parent"] = object(0);
        detached["detached"] = number(FVM_MOVIECLIP_DETACHED_STATE);
        detached["playing"] = number(FVM_MOVIECLIP_PLAYBACK_STOPPED);
    }

    /* [GC:] All following swaps publish prepared ownership maps without allocating. */
    if (old_data)
    {
        old_data->properties.swap(detached);
        fvm_movieclip_forget_mask(replaced);
    }
    child_parent->second = object(o);
    child_depth->second = number(depth);
    child_detached->second = number(FVM_MOVIECLIP_ATTACHED_STATE);
    if (!attached.empty())
    {
        child_data->properties.swap(attached);
    }
    children->indexed.swap(next);
    fvm_pointer::structure(*children);
    o->properties.swap(props);
    return FVM_OK;
}

#include "movieclip_text_attach.inc"
