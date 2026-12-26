/* Copyright (c) 2026 bhgv
 * [GC:] EN: Use native transforms, bounds and painted paths for AS3 geometric queries.
 * RU: Использовать нативные трансформации, границы и контуры для запросов AS3.
 */
#include "display_geometry.hpp"
#include "activation.hpp"
#include "host_bindings.hpp"
#include "graphics.hpp"
#include "loader_state.hpp"
#include "stage.hpp"
#include "vector3d.hpp"
#include "../swf/format_constants.h"
#include "flashvm/scene3d.h"
#include "../core/native_call_guard.hpp"
#include "../standard/geometry_support.hpp"
#include "../standard/movieclip_state.hpp"
#include "flashvm/affine.h"
#include "flashvm/execution.h"
#include <limits>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const unsigned int NullArgument = 2007; /* Required Point or DisplayObject parameter is null. */
const FVM_Affine Identity = {1, 0, 0, 1, 0, 0}; /* Logical Stage space is in world pixels. */


/* EN: Select the corresponding native display query.
 * RU: Выбрать соответствующий нативный запрос сцены. */
enum Query
{
    ToGlobal, /* Map a point in clip space to Stage space. */
    ToLocal,  /* Invert the transform from Stage pixels to clip pixels. */
    Bounds,   /* Compute a bounding rectangle with stroke width. */
    Rect,     /* Compute a geometry rectangle without stroke width. */
    HitPoint, /* Test a point against bounds or painted geometry. */
    HitObject,/* Compare two world-space bounding rectangles. */
    StartDrag,/* Begin dragging a Sprite with optional parent-space bounds. */
    StopDrag, /* End the active drag. */
    ToGlobal3D, /* Project a local Vector3D into stage pixels. / Проекция Vector3D на сцену. */
    ToLocal3D,  /* Intersect the stage ray with the local plane. / Луч и локальная плоскость. */
    NoQuery   /* Unknown public name. */
};

const char *const Methods[] = {"localToGlobal", "globalToLocal", "getBounds", "getRect", "hitTestPoint", "hitTestObject",
    "startDrag", "stopDrag", "local3DToGlobal", "globalToLocal3D"};
    /* Indexed by Query. */


/* EN: Match the public method name to an entry, or return NoQuery.
 * RU: Найти публичный метод по точному имени либо вернуть NoQuery. */
Query find(const FVM_Value &name, unsigned int version)
{
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (load_name(name, Methods[i]))
        {
            const Query query = static_cast<Query>(i);
            if ((query == ToGlobal3D || query == ToLocal3D) && version < FVM_SWF_VERSION_10)
            {
                return NoQuery;
            }
            return query;
        }
    }
    return NoQuery;
}


/* [GC:] EN: Borrow the live clip, rejecting a Stage from a replaced movie.
 * RU: Заимствовать действующий клип, отклоняя Stage заменённого фильма. */
FVM_Object *visual(FVM_Object &clip)
{
    return !is_stage(clip.owner, object(&clip)) || stage_document(clip) ? &clip : 0;
}


/* [GC:] EN: Construct a Point or Rectangle from the validated numeric args.
 * RU: Создать Point или Rectangle из проверенных числовых аргументов args. */
FVM_Result geometry(FVM_Context *context, bool rectangle, const FVM_Value *args, FVM_Value &out)
{
    FVM_Object *result = 0;
    const FVM_Result status = fvm_construct(context, rectangle ? "flash.geom.Rectangle" : "flash.geom.Point",
        rectangle ? 4 : 2, args, &result);
    if (status == FVM_OK)
    {
        out = object(result);
    }
    return status;
}


/* [GC:] EN: Read Point or Vector3D once and use the shared C projection
 * snapshot. Keep the original binary64 affine path if no spatial pose is
 * authored; only an explicit nonzero local depth requires a camera there.
 * RU: Единожды прочитать Point или Vector3D и использовать общий снимок C API.
 * Сохранить исходную binary64 affine для полностью 2D-сцены; камера там
 * требуется только для явно ненулевой локальной глубины. */
FVM_Result transform(FVM_Object &clip, FVM_Object &point, Query query,
                     unsigned int version, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    const bool inverse = query == ToLocal || query == ToLocal3D;
    double x = 0, y = 0, z = 0;
    FVM_Result result = FVM_OK;
    if (query == ToGlobal3D)
    {
        const FVM_Object *vector = vector3d_value(context, object(&point));
        if (!vector)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Vector3DData coordinates = vector3d_snapshot(*vector);
        x = coordinates.x;
        y = coordinates.y;
        z = coordinates.z;
    }
    else
    {
        FVM_Value vx, vy;
        result = fvm_object_get(context, &point, "x", &vx);
        if (result == FVM_OK)
        {
            result = fvm_object_get(context, &point, "y", &vy);
        }
        if (result != FVM_OK || vx.type != FVM_VALUE_NUMBER || vy.type != FVM_VALUE_NUMBER)
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
        x = vx.number;
        y = vy.number;
    }

    double px = 0, py = 0;
    FVM_Scene3DMatrix world3d;
    FVM_Scene3DCamera camera;
    result = version < FVM_SWF_VERSION_10 ? FVM_NOT_FOUND :
        fvm_scene3d_clip_projection_state(context, &clip, z == 0 ? 1 : 0, &world3d, &camera);
    if (result == FVM_OK)
    {
        result = inverse ? fvm_scene3d_unproject(&world3d, &camera, x, y, &px, &py) :
            fvm_scene3d_project(&world3d, &camera, x, y, z, &px, &py);
        /* EN: Undefined projection/ray intersection returns NaN coordinates.
         * RU: Неопределённая проекция или пересечение дают координаты NaN. */
        if (result == FVM_INVALID_ARGUMENT)
        {
            px = py = std::numeric_limits<double>::quiet_NaN();
            result = FVM_OK;
        }
    }
    else if (result == FVM_NOT_FOUND)
    {
        FVM_Affine world = Identity;
        result = is_stage(context, object(&clip)) ? FVM_OK :
            fvm_movieclip_world_matrix(context, &clip, world);
        if (result != FVM_OK)
        {
            return result;
        }
        if (inverse && fvm_affine_inverse_point(&world, FVM_AFFINE_POINT, x, y, &px, &py) != FVM_OK)
        {
            px = py = std::numeric_limits<double>::quiet_NaN();
        }
        else if (!inverse)
        {
            fvm_affine_transform_point(&world, x, y, &px, &py);
        }
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (query == ToLocal3D)
    {
        const Vector3DData local = {px, py, 0, 0};
        return new_vector3d_value(context, local, out);
    }
    const FVM_Value coords[] = {number(px), number(py)};
    return geometry(context, false, coords, out);
}


/* [GC:] EN: Use the common projected Stage bound for SWF10+. Other
 * target spaces and pre-SWF10 movies retain the existing affine query.
 * RU: Использовать общую границу проекции сцены с SWF10. Другие целевые
 * системы координат и старые фильмы используют прежний affine-запрос. */
FVM_Result stage_bounds(FVM_Context *context, FVM_Object *clip, bool stroke, unsigned int version,
                         FVM_PathBounds &box, bool &any)
{
    if (version < FVM_SWF_VERSION_10)
    {
        return fvm_movieclip_world_bounds(context, clip, box, any);
    }
    int present = 0;
    const FVM_Result result = fvm_scene3d_clip_stage_bounds(context, clip, stroke ? 1 : 0, &box, &present);
    if (result == FVM_OK)
    {
        any = present != 0;
    }
    return result;
}


/* [GC:] EN: Return a clip's geometry in target's local coordinate space.
 * RU: Вернуть границы clip в локальной системе координат target. */
FVM_Result rectangle(FVM_Object &clip, FVM_Object &target, bool stroke, unsigned int version, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    FVM_PathBounds box = {};
    FVM_Object *display = visual(clip);
    if (display)
    {
        FVM_Affine space = Identity;
        const bool local = display == &target;
        if (!local && !is_stage(context, object(&target)))
        {
            FVM_Result result = fvm_movieclip_world_matrix(context, &target, space);
            if (result == FVM_OK)
            {
                result = fvm_affine_invert(&space, &space);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
        bool any = false;
        const FVM_Result result = !local && is_stage(context, object(&target)) && version >= FVM_SWF_VERSION_10 ?
            stage_bounds(context, display, stroke, version, box, any) :
            fvm_movieclip_query_bounds(context, display, space, !local, stroke, box);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const FVM_Value coords[] = {number(box.x_min), number(box.y_min), number(box.x_max - box.x_min),
                                number(box.y_max - box.y_min)};
    return geometry(context, true, coords, out);
}


/* [GC:] EN: Test a world-space point or target against the bounds of rooted clip.
 * RU: Проверить мировую точку или другой объект относительно границ удерживаемого clip. */
FVM_Result hit(FVM_Object &clip, FVM_Object *target, double x, double y, bool shape,
               unsigned int version, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    FVM_Object *display = visual(clip);
    FVM_Result result = FVM_OK;
    bool inside = false;
    if (display && shape)
    {
        if (version >= FVM_SWF_VERSION_10)
        {
            /* EN: New SWF10 shape queries share the C ABI with native hosts.
             * RU: Запросы формы SWF10 используют тот же C ABI, что и хосты. */
            const double finite = std::numeric_limits<double>::max();
            int found = 0;
            if (x >= -finite && x <= finite && y >= -finite && y <= finite)
            {
                result = fvm_scene3d_clip_hit_shape(context, display, x, y, &found);
            }
            inside = found != 0;
        }
        else
        {
            result = fvm_movieclip_masked_shape_hit(context, display, x, y, inside);
        }
    }
    else if (display)
    {
        FVM_PathBounds first;
        bool any = false;
        result = stage_bounds(context, display, true, version, first, any);
        if (result == FVM_OK && any && !target)
        {
            inside = x >= first.x_min && x <= first.x_max && y >= first.y_min && y <= first.y_max;
        }
        else if (result == FVM_OK && any && target && visual(*target))
        {
            FVM_PathBounds second;
            bool other = false;
            result = stage_bounds(context, visual(*target), true, version, second, other);
            inside = result == FVM_OK && other && first.x_min <= second.x_max && first.x_max >= second.x_min &&
                first.y_min <= second.y_max && first.y_max >= second.y_min;
        }
    }
    fvm_value_boolean(&out, inside);
    return result;
}
}


/* [GC:] EN: Read the rooted Sprite and its rooted arguments before updating the context drag.
 * The optional Rectangle is in the parent's coordinate system. Invalid inputs retain the active drag.
 * RU: Прочитать удерживаемый Sprite и его аргументы до смены перетаскивания в контексте.
 * Необязательный Rectangle задан в координатах родителя. Ошибка сохраняет текущую цель. */
FVM_Result DisplayGeometry::drag(FVM_Object &clip, bool start, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    if (!display_matches(&clip, SpriteType))
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_undefined(&out);
    if (count > (start ? 2U : 0U))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Sprite drag arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!start)
    {
        return fvm_exec_drag_end(context);
    }
    FVM_Value lock;
    fvm_value_boolean(&lock, 0);
    if (count)
    {
        lock = args[0];
    }
    FVM_Result result = frame_.coerce_operand(lock, BooleanType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (count < 2)
    {
        return fvm_exec_drag_begin(context, &clip, lock.boolean, 0);
    }
    FVM_Value bounds = args[1];
    result = frame_.coerce_operand(bounds, RectangleType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (bounds.type == FVM_VALUE_NULL)
    {
        return fvm_exec_drag_begin(context, &clip, lock.boolean, 0);
    }
    const char *const fields[] = {"x", "y", "width", "height"};
    double numbers[sizeof(fields) / sizeof(*fields)];
    result = fvm_geometry_detail::numbers(context, bounds.object, fields, sizeof(fields) / sizeof(*fields), numbers);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_ExecutionDragBounds limits = {numbers[0], numbers[1], numbers[0] + numbers[2], numbers[1] + numbers[3]};
    return fvm_exec_drag_begin(context, &clip, lock.boolean, &limits);
}


/* EN/RU: See display_geometry.hpp. / См. display_geometry.hpp. */
size_t display_geometry_arity(const FVM_Value &name, FVM_Object *clip, unsigned int version)
{
    const Query query = find(name, version);
    if (query == StartDrag || query == StopDrag)
    {
        if (clip && !display_matches(clip, SpriteType))
        {
            return FVM_AVM2_NO_METHOD;
        }
        return query == StartDrag ? 2 : 0;
    }
    return query == NoQuery ? FVM_AVM2_NO_METHOD : query == HitPoint ? 3 : 1;
}


/* [GC:] EN/RU: See display_geometry.hpp. / См. display_geometry.hpp. */
FVM_Result DisplayGeometry::call(FVM_Object &clip, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    const unsigned int version = frame_.script_.movie.swf_version;
    const Query query = find(name, version);
    if (query == NoQuery)
    {
        return FVM_NOT_FOUND;
    }
    if (query == StartDrag || query == StopDrag)
    {
        return drag(clip, query == StartDrag, count, args, out);
    }
    if (query == HitPoint ? count < 2 || count > 3 : count != 1)
    {
        return raise_error(clip.owner, NativeArgumentError, "Wrong number of geometry arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value value = args[0];
    const Type type = query == HitPoint ? NumberType : query == ToGlobal3D ? Vector3DType :
        (query <= ToLocal || query == ToLocal3D) ? PointType : DisplayObjectType;
    FVM_Result result = frame_.coerce_operand(value, type, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        /* EN: New typed spatial methods must expose a catchable TypeError,
         * not a raw native coercion failure. Preserve the legacy query path.
         * RU: Новые типизированные методы должны выдавать перехватываемый
         * TypeError, а не сырой отказ приведения. Прежний путь не меняем. */
        return result == FVM_ERROR && (query == ToGlobal3D || query == ToLocal3D) ?
            raise_error(clip.owner, NativeTypeError, "Incompatible spatial point", FVM_AVM2_COERCION_ERROR) :
            result;
    }
    const bool own_space = (query == Bounds || query == Rect) && value.type == FVM_VALUE_NULL;
    if (query != HitPoint && value.type != FVM_VALUE_OBJECT && !own_space)
    {
        return raise_error(clip.owner, NativeTypeError, "Geometry argument cannot be null", NullArgument);
    }
    if (query == HitPoint)
    {
        FVM_Value y = args[1], shape;
        fvm_value_boolean(&shape, 0);
        result = frame_.coerce_operand(y, NumberType, FVM_AVM2_NO_CLASS);
        if (result == FVM_OK && count == 3)
        {
            shape = args[2];
            result = frame_.coerce_operand(shape, BooleanType, FVM_AVM2_NO_CLASS);
        }
        FVM_NativeCallGuard native(clip.owner);
        return result == FVM_OK ? hit(clip, 0, value.number, y.number, shape.boolean != 0, version, out) : result;
    }
    FVM_NativeCallGuard native(clip.owner);
    if (query <= ToLocal || query == ToGlobal3D || query == ToLocal3D)
    {
        return transform(clip, *value.object, query, version, out);
    }
    if (query == HitObject)
    {
        return hit(clip, value.object, 0, 0, false, version, out);
    }
    return rectangle(clip, own_space ? clip : *value.object, query == Bounds, version, out);
}
}
