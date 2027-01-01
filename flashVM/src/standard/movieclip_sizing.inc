/* Copyright (c) 2027 bhgv
 * EN: Apply dimension changes and query local rectangles.
 * RU: Изменять размеры и получать локальные прямоугольники.
 */


/* Undefined dimension ratios propagate to the final zero-scale fallback without dividing by zero. */
double dimension_ratio(double numerator, double denominator)
{
    return denominator != 0 ? numerator / denominator : std::numeric_limits<double>::quiet_NaN();
}


/* Resize one indexed dimension using untransformed vector bounds and the pinned rotated-scale rule. */
FVM_Result resize_dimension(FVM_Context *c, FVM_Object *clip, bool width, double requested)
{


    /* [GC:] Retain geometry snapshots and staged property edges across descendant transform getters. */
    FVM_NativeCallGuard guard(c);
    FVM_PathBounds extent;
    std::memset(&extent, 0, sizeof(extent));
    bool any = false;
    FVM_Result status = bounds(c, clip, identity(), true, extent, any, 0, true, false);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value x, y, rotation;
    if (field(clip, "_xscale", x) != FVM_OK || field(clip, "_yscale", y) != FVM_OK ||
        field(clip, "_rotation", rotation) != FVM_OK || x.type != FVM_VALUE_NUMBER || y.type != FVM_VALUE_NUMBER ||
        rotation.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    double primary = width ? extent.x_max - extent.x_min : extent.y_max - extent.y_min;
    double other = width ? extent.y_max - extent.y_min : extent.x_max - extent.x_min;
    double aspect = dimension_ratio(other, primary);
    double target = primary != 0 ? dimension_ratio(requested, primary) : 0;
    double target_other = primary != 0 ? dimension_ratio(requested, other) : 0;
    double old_primary = (width ? x.number : y.number) / FVM_MOVIECLIP_DIMENSION_PERCENT;
    double old_other = (width ? y.number : x.number) / FVM_MOVIECLIP_DIMENSION_PERCENT;
    double radians = std::fmod(rotation.number, FVM_MOVIECLIP_DEGREES_PER_TURN) * std::acos(-1.0) /
                     FVM_MOVIECLIP_DEGREES_PER_HALF_TURN;
    double cs = std::fabs(std::cos(radians)), sn = std::fabs(std::sin(radians));
    double denominator = aspect * cs + sn;
    double changed = dimension_ratio(aspect * (cs * target + sn * target_other), (cs + aspect * sn) * denominator);
    double retained = dimension_ratio(sn * old_primary + aspect * cs * old_other, denominator);
    if (changed != changed || std::fabs(changed) > DBL_MAX)
    {
        changed = 0;
    }
    if (retained != retained || std::fabs(retained) > DBL_MAX)
    {
        retained = 0;
    }
    if (std::fabs(changed) > DBL_MAX / FVM_MOVIECLIP_DIMENSION_PERCENT ||
        std::fabs(retained) > DBL_MAX / FVM_MOVIECLIP_DIMENSION_PERCENT)
    {
        return FVM_UNSUPPORTED;
    }
    /* [GC:] Publish both intrinsic scales together; OOM leaves the pre-publication state intact. */
    Properties staged = clip->properties;
    staged["_xscale"] = number((width ? changed : retained) * FVM_MOVIECLIP_DIMENSION_PERCENT);
    staged["_yscale"] = number((width ? retained : changed) * FVM_MOVIECLIP_DIMENSION_PERCENT);
    clip->properties.swap(staged);
    fvm_pointer::geometry(*clip);
    return FVM_OK;
}


/* Read bounds. */
FVM_Result get_bounds(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, bool stroke)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Affine coordinate = identity();
    FVM_Object *const space = n && a[0].type == FVM_VALUE_OBJECT ? a[0].object : o;
    const bool authored_box = c->swf_loaded && c->swf_info.version >= FVM_SWF_VERSION_8;
    const bool local = authored_box && space == o;
    if (!local)
    {
        const FVM_Result r = matrix(c, space, coordinate);
        if (r != FVM_OK)
        {
            return r;
        }
        if (!invert(coordinate))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_PathBounds b;
    std::memset(&b, 0, sizeof(b));
    bool any = false;
    FVM_Result r = bounds(c, o, coordinate, stroke, b, any, 0, false, !local, authored_box);
    if (r != FVM_OK)
    {
        return r;
    }
    if (authored_box && any && !local)
    {
        double *const edges[] = {&b.x_min, &b.y_min, &b.x_max, &b.y_max};
        const double finite = std::numeric_limits<double>::max() / FVM_MOVIECLIP_TWIPS_PER_PIXEL;
        for (size_t edge = 0; edge < sizeof(edges) / sizeof(edges[0]); ++edge)
        {
            const double value = *edges[edge];
            if (!(value >= -finite && value <= finite))
            {
                return FVM_INVALID_ARGUMENT;
            }
            *edges[edge] = std::floor(value * FVM_MOVIECLIP_TWIPS_PER_PIXEL + 0.5) / FVM_MOVIECLIP_TWIPS_PER_PIXEL;
        }
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *result = 0;
    r = fvm_object_create(c, &result);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    result->properties.set("xMin", number(b.x_min));
    result->properties.set("yMin", number(b.y_min));
    result->properties.set("xMax", number(b.x_max));
    result->properties.set("yMax", number(b.y_max));
    *out = object(result);
    return FVM_OK;
}


/* Compute and return bounds method. */
FVM_Result bounds_method(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return get_bounds(c, o, n, a, v, true);
}


/* Compute and return rect method. */
FVM_Result rect_method(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return get_bounds(c, o, n, a, v, false);
}


#include "movieclip_spatial_hit.inc"
#include "movieclip_path_admission.inc"
