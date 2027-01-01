/* Copyright (c) 2027 bhgv
 * EN: Bridge scene navigation, transforms and world hit testing.
 * RU: Связать навигацию по сцене, преобразования и проверку попадания.
 */


/* [GC:] EN/RU: See movieclip_scene.hpp. / См. movieclip_scene.hpp. */
FVM_Result fvm_movieclip_scene_apply_seek(FVM_Object &clip, FVM_ExecutionWorkScope &work,
                                         FVM_NativeCallGuard &guard, const FVM_SceneRemovals &removals,
                                         unsigned long &frame)
{
    using namespace fvm_movieclip_storage;
    frame = 0;
    FVM_Object *data = 0, *frames = 0;
    FVM_Result status = state(&clip, data);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value entered;
    status = field(data, "entered", entered);
    if (status != FVM_OK || entered.type != FVM_VALUE_NUMBER || entered.number || !fvm_avm2_timeline_domain(data))
    {
        return status;
    }
    status = private_object(data, "frames", frames);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope clip_root(clip.owner, &clip), data_root(clip.owner, data), frames_root(clip.owner, frames);
    return advance_frame(clip.owner, &clip, data, frames, work, &guard, removals, frame);
}


/* [GC:] EN/RU: See movieclip_scene.hpp. / См. movieclip_scene.hpp. */
FVM_Result fvm_movieclip_scene_advance_departing(FVM_Object &clip, FVM_Object &data, unsigned long selected,
                                                 FVM_ExecutionWorkScope &work, FVM_NativeCallGuard &guard,
                                                 unsigned long &frame)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *frames = 0;
    const FVM_Result result = private_object(&data, "frames", frames);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope data_root(clip.owner, &data), frames_root(clip.owner, frames);
    const FVM_SceneRemovals none = {0, 0};
    return advance_frame(clip.owner, &clip, &data, frames, work, &guard, none, frame, &selected);
}


/* [GC:] EN/RU: See movieclip_scene.hpp. / См. movieclip_scene.hpp. */
FVM_Result fvm_movieclip_scene_enter_loaded(FVM_Context *context, FVM_Object *clip, FVM_ExecutionWorkScope &work)
{
    FVM_NativeCallGuard guard(context);
    FVM_Context *owner = context->avm2_domains ? context : 0;
    FVM_ObjectRootScope retained(owner, clip);
    fvm_avm2::FramePhases phases(owner, work, guard);
    const FVM_Result result = advance(context, clip, 0, work, owner ? &guard : 0, phases);
    const fvm_detail::vector<FVM_Object *> levels;
    return result == FVM_OK && owner ? phases.finish(*clip, levels) : result;
}


/* [GC:] EN/RU: See movieclip.h. / См. movieclip.h. */
extern "C" FVM_Result fvm_movieclip_load_child_swf(FVM_Context *c, FVM_Object *parent_clip,
    const void *bytes, size_t size, const char *source, FVM_Object **out)
{
    if (!c || !parent_clip || parent_clip->owner != c || !source || !*source || !out ||
        c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ObjectRootScope parent_root(c, parent_clip);
        FVM_Value depth;
        FVM_Result status = next_depth(c, parent_clip, 0, NULL, &depth, NULL);
        if (status != FVM_OK || depth.number > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH)
        {
            return status == FVM_OK ? FVM_UNSUPPORTED : status;
        }
        char name[32];
        snprintf(name, sizeof(name), "loaded%lu", (unsigned long)depth.number);
        FVM_Object *child;
        status = bytes ? fvm_swf::import_from(c, bytes, size, name, 0, source, &child, true) : FVM_INVALID_ARGUMENT;
        if (status == FVM_OK)
        {
            FVM_ObjectRootScope root(c, child);
            status = publish_child(c, parent_clip, child, name, (long)depth.number);
            if (status == FVM_OK)
            {
                *out = child;
            }
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Compose intrinsic world geometry under the caller's root/native-barrier scope. */
FVM_Result fvm_movieclip_world_matrix(FVM_Context *c, FVM_Object *clip, FVM_Affine &out)
{
    return matrix(c, clip, out);
}


/* Bridge explicit rooted operands to the intrinsic construction routine, without method lookup. */
FVM_Result fvm_movieclip_duplicate_instance(FVM_Context *c,
                                            FVM_Object *clip,
                                            const FVM_Value *name,
                                            const FVM_Value *depth,
                                            const FVM_Value *initial,
                                            FVM_Value *out)
{
    FVM_Value values[FVM_MOVIECLIP_DUPLICATE_ARGUMENT_CAPACITY];
    values[FVM_MOVIECLIP_DUPLICATE_NAME_INDEX] = *name;
    values[FVM_MOVIECLIP_DUPLICATE_DEPTH_INDEX] = *depth;
    if (initial)
    {
        values[FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX] = *initial;
    }
    return duplicate_instance(c,
                              clip,
                              initial ? FVM_MOVIECLIP_DUPLICATE_ARGUMENT_CAPACITY
                                      : FVM_MOVIECLIP_DUPLICATE_REQUIRED_ARGUMENTS,
                              values,
                              out,
                              0);
}


/* EN: Undo a clip's Scale9 deformation before testing its ordinary child geometry.
 * RU: Обратить деформацию Scale9 перед проверкой обычной геометрии потомков. */
FVM_Result fvm_movieclip_grid_point(FVM_Context *c, FVM_Object *clip, double &x, double &y, bool spatial)
{
    FVM_Object *data = 0;
    FVM_Result result = state(clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_PathBounds center;
    bool present = false;
    result = scale_grid_rect(c, clip, data, center, present);
    if (result != FVM_OK || !present)
    {
        return result;
    }
    /* EN: A projected ancestor uses the original Stage ray for its children.
     * Spatial Scale9 deformation is not yet implemented.
     * RU: Пространственный предок передаёт потомкам исходный луч сцены.
     * Пространственная деформация Scale9 пока не реализована. */
    if (spatial)
    {
        FVM_Scene3DMatrix spatial_world;
        FVM_Scene3DCamera camera;
        result = fvm_scene3d_clip_projection_state(c, clip, 1, &spatial_world, &camera);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    FVM_Affine world;
    result = matrix(c, clip, world);
    FVM_MovieScaleGrid grid;
    bool active = false;
    if (result == FVM_OK)
    {
        result = prepare_scale_grid(c, clip, data, world, grid, active);
    }
    if (result != FVM_OK || !active || !invert(grid.oriented))
    {
        return result;
    }
    const FVM_Affine &inverse = grid.oriented;
    const double local_x = fvm_movie_scale_unproject(grid.x, inverse.xx * x + inverse.xy * y + inverse.x0);
    const double local_y = fvm_movie_scale_unproject(grid.y, inverse.yx * x + inverse.yy * y + inverse.y0);
    x = world.xx * local_x + world.xy * local_y + world.x0;
    y = world.yx * local_x + world.yy * local_y + world.y0;
    return FVM_OK;
}


#include "movieclip_viewport_hit.inc"


/* Read world-space geometry; callers retain the instance and block collection. */
FVM_Result fvm_movieclip_world_bounds(FVM_Context *c, FVM_Object *clip, FVM_PathBounds &out, bool &any)
{
    return bounds(c, clip, identity(), true, out, any, 0);
}


/* [GC:] EN/RU: See movieclip_state.hpp. / См. movieclip_state.hpp. */
FVM_Result fvm_movieclip_projected_stage_bounds(FVM_Context *context, FVM_Object *clip, bool stroke,
                                                 FVM_PathBounds &out, bool &any)
{
    return bounds(context, clip, identity(), stroke, out, any, 0, false, true, false, true);
}


/* EN/RU: See movieclip_state.hpp. / См. movieclip_state.hpp. */
FVM_Result fvm_movieclip_query_bounds(FVM_Context *context, FVM_Object *clip, const FVM_Affine &space,
                                     bool transform, bool stroke, FVM_PathBounds &out)
{
    std::memset(&out, 0, sizeof(out));
    bool any = false;
    return bounds(context, clip, space, stroke, out, any, 0, false, transform);
}


/* Read painted world-space geometry under the caller's collector barrier. */
FVM_Result fvm_movieclip_world_shape_hit(FVM_Context *c, FVM_Object *clip, double x, double y, bool &yes, bool spatial)
{
    return shape_hit(c, clip, x, y, yes, 0, false, false, false, false, spatial);
}


/* [GC:] EN/RU: See movieclip_state.hpp. / См. movieclip_state.hpp. */
FVM_Result fvm_movieclip_own_shape_hit(FVM_Context *context, FVM_Object *clip, double x, double y, bool &inside, bool spatial)
{
    inside = false;
    return shape_hit(context, clip, x, y, inside, 0, false, false, false, true, spatial);
}


/* [GC:] EN/RU: See movieclip_state.hpp. / См. movieclip_state.hpp. */
FVM_Result fvm_movieclip_mask_outline_hit(FVM_Context *context, FVM_Object *mask, double x, double y, bool &inside, bool spatial)
{
    inside = false;
    return shape_hit(context, mask, x, y, inside, 0, true, false, false, false, spatial);
}


/* [GC:] EN/RU: See movieclip_state.hpp. / См. movieclip_state.hpp. */
FVM_Result fvm_movieclip_masked_shape_hit(FVM_Context *context, FVM_Object *clip, double x, double y, bool &inside, bool spatial)
{
    inside = false;
    unsigned int length = 0;
    for (FVM_Object *node = clip; node; node = parent(node))
    {
        if (++length > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bool allowed = false;
        const FVM_Result result = fvm_movieclip_point_in_masks(context, node, x, y, allowed, spatial);
        if (result != FVM_OK || !allowed)
        {
            return result;
        }
    }
    return shape_hit(context, clip, x, y, inside, 0, false, true, false, false, spatial);
}


/* [GC:] Expose the validated managed state without publishing a new host ownership claim. */
FVM_Result fvm_movieclip_scene_state(FVM_Object *o, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return state(o, *out);
}


/* [GC:] Normalize the parent's child slot table before direct SWF depth lookup. */
FVM_Result fvm_movieclip_scene_children(FVM_Object *o, FVM_Object **out)
{
    if (!out || !o || !o->owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK || data->owner != o->owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK || children->owner != o->owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long bias = 0;
    r = slot_bias(data, bias);
    if (r != FVM_OK)
    {
        return r;
    }
    /* Normalized tables keep their caller's existing snapshot-bound timing. */
    if (!bias && children->indexed.size() > FVM_MOVIECLIP_ADVANCE_MAX_CHILDREN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* A legacy table is copied by ensure_slot_bias. Precharge the full bounded copy
     * before any migration so exhausted work/worker stop leaves both maps untouched. */
    if (!bias && !children->indexed.empty())
    {


        FVM_ExecutionWorkScope work(o->owner);
        for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
        {
            r = work.step();
            if (r != FVM_OK)
            {
                return r;
            }
        }
        r = ensure_slot_bias(data, children);
    }
    else
    {
        r = ensure_slot_bias(data, children);
    }
    if (r == FVM_OK)
    {
        *out = children;
    }
    return r;
}
