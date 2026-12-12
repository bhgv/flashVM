/* Copyright (c) 2026 bhgv
 * [GC:] EN: Use native transforms, bounds and painted paths for AS3 geometric queries.
 * RU: Использовать нативные трансформации, границы и контуры для запросов AS3.
 */
#include "display_geometry.hpp"
#include "activation.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "stage.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_state.hpp"
#include "flashvm/affine.h"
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
    NoQuery   /* Unknown public name. */
};

const char *const Methods[] = {"localToGlobal", "globalToLocal", "getBounds", "getRect", "hitTestPoint", "hitTestObject"};
    /* Indexed by Query. */


/* EN: Match the public method name to an entry, or return NoQuery.
 * RU: Найти публичный метод по точному имени либо вернуть NoQuery. */
Query find(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (load_name(name, Methods[i]))
        {
            return static_cast<Query>(i);
        }
    }
    return NoQuery;
}


/* [GC:] EN: Borrow clip or its presented document while the caller retains Stage.
 * RU: Заимствовать clip или показываемый документ, пока вызывающий удерживает Stage. */
FVM_Object *visual(FVM_Object &clip)
{
    return is_stage(clip.owner, object(&clip)) ? stage_document(clip) : &clip;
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


/* [GC:] EN: Transform a rooted Point through clip's native matrix.
 * RU: Преобразовать удерживаемую точку нативной матрицей clip. */
FVM_Result transform(FVM_Object &clip, FVM_Object &point, bool inverse, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    FVM_Value x, y;
    FVM_Result result = fvm_object_get(context, &point, "x", &x);
    if (result == FVM_OK)
    {
        result = fvm_object_get(context, &point, "y", &y);
    }
    FVM_Affine world = Identity;
    if (result == FVM_OK && !is_stage(context, object(&clip)))
    {
        result = fvm_movieclip_world_matrix(context, &clip, world);
    }
    if (result != FVM_OK || x.type != FVM_VALUE_NUMBER || y.type != FVM_VALUE_NUMBER)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    double px = 0, py = 0;
    if (inverse && fvm_affine_inverse_point(&world, FVM_AFFINE_POINT, x.number, y.number, &px, &py) != FVM_OK)
    {
        px = py = std::numeric_limits<double>::quiet_NaN();
    }
    else if (!inverse)
    {
        fvm_affine_transform_point(&world, x.number, y.number, &px, &py);
    }
    const FVM_Value coords[] = {number(px), number(py)};
    return geometry(context, false, coords, out);
}


/* [GC:] EN: Return a clip's geometry in target's local coordinate space.
 * RU: Вернуть границы clip в локальной системе координат target. */
FVM_Result rectangle(FVM_Object &clip, FVM_Object &target, bool stroke, FVM_Value &out)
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
        const FVM_Result result = fvm_movieclip_query_bounds(context, display, space, !local, stroke, box);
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
FVM_Result hit(FVM_Object &clip, FVM_Object *target, double x, double y, bool shape, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    FVM_Object *display = visual(clip);
    FVM_Result result = FVM_OK;
    bool inside = false;
    if (display && shape)
    {
        result = fvm_movieclip_masked_shape_hit(context, display, x, y, inside);
    }
    else if (display)
    {
        FVM_PathBounds first;
        bool any = false;
        result = fvm_movieclip_world_bounds(context, display, first, any);
        if (result == FVM_OK && any && !target)
        {
            inside = x >= first.x_min && x <= first.x_max && y >= first.y_min && y <= first.y_max;
        }
        else if (result == FVM_OK && any && target && visual(*target))
        {
            FVM_PathBounds second;
            bool other = false;
            result = fvm_movieclip_world_bounds(context, visual(*target), second, other);
            inside = result == FVM_OK && other && first.x_min <= second.x_max && first.x_max >= second.x_min &&
                first.y_min <= second.y_max && first.y_max >= second.y_min;
        }
    }
    fvm_value_boolean(&out, inside);
    return result;
}
}


/* EN/RU: See display_geometry.hpp. / См. display_geometry.hpp. */
size_t display_geometry_arity(const FVM_Value &name)
{
    const Query query = find(name);
    return query == NoQuery ? FVM_AVM2_NO_METHOD : query == HitPoint ? 3 : 1;
}


/* [GC:] EN/RU: See display_geometry.hpp. / См. display_geometry.hpp. */
FVM_Result DisplayGeometry::call(FVM_Object &clip, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    const Query query = find(name);
    if (query == NoQuery)
    {
        return FVM_NOT_FOUND;
    }
    if (query == HitPoint ? count < 2 || count > 3 : count != 1)
    {
        return raise_error(clip.owner, NativeArgumentError, "Wrong number of geometry arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value value = args[0];
    const Type type = query == HitPoint ? NumberType : query <= ToLocal ? PointType : DisplayObjectType;
    FVM_Result result = frame_.coerce_operand(value, type, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (query != HitPoint && value.type != FVM_VALUE_OBJECT)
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
        return result == FVM_OK ? hit(clip, 0, value.number, y.number, shape.boolean != 0, out) : result;
    }
    FVM_NativeCallGuard native(clip.owner);
    if (query <= ToLocal)
    {
        return transform(clip, *value.object, query == ToLocal, out);
    }
    if (query == HitObject)
    {
        return hit(clip, value.object, 0, 0, false, out);
    }
    return rectangle(clip, *value.object, query == Bounds, out);
}
}
