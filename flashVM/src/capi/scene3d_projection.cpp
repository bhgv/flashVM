/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share camera conversion, local projection snapshots and nearest
 * native ancestor resolution across the interpreter, JIT and embedding ABI.
 * RU: Общие для интерпретатора, JIT и ABI встраивания преобразования камеры,
 * локальные копии проекции и поиск ближайшего нативного предка.
 */
#include "flashvm/scene3d.h"
#include "flashvm/stage.h"
#include "flashvm/swf.h"
#include "scene3d_clip_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/runtime.hpp"
#include "../standard/math_constants.h"
#include "../standard/movieclip_storage.hpp"
#include <cmath>
#include <limits>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;
using fvm_scene3d_detail::clip_state;

const double DefaultWidth = 500.0; /* EN: Stage and standalone width. / RU: Ширина Stage и автономной камеры. */
const double DefaultField = 55.0; /* EN: Default horizontal degrees. / RU: Горизонтальные градусы по умолчанию. */
const double StraightAngle = 180.0;
const double HalfRadians = FVM_MATH_CONSTANT_PI / (2 * StraightAngle);
const char ProjectionKey[] = "scene3dProjection"; /* [GC:] EN: Private numeric snapshot. / RU: Закрытая числовая копия. */

enum Coordinate
{
    Field, CenterX, CenterY
};


/* EN: Check finite double values without C99 isfinite.
 * RU: Проверить конечность double без C99 isfinite. */
bool finite_number(double value)
{
    return std::fabs(value) <= std::numeric_limits<double>::max();
}


/* EN: Read the authored stage extent, independent of the viewport.
 * When no canonical frame exists, use the standalone reference extent.
 * RU: Прочитать заданный размер сцены независимо от области вывода.
 * Если канонический кадр отсутствует, использовать автономный эталон. */
void authored_extent(FVM_Context *context, double &width, double &height)
{
    width = height = DefaultWidth;
    FVM_SWFStageBounds bounds;
    bounds.struct_size = sizeof(bounds);
    if (fvm_swf_stage_bounds(context, &bounds) == FVM_OK)
    {
        const double w = (static_cast<double>(bounds.x_max) - bounds.x_min) / FVM_SWF_TWIPS_PER_PIXEL;
        const double h = (static_cast<double>(bounds.y_max) - bounds.y_min) / FVM_SWF_TWIPS_PER_PIXEL;
        if (w > 0 && h > 0)
        {
            width = w;
            height = h;
        }
    }
}


/* EN: Use the Stage's fixed 500-pixel camera surface; other cameras use the
 * logical authored width, or the host width in noScale mode.
 * RU: Камера Stage использует фиксированную ширину 500 пикселей; другие —
 * заданную логическую ширину либо ширину хоста в режиме noScale. */
double surface_width(FVM_Context *context, const FVM_Object &clip, double authored)
{
    if (clip.resource_kind == FVM_RESOURCE_AVM2_STAGE)
    {
        return DefaultWidth;
    }
    return context->stage_scale_mode == FVM_STAGE_NO_SCALE && context->stage_view_width ?
        static_cast<double>(context->stage_view_width) : authored;
}


/* [GC:] EN: Read an independent snapshot from validated native state. For
 * the root and Stage a missing key describes an implicit default, not a
 * newly allocated object. Ordinary absence is NOT_FOUND.
 * RU: Прочитать независимую копию из проверенного состояния. У корня и
 * Stage отсутствие ключа означает неявные значения, а не новый объект.
 * Отсутствие у обычного клипа даёт NOT_FOUND. */
FVM_Result read_projection(FVM_Context *context, FVM_Object &clip, FVM_Object &data,
                           FVM_Scene3DProjection &projection, double &width)
{
    const Properties::const_iterator field = data.properties.find(ProjectionKey);
    const bool stage = clip.resource_kind == FVM_RESOURCE_AVM2_STAGE;
    const bool root = &clip == context->swf_root;
    if (field == data.properties.end() && !stage && !root)
    {
        return FVM_NOT_FOUND;
    }
    double authored_width, authored_height;
    authored_extent(context, authored_width, authored_height);
    width = surface_width(context, clip, authored_width);
    if (field == data.properties.end())
    {
        const FVM_Scene3DProjection defaults = {DefaultField,
            (stage ? DefaultWidth : authored_width) / 2,
            (stage ? DefaultWidth : authored_height) / 2};
        projection = defaults;
        return FVM_OK;
    }

    FVM_Object *snapshot = field->second.type == FVM_VALUE_OBJECT ? field->second.object : 0;
    if (!snapshot || snapshot->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Slots::const_iterator angle = snapshot->indexed.find(Field);
    const Slots::const_iterator x = snapshot->indexed.find(CenterX);
    const Slots::const_iterator y = snapshot->indexed.find(CenterY);
    if (angle == snapshot->indexed.end() || x == snapshot->indexed.end() || y == snapshot->indexed.end() ||
        angle->second.type != FVM_VALUE_NUMBER || x->second.type != FVM_VALUE_NUMBER ||
        y->second.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Scene3DProjection values = {angle->second.number, x->second.number, y->second.number};
    FVM_Scene3DCamera checked;
    if (fvm_scene3d_projection_to_camera(&values, width, &checked) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    projection = values;
    return FVM_OK;
}
}


/* EN/RU: See scene3d_clip_state.hpp. / См. scene3d_clip_state.hpp. */
FVM_Result fvm_scene3d_detail::default_camera(FVM_Context *context, FVM_Scene3DCamera &out)
{
    double width, height;
    authored_extent(context, width, height);
    const FVM_Scene3DProjection defaults = {DefaultField, width / 2, height / 2};
    const double surface = context->stage_scale_mode == FVM_STAGE_NO_SCALE && context->stage_view_width ?
        static_cast<double>(context->stage_view_width) : width;
    return fvm_scene3d_projection_to_camera(&defaults, surface, &out);
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_projection_to_camera(const FVM_Scene3DProjection *projection,
                                                       double width, FVM_Scene3DCamera *out)
{
    if (!projection || !out || !finite_number(width) || !(width > 0) ||
        !(projection->field_of_view > 0 && projection->field_of_view < StraightAngle) ||
        !finite_number(projection->center_x) || !finite_number(projection->center_y))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double focus = (width / 2) / std::tan(projection->field_of_view * HalfRadians);
    if (!(focus > 0 && focus <= std::numeric_limits<float>::max()))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const float narrow = static_cast<float>(focus);
    if (!(narrow > 0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Scene3DCamera camera = {projection->center_x, projection->center_y, narrow};
    *out = camera;
    return FVM_OK;
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_projection_from_focal(double width, double focal, double *out)
{
    if (!out || !(width > 0) || !(focal > 0) || !finite_number(width) || !finite_number(focal))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double angle = std::atan2(width / 2, focal) / HalfRadians;
    if (!(angle > 0 && angle < StraightAngle))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = angle;
    return FVM_OK;
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_get_projection(FVM_Context *context, FVM_Object *clip,
                                                     FVM_Scene3DProjection *out, double *width)
{
    FVM_Object *data = 0;
    if (!out || !width || clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Scene3DProjection copy;
        double surface = 0;
        const FVM_Result status = read_projection(context, *clip, *data, copy, surface);
        if (status == FVM_OK)
        {
            *out = copy;
            *width = surface;
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_set_projection(FVM_Context *context, FVM_Object *clip,
                                                     const FVM_Scene3DProjection *projection)
{
    FVM_Object *data = 0;
    if (clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        const fvm_detail::string key(ProjectionKey);
        if (!projection)
        {
            data->properties.erase(key);
            return fvm_stage_request_update(context);
        }
        const FVM_Scene3DProjection copy = *projection;
        double authored_width, authored_height;
        authored_extent(context, authored_width, authored_height);
        FVM_Scene3DCamera checked;
        if (fvm_scene3d_projection_to_camera(&copy, surface_width(context, *clip, authored_width), &checked) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }

        /* [GC:] EN: Prepare the entire numeric snapshot before replacing the
         * managed edge. An allocation failure leaves the prior key untouched.
         * RU: Подготовить полную числовую копию до замены управляемой ссылки.
         * При отказе выделения прежний ключ не изменяется. */
        FVM_Object *snapshot = 0;
        const FVM_Result status = fvm_object_create(context, &snapshot);
        if (status != FVM_OK)
        {
            return status;
        }
        snapshot->indexed[Field] = number(copy.field_of_view);
        snapshot->indexed[CenterX] = number(copy.center_x);
        snapshot->indexed[CenterY] = number(copy.center_y);
        data->properties[key] = object(snapshot);
        return fvm_stage_request_update(context);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_resolve_projection(FVM_Context *context, FVM_Object *clip,
                                                         FVM_Scene3DProjection *out, double *width)
{
    FVM_Object *initial = 0;
    if (!out || !width || clip_state(context, clip, initial) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        for (unsigned int level = 0; clip && level < FVM_MOVIECLIP_MATRIX_MAX_ANCESTORS; ++level)
        {
            FVM_Object *data = 0;
            if (clip_state(context, clip, data) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Scene3DProjection copy;
            double surface = 0;
            const FVM_Result status = read_projection(context, *clip, *data, copy, surface);
            if (status == FVM_OK)
            {
                *out = copy;
                *width = surface;
                return FVM_OK;
            }
            if (status != FVM_NOT_FOUND)
            {
                return status;
            }
            FVM_Value parent;
            if (field(data, "parent", parent) != FVM_OK ||
                (parent.type != FVM_VALUE_NULL && (parent.type != FVM_VALUE_OBJECT || !parent.object)))
            {
                return FVM_INVALID_ARGUMENT;
            }
            clip = parent.type == FVM_VALUE_OBJECT ? parent.object : 0;
        }
        return clip ? FVM_INVALID_ARGUMENT : FVM_NOT_FOUND;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
