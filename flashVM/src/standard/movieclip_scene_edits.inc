/* Copyright (c) 2027 bhgv
 * EN: Apply recorded display list updates, insertions and replacements.
 * RU: Применять изменения, вставки и замены в списке отображения.
 */


/* Apply matrix/color/ratio/name fields supplied by one composed or incremental placement. */
FVM_Result fvm_movieclip_scene_update(FVM_Context *c, FVM_Object *o, FVM_Object *placement)
{
    if (!c || !o || o->owner != c || !placement || placement->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    if (placement->properties.find("clip_actions") != placement->properties.end())
    {
        if (static_art(o))
        {
            return FVM_UNSUPPORTED;
        }
        FVM_Object *events = 0;
        r = private_object(placement, "clip_actions", events);
        if (r != FVM_OK || events->owner != c)
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* [GC:] Replacement publishes a managed edge; an active delivery keeps its own snapshot. */
        data->properties.set("clip_actions", object(events));
    }
    if (placement->properties.find("matrix") != placement->properties.end())
    {
        FVM_Object *record = 0;
        r = private_object(placement, "matrix", record);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Affine matrix;
        r = numeric(c, record, "xx", matrix.xx);
        if (r == FVM_OK)
        {
            r = numeric(c, record, "yx", matrix.yx);
        }
        if (r == FVM_OK)
        {
            r = numeric(c, record, "xy", matrix.xy);
        }
        if (r == FVM_OK)
        {
            r = numeric(c, record, "yy", matrix.yy);
        }
        if (r == FVM_OK)
        {
            r = numeric(c, record, "x0", matrix.x0);
        }
        if (r == FVM_OK)
        {
            r = numeric(c, record, "y0", matrix.y0);
        }
        if (r == FVM_OK)
        {
            r = apply_matrix(o, matrix);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (placement->properties.find("color") != placement->properties.end())
    {
        FVM_Object *color = 0;
        r = private_object(placement, "color", color);
        if (r != FVM_OK)
        {
            return r;
        }
        double alpha = 1;
        r = numeric(c, color, "am", alpha);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Retain the immutable color record; alpha remains a mutable display property. */
        data->properties.set("swf_color", object(color));
        o->properties.set("_alpha", number(alpha * 100));
    }
    r = fvm_movieclip_apply_effects(data, placement);
    if (r != FVM_OK)
    {
        return r;
    }
    if (placement->properties.find("clip_depth") != placement->properties.end())
    {
        unsigned long end;
        r = integer_field(placement, "clip_depth", FVM_MOVIECLIP_MAX_AUTHORED_DEPTH, end);
        if (r != FVM_OK)
        {
            return r;
        }
        const bool mask = data->properties.get_bytes("clip_depth", sizeof("clip_depth") - 1) != 0;
        if (end)
        {
            data->properties.set("clip_depth", number(end));
        }
        else
        {
            data->properties.erase("clip_depth");
        }
        if (mask != (end != 0))
        {
            fvm_pointer::membership(*o);
        }
    }
    if (placement->properties.find("ratio") != placement->properties.end())
    {
        data->properties["ratio"] = placement->properties["ratio"];
    }
    const fvm_movieclip_storage::Properties::const_iterator tab = placement->properties.find("swf_tab_index");
    if (tab != placement->properties.end())
    {
        r = fvm_movieclip_apply_tab_index(o, tab->second);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* EN: AS3 authored text is a named TextField even though its art is static.
     * RU: Авторский текст AS3 имеет имя TextField при статичной графике. */
    const bool named_avm2_text = c->avm2_domains && fvm_movieclip_text_field(o);
    if ((!static_art(o) || named_avm2_text) && placement->properties.find("name") != placement->properties.end())
    {
        FVM_Value name = placement->properties["name"];
        if (name.type != FVM_VALUE_STRING || std::memchr(name.string, 0, fvm_string_size(name)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (c->avm2_domains)
        {
            fvm_avm2::note_timeline_name(*data, name);
        }
        FVM_Value old_name;
        r = field(o, "_name", old_name);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Object *p = parent(o);
        fvm_detail::map<fvm_detail::string, FVM_Value> properties = o->properties;
        properties["_name"] = name;
        if (p)
        { /* [GC:] Stage bindings before publishing; names reference the same live child. */
            fvm_detail::map<fvm_detail::string, FVM_Value> bindings = p->properties;
            if (old_name.type == FVM_VALUE_STRING)
            {


                /* Match the entire previous name, including embedded NUL bytes. */
                fvm_detail::string binding(old_name.string, fvm_string_size(old_name));
                fvm_detail::map<fvm_detail::string, FVM_Value>::iterator old = bindings.find(binding);
                if (old != bindings.end() && old->second.type == FVM_VALUE_OBJECT && old->second.object == o)
                {
                    bindings.erase(binding);
                }
            }
            bindings[name.string] = object(o);
            p->properties.swap(bindings);
        }
        o->properties.swap(properties);
    }
    r = fvm_movieclip_update_morph(c, data);
    return r == FVM_OK ? fvm_movieclip_update_video(c, o, data) : r;
}


/* Instantiate one timeline symbol, publish its pose/identity, then invoke the selected class. */
FVM_Result fvm_movieclip_scene_insert(FVM_Context *c, FVM_Object *p, FVM_Object *placement, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!c || !p || p->owner != c || !placement || placement->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *pd = 0, *library = 0, *symbol = 0, *frames = 0;
    FVM_Result r = state(p, pd);
    if (r == FVM_OK)
    {
        r = private_object(pd, "library", library);
    }
    if (r == FVM_OK)
    {
        r = private_object(placement, "symbol", symbol);
    }
    FVM_Value origin;
    if (r == FVM_OK)
    {
        r = prepare_symbol_library(c, symbol, library, origin);
    }
    if (r == FVM_OK)
    {
        r = private_object(symbol, "frames", frames);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    unsigned long total = 0, depth = 0, token = 0;
    r = integer_field(symbol, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (r == FVM_OK)
    {
        r = integer_field(placement, "depth", FVM_MOVIECLIP_MAX_AUTHORED_DEPTH, depth);
    }
    if (r == FVM_OK)
    {
        r = integer_field(placement, "token", 0xffffffffUL, token);
    }
    const bool avm2 = c->avm2_domains && (!total || !depth) && fvm_avm2_bound_domain(library);
    if (r == FVM_OK && !total && avm2)
    {
        /* EN: An empty AVM2 sprite presents one blank frame when instantiated.
         * RU: У экземпляра пустого спрайта AVM2 есть один пустой кадр. */
        total = 1;
    }
    if (r != FVM_OK || !total || (!depth && !avm2) || !token)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *proto = 0, *constructor = 0;
    r = private_object(library, "prototype", proto);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value linkage;
    const bool video = fvm_video_symbol(symbol);
    const bool art = shape_symbol(symbol) && !video;
    const bool authored_text = symbol->properties.find("edit_text") != symbol->properties.end();
    const bool probe = pd->properties.find("button_probe") != pd->properties.end();
    bool exported = !art && !video && !authored_text && !probe &&
        symbol->properties.find("button_actions") == symbol->properties.end() &&
        symbol->properties.find("linkage") != symbol->properties.end();
    if (exported)
    {
        r = field(symbol, "linkage", linkage);
        if (r != FVM_OK || linkage.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_movieclip_sprite_class(c, library, linkage.string, proto, constructor);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_Value name;
    if (art)
    {
        fvm_value_string(&name, "");
    }
    else if (placement->properties.find("name") != placement->properties.end())
    {
        r = field(placement, "name", name);
        if (r != FVM_OK || name.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else
    {
        char generated[32];
        std::sprintf(generated, "instance%lu", token);
        FVM_Object *holder = 0;
        r = fvm_object_create(c, &holder);
        if (r != FVM_OK)
        {
            return r;
        }
        fvm_value_string(&name, generated);
        r = fvm_object_set(c, holder, "name", &name);
        if (r == FVM_OK)
        {
            r = field(holder, "name", name);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_Object *child = 0;
    r = make(c, name.string, (unsigned int)total, art ? 0 : proto, &child);
    if (r == FVM_OK)
    {
        r = fvm_movieclip_copy_symbol_frames(child, frames);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *data = child->resource_result.object;
    data->properties.set("library", object(library));
    if (origin.type == FVM_VALUE_STRING)
    {
        data->properties.set("source_base", origin);
    }
    data->properties.set("scene_symbol", object(symbol));
    data->properties.set("scene_token", number(token));
    if (probe)
    {
        data->properties.set("button_probe", number(1));
    }
    fvm_movieclip_init_button(child, data, symbol);
    if (art || video)
    {
        FVM_Object *paths = 0;
        r = private_object(symbol, "paths", paths);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Static nodes retain immutable contours through their source definition. */
        data->properties.set("paths", object(paths));
        data->properties.set("playing", number(0));
        if (art)
        {
            data->properties.set("static_art", number(1));
        }
        else
        {
            r = fvm_video_bind(child);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    if (authored_text)
    {
        r = fvm_movieclip_attach_authored_text(c, symbol, data);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (FVM_Object *field = fvm_movieclip_text_field(child))
    {
        field->properties.set("_text_owner", object(child));
    }
    if (exported)
    {
        r = fvm_object_set(c, data, "linkage", &linkage);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    r = fvm_movieclip_scene_update(c, child, placement);
    if (r == FVM_OK)
    {
        r = publish_child(c, p, child, name.string, (long)depth - FVM_MOVIECLIP_SWF_DEPTH_OFFSET);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value value;
    r = finish_instance(c, child, constructor, 0, &value);
    if (r == FVM_OK)
    {
        *out = child;
    }
    return r;
}


/* Replace static art in place; a MovieClip retains its original character and timeline. */
FVM_Result fvm_movieclip_scene_replace(FVM_Context *c, FVM_Object *o, FVM_Object *placement)
{
    if (!c || !o || o->owner != c || !placement || placement->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (static_art(o))
    {
        FVM_Object *symbol = 0, *paths = 0;
        FVM_Result r = private_object(placement, "symbol", symbol);
        if (r != FVM_OK)
        {
            return r;
        }
        if (shape_symbol(symbol) && !fvm_video_symbol(symbol))
        {
            r = private_object(symbol, "paths", paths);
            if (r != FVM_OK)
            {
                return r;
            }
            FVM_Value token;
            r = field(placement, "token", token);
            if (r != FVM_OK)
            {
                return r;
            }
            FVM_Object *data = o->resource_result.object;
            /* [GC:] Stage the resource edges before publishing the replacement geometry. */
            fvm_detail::map<fvm_detail::string, FVM_Value> next = data->properties;
            /* [GC:] Adopt the new immutable path collection while retaining display identity. */
            next["paths"] = object(paths);
            /* [GC:] Keep the new definition reachable for later rewind and graph transport. */
            next["scene_symbol"] = object(symbol);
            next["scene_token"] = token;
            next.erase("morph_applied_ratio");
            next.erase("swf_video_surface");
            fvm_movieclip_reset_video(o);
            data->properties.swap(next);
        }
    }
    return fvm_movieclip_scene_update(c, o, placement);
}
