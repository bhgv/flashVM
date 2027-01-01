/* Copyright (c) 2027 bhgv
 * EN: Create children and attach library symbols.
 * RU: Создавать дочерние клипы и присоединять символы библиотеки.
 */


/* Validate counted string arguments before using the current NUL-terminated name model. */
FVM_Result clip_name(FVM_Context *c, const FVM_Value *input, FVM_Value &name)
{
    FVM_Result r = fvm_value_to_string(c, input, &name);
    if (r != FVM_OK)
    {
        return r;
    }
    return std::memchr(name.string, 0, fvm_string_size(name)) ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* Create an empty child while retaining its parent's optional SWF resource library. */
FVM_Result create_child(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    if (n < 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value name;
    r = clip_name(c, a, name);
    if (r != FVM_OK)
    {
        return r;
    }
    double depth = 0;
    r = args(c, n, a, 1, 0, depth);
    if (r != FVM_OK)
    {
        return r;
    }
    if (depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH || depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *child = 0, *proto = o->prototype;
    FVM_Value library;
    bool imported = field(data, "library", library) == FVM_OK;
    if (imported)
    {
        if (library.type != FVM_VALUE_OBJECT || !library.object)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = private_object(library.object, "prototype", proto);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* [GC:] Native dispatch protects the new child before its parent edge is installed. */
    r = make(c, name.string, 1, proto, &child);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Empty descendants retain the library so attachMovie can resolve linkage names. */
    if (imported)
    {
        child->resource_result.object->properties.set("library", library);
    }
    r = publish_child(c, o, child, name.string, (long)depth);
    if (r == FVM_OK)
    {
        *out = object(child);
    }
    return r;
}


/* Copy enumerable initObject properties, invoking getters/setters on their actual receivers. */
FVM_Result initialize_child(FVM_Context *c, FVM_Object *child, const FVM_Value &initial)
{
    if (initial.type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    FVM_Object *keys = 0;
    FVM_Result r = fvm_object_enumerate(c, initial.object, 1, &keys);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] The native-call barrier retains this temporary key snapshot across accessor calls. */
    Slots snapshot = keys->indexed;
    for (Slots::iterator i = snapshot.begin(); i != snapshot.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_STRING || std::memchr(i->second.string, 0, fvm_string_size(i->second)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value value;
        r = fvm_object_get(c, initial.object, i->second.string, &value);
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, child, i->second.string, &value);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return FVM_OK;
}


/* Initialize a published instance, then call its class constructor without replacing the clip. */
FVM_Result
finish_instance(FVM_Context *c, FVM_Object *child, FVM_Object *constructor, const FVM_Value *initial, FVM_Value *out)
{
    FVM_Result r = initial ? initialize_child(c, child, *initial) : FVM_OK;
    if (r != FVM_OK)
    {
        return r;
    }
    if (constructor)
    {


        /* [GC:] Retain constructor/owner metadata across super calls and exception unwinding. */
        FVM_CallScope scope(c, constructor, constructor, child->prototype);
        /* The symbol movie controls constructor identities even when caller SWF differs. */
        unsigned int movie_version = 0;
        r = fvm_movieclip_movie_version(c, child, &movie_version);
        if (r == FVM_OK)
        {
            r = fvm_function_define_constructor(c, child, constructor, movie_version);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Value ignored;
        r = fvm_function_invoke(c, constructor, child, 0, 0, &ignored);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    *out = object(child);
    return FVM_OK;
}


/* Attach an exported sprite with independent playback and optional registered class/initObject. */
FVM_Result attach_movie(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (n < 3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0, *library = 0, *names = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    if (data->properties.find("library") == data->properties.end())
    {
        return FVM_OK;
    }
    r = private_object(data, "library", library);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(library, "exports", names);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value linkage, name;
    r = clip_name(c, a, linkage);
    if (r == FVM_OK)
    {
        r = clip_name(c, a + 1, name);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    fvm_detail::map<fvm_detail::string, FVM_Value>::iterator entry = names->properties.find(linkage.string);
    if (entry == names->properties.end())
    {
        return FVM_OK;
    }
    if (entry->second.type != FVM_VALUE_OBJECT || !entry->second.object)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *definition = entry->second.object, *frames = 0;
    if (shape_symbol(definition))
    {
        return FVM_OK;
    }
    FVM_Value origin;
    r = prepare_symbol_library(c, definition, library, origin);
    if (r != FVM_OK)
    {
        return r;
    }
    unsigned long total = 0;
    r = integer_field(definition, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (r == FVM_OK)
    {
        r = private_object(definition, "frames", frames);
    }
    if (r != FVM_OK || !total)
    {
        return FVM_INVALID_ARGUMENT;
    }
    double depth = 0;
    r = args(c, n, a, 2, 0, depth);
    if (r != FVM_OK)
    {
        return r;
    }
    if (depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH || depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }

    FVM_Object *proto = 0, *constructor = 0;
    r = fvm_movieclip_sprite_class(c, library, linkage.string, proto, constructor);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *child = 0;
    r = make(c, name.string, (unsigned int)total, proto, &child);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_movieclip_copy_symbol_frames(child, frames);
    if (r != FVM_OK)
    {
        return r;
    }
    child->resource_result.object->properties.set("library", object(library));
    if (origin.type == FVM_VALUE_STRING)
    {
        child->resource_result.object->properties.set("source_base", origin);
    }
    r = fvm_object_set(c, child->resource_result.object, "linkage", &linkage);
    if (r != FVM_OK)
    {
        return r;
    }
    r = publish_child(c, o, child, name.string, (long)depth);
    if (r != FVM_OK)
    {
        return r;
    }
    return finish_instance(c, child, constructor, n > 3 ? a + 3 : 0, out);
}
