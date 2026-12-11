/* Copyright (c) 2026 bhgv
 * [GC:] EN: Store copied gradient styles for retained MovieClip paths.
 * RU: Хранить копии градиентных стилей для контуров MovieClip.
 */
#include "gradient.hpp"
#include "gradient_constants.h"
#include "movieclip_storage.hpp"
#include "../core/native_call_guard.hpp"
#include <cmath>

namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Copy one validated ramp and its local matrix into a managed graph.
 * RU: Скопировать проверенный градиент и его матрицу в управляемый граф. */
FVM_Result descriptor(FVM_Context &context, const FVM_ClipGradient &style, FVM_Object **out)
{ /* [GC:] Temporary record and stop-table edges are protected by the native barrier. */
    const FVM_Affine &matrix = style.matrix;
    FVM_Object *record = 0, *table = 0;
    /* [GC:] Allocate the immutable matrix/type record. */
    FVM_Result r = fvm_object_create(&context, &record);
    if (r == FVM_OK)
    { /* [GC:] Allocate its managed ordered control-point table. */
        r = fvm_object_create(&context, &table);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    record->properties["type"] = number(style.type);
    if (style.spread != FVM_GRADIENT_SPREAD_PAD)
    {
        record->properties["spread"] = number(style.spread); /* Legacy records omit the default mode. */
    }
    if (style.interpolation != FVM_GRADIENT_INTERPOLATION_RGB)
    {
        record->properties["interpolation"] = number(style.interpolation); /* Missing means legacy RGB. */
    }
    if (style.focal != 0)
    {
        record->properties["focal"] = number(style.focal); /* Legacy centered records omit the default. */
    }
    record->properties["xx"] = number(matrix.xx);
    record->properties["yx"] = number(matrix.yx);
    record->properties["xy"] = number(matrix.xy);
    record->properties["yy"] = number(matrix.yy);
    record->properties["x0"] = number(matrix.x0);
    record->properties["y0"] = number(matrix.y0);
    /* [GC:] The descriptor owns its table before any stops are constructed. */
    record->properties["stops"] = object(table);
    for (unsigned int i = 0; i < style.count; ++i)
    { /* [GC:] Hold one stop until its table retains the copied scalar data. */
        FVM_Object *stop = 0;
        /* [GC:] Allocate a managed control point without borrowing the caller's arrays. */
        r = fvm_object_create(&context, &stop);
        if (r != FVM_OK)
        {
            return r;
        }
        stop->properties["ratio"] = number(std::floor(style.stops[i].ratio * FVM_MOVIECLIP_GRADIENT_MAX_RATIO + 0.5));
        stop->properties["r"] = number(style.stops[i].color.r);
        stop->properties["g"] = number(style.stops[i].color.g);
        stop->properties["b"] = number(style.stops[i].color.b);
        stop->properties["a"] = number(style.stops[i].color.a);
        /* [GC:] Publish the stop edge before allocating the next record. */
        table->indexed[i] = object(stop);
    }
    /* [GC:] Return the finished graph for adoption by the clip's drawing state. */
    *out = record;
    return FVM_OK;
}
}


/* EN/RU: See gradient.hpp. / См. gradient.hpp. */
bool fvm_movieclip_gradient_matrix_valid(const FVM_Affine &matrix)
{
    const double determinant = matrix.xx * matrix.yy - matrix.xy * matrix.yx;
    return std::fabs(determinant) * FVM_MOVIECLIP_GRADIENT_RADIUS * FVM_MOVIECLIP_GRADIENT_RADIUS >=
        FVM_MOVIECLIP_GRADIENT_MIN_DETERMINANT;
}


/* [GC:] EN/RU: See gradient.hpp. / См. gradient.hpp. */
FVM_Result fvm_movieclip_publish_gradient(FVM_Object &data, const FVM_ClipGradient &style, bool stroke)
{
    FVM_NativeCallGuard guard(data.owner);
    /* [GC:] Hold the complete new descriptor until its drawing-state map is published. */
    FVM_Object *record = 0;
    const FVM_Result r = descriptor(*data.owner, style, &record);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Stage all drawing links before adopting the new style; OOM preserves the old style. */
    Properties next = data.properties;
    /* [GC:] The clip owns the copied ramp independently of the caller's arrays and matrix. */
    next[stroke ? "lineGradient" : "gradient"] = object(record);
    /* [GC:] A new gradient replaces the current bitmap style, not completed path descriptors. */
    if (!stroke)
    {
        next.erase("bitmap");
    }
    /* [GC:] A fresh path adopts this descriptor when the next geometry command is issued. */
    next["active"] = object(0);
    if (!stroke)
    {
        next["fill"] = number(1);
        next["rgb"] = number(0);
        next["alpha"] = number(100);
    }
    /* [GC:] Publish the complete ownership graph; replaced temporary edges are then released. */
    data.properties.swap(next);
    return FVM_OK;
}
