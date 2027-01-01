/* Copyright (c) 2027 bhgv
 * EN: Create native content and access scene matrices and colors.
 * RU: Создавать нативное содержимое и работать с матрицами и цветами сцены.
 */


/* [GC:] Internal empty content bypasses replaceable globals/prototypes and native script calls.
 * The caller supplies the collection barrier and catches allocation failures. */
FVM_Result fvm_movieclip_empty_content(FVM_Context *c, FVM_Object **out)
{
    return make(c, "", FVM_MOVIECLIP_DEFAULT_FRAMES, 0, out);
}


/* [GC:] Build native bitmap drawing without replaceable class constructors or method lookup.
 * Caller owns the collection barrier and publishes only the completed private content graph. */
FVM_Result
fvm_movieclip_image_content(FVM_Context *c, const FVM_Value &bitmap, unsigned width, unsigned height, FVM_Object **out)
{
    FVM_Result r = fvm_movieclip_empty_content(c, out);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value fill[4], result;
    fill[0] = bitmap;
    fvm_value_undefined(fill + 1);
    fvm_value_boolean(fill + 2, 0);
    fvm_value_boolean(fill + 3, 0);
    r = fvm_movieclip_bitmap_begin(c, *out, 4, fill, &result, 0);
    if (r != FVM_OK)
    {
        return r;
    }
    const double vertices[] = {0, 0, (double)width, 0, (double)width, (double)height, 0, (double)height, 0, 0};
    for (unsigned i = 0; i < sizeof(vertices) / sizeof(vertices[0]); i += 2)
    {
        FVM_Value vertex[2];
        fvm_value_number(vertex, vertices[i]);
        fvm_value_number(vertex + 1, vertices[i + 1]);
        r = drawing(c, *out, 2, vertex, &result, i ? FVM_PATH_LINE : FVM_PATH_MOVE);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return end_fill(c, *out, 0, 0, &result, 0);
}


/* [GC:] EN/RU: See movieclip_construction.hpp. / См. movieclip_construction.hpp. */
FVM_Result fvm_movieclip_make_intrinsic(FVM_Context *context, const char *name, unsigned int frames,
                                       FVM_Object *prototype, FVM_Object **out)
{
    return make(context, name, frames, prototype, out);
}


/* Create movieclip. */
extern "C" FVM_Result fvm_movieclip_create(FVM_Context *c, const char *name, unsigned int frames, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!c || !name)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Value klass;
        FVM_Result r = fvm_get_global(c, "MovieClip", &klass);
        if (r != FVM_OK)
        {
            return r;
        }
        if (klass.type != FVM_VALUE_OBJECT)
        {
            return FVM_UNSUPPORTED;
        }
        FVM_Value proto;
        r = fvm_object_get(c, klass.object, "prototype", &proto);
        if (r != FVM_OK)
        {
            return r;
        }
        if (proto.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        return make(c, name, frames, proto.object, out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Return a clip's local pixel-space affine transform, including authored shear. */
extern "C" FVM_Result fvm_movieclip_get_matrix(FVM_Context *c, FVM_Object *o, FVM_Affine *out)
{
    if (!c || !o || o->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        /* [GC:] Property conversions may invoke script; protect the receiver during the query. */
        FVM_NativeCallGuard guard(c);
        FVM_Affine value;
        FVM_Result r = local_matrix(c, o, value);
        if (r == FVM_OK)
        {
            *out = value;
        }
        return r;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Set a finite local affine transform atomically across public and private display state. */
extern "C" FVM_Result fvm_movieclip_set_matrix(FVM_Context *c, FVM_Object *o, const FVM_Affine *value)
{
    if (!c || !o || o->owner != c || !value)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        /* [GC:] Retain the receiver and staged maps until the complete transform is published. */
        FVM_NativeCallGuard guard(c);
        return apply_matrix(o, *value);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Query a clip's accumulated matrix under a barrier protecting display-list references. */
FVM_Result fvm_transform_scene_matrix(FVM_Context *c, FVM_Object *o, FVM_Affine *out)
{
    if (!c || !o || o->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Protect the parent graph while public coordinate conversions execute. */
    FVM_NativeCallGuard guard(c);
    return matrix(c, o, *out);
}


/* Query local or inherited color terms in the same order used by subtree rendering. */
FVM_Result fvm_transform_scene_color(FVM_Context *c, FVM_Object *o, bool world, double *out)
{
    if (!c || !o || o->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Retain display/color records while getters and parent traversal can execute. */
    FVM_NativeCallGuard guard(c);
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    ColorAffine inherited, result;
    if (r == FVM_OK && world)
    {
        r = ancestor_color(c, o, inherited);
    }
    if (r == FVM_OK)
    {
        r = display_color(c, o, data, inherited, result);
    }
    if (r == FVM_OK)
    {
        for (unsigned int i = 0; i < 4; ++i)
        {
            out[i] = result.multiply[i];
            out[i + 4] = result.add[i];
        }
    }
    return r;
}


/* Publish copied RGBA terms and _alpha together, preserving old state on allocation failure. */
FVM_Result fvm_transform_scene_set_color(FVM_Context *c, FVM_Object *o, const double *values)
{
    if (!c || !o || o->owner != c || !values)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < 8; ++i)
    {
        if (values[i] != values[i] || std::fabs(values[i]) > DBL_MAX ||
            (i == 3 && std::fabs(values[i]) > DBL_MAX / 100))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }


    /* [GC:] Protect unpublished color records and both staged property maps. */
    FVM_NativeCallGuard guard(c);
    FVM_Object *data = 0, *record = 0;
    FVM_Result r = state(o, data);
    if (r == FVM_OK)
    {
        /* [GC:] Allocate independent numeric storage instead of retaining the source
         * ColorTransform. */
        r = fvm_object_create(c, &record);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    const char *names[] = {"rm", "gm", "bm", "am", "ra", "ga", "ba", "aa"};
    for (unsigned int i = 0; i < 8; ++i)
    {
        record->properties[names[i]] = number(values[i]);
    }
    /* [GC:] Stage public properties and preserve every existing managed edge. */
    fvm_detail::map<fvm_detail::string, FVM_Value> properties = o->properties;
    /* [GC:] Stage private display properties before publishing the new color edge. */
    fvm_detail::map<fvm_detail::string, FVM_Value> private_state = data->properties;
    properties["_alpha"] = number(values[3] * 100);
    /* [GC:] The staged private map retains the independent color record. */
    private_state["swf_color"] = object(record);
    /* [GC:] Commit both complete maps using nonallocating swaps. */
    o->properties.swap(properties);
    /* [GC:] Publish the matching private color graph after the corresponding numeric properties. */
    data->properties.swap(private_state);
    return FVM_OK;
}


/* Query world-space stroked vector bounds without requiring an invertible display matrix. */
FVM_Result fvm_transform_scene_bounds(FVM_Context *c, FVM_Object *o, FVM_PathBounds *out)
{
    if (!c || !o || o->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Protect child/path records during recursive bounds computation. */
    FVM_NativeCallGuard guard(c);
    FVM_PathBounds result;
    std::memset(&result, 0, sizeof(result));
    bool any = false;
    FVM_Result r = bounds(c, o, identity(), true, result, any, 0);
    if (r == FVM_OK)
    {
        *out = result;
    }
    return r;
}
