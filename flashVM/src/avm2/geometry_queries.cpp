/* Copyright (c) 2026 bhgv
 * EN: Evaluate typed Point and Rectangle arithmetic as Player 9 Number operations.
 * RU: Выполнять арифметику типизированных Point и Rectangle по правилам Number в Player 9.
 */
#include "geometry_queries.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "math_values.hpp"
#include "../standard/geometry_support.hpp"
#include <cmath>

namespace fvm_avm2
{
namespace
{
const char *const RectangleFields[] = {"x", "y", "width", "height"}; /* Public Number slots in constructor order. */
const char *const PointFields[] = {"x", "y"}; /* Public Point coordinate slots. */


/* EN: Identify a Rectangle query with typed comparisons.
 * RU: Определить запрос Rectangle с типизированным сравнением. */
enum Query
{
    NoQuery,       /* Continue through the shared geometry adapter. */
    Empty,         /* Test whether either extent is nonpositive. */
    Contains,      /* Check numeric coordinates in half-open bounds. */
    ContainsPoint, /* Check a typed point in half-open bounds. */
    ContainsRect,  /* Check the origin and terminal edges of a rectangle. */
    Intersection,  /* Allocate the common extent. */
    Intersects,    /* Test the common extent without allocating a rectangle. */
    Union          /* Allocate an enclosing rectangle. */
};


/* EN: Resolve an exact method key from the typed asset interface.
 * RU: Разрешить точное имя метода из интерфейса типизированного объекта. */
Query query_for(const FVM_Value &name)
{
    const char *const methods[] = {"isEmpty", "contains", "containsPoint", "containsRect",
        "intersection", "intersects", "union"};
    for (size_t i = 0; i < sizeof(methods) / sizeof(*methods); ++i)
    {
        if (core_name(name, methods[i]))
        {
            return static_cast<Query>(Empty + i);
        }
    }
    return NoQuery;
}


/* EN: Check both extents with AS3 relational comparisons, which are false for NaN.
 * RU: Сравнить оба размера по правилам AS3, где сравнение с NaN даёт false. */
bool empty(const double *rectangle)
{
    return rectangle[2] <= 0 || rectangle[3] <= 0;
}


/* [GC:] EN: Allocate a typed Rectangle from four copied Number slots.
 * RU: Создать типизированный Rectangle из четырёх скопированных чисел. */
FVM_Result new_rectangle(FVM_Context *context, const double *rectangle, FVM_Value &out)
{
    FVM_Value values[4];
    for (unsigned int i = 0; i < 4; ++i)
    {
        fvm_value_number(values + i, rectangle[i]);
    }
    FVM_Object *object = 0;
    const FVM_Result result = fvm_construct(context, "flash.geom.Rectangle", 4, values, &object);
    if (result == FVM_OK)
    {
        out = fvm_geometry_detail::managed(object);
    }
    return result;
}
}


/* [GC:] EN/RU: See geometry_queries.hpp. / См. geometry_queries.hpp. */
FVM_Result rectangle_query(FVM_Object &target, const FVM_Value &name, const FVM_Value *args, FVM_Value &out)
{
    const Query query = query_for(name);
    if (query == NoQuery)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = target.owner;
    double left[4];
    FVM_Result result = fvm_geometry_detail::numbers(context, &target, RectangleFields, 4, left);
    if (result != FVM_OK)
    {
        return result;
    }
    if (query == Empty)
    {
        fvm_value_boolean(&out, empty(left));
        return FVM_OK;
    }
    const bool intersects = query == Intersects || query == Intersection;
    const double zero[] = {0, 0, 0, 0};
    if (intersects && empty(left))
    {
        if (query == Intersection)
        {
            return new_rectangle(context, zero, out);
        }
        fvm_value_boolean(&out, false);
        return FVM_OK;
    }
    double right[4];
    if (query == Contains)
    {
        right[0] = args[0].number;
        right[1] = args[1].number;
    }
    else
    {
        if (args[0].type != FVM_VALUE_OBJECT)
        {
            return raise_error(context, NativeTypeError, "Geometry operand is null", FVM_AVM2_NULL_PROPERTY_ERROR);
        }
        const bool point = query == ContainsPoint;
        result = fvm_geometry_detail::numbers(context, args[0].object, point ? PointFields : RectangleFields,
            point ? 2 : 4, right);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (query <= ContainsRect)
    {
        const double max_x = left[0] + left[2], max_y = left[1] + left[3];
        bool inside = right[0] >= left[0] && right[0] < max_x && right[1] >= left[1] && right[1] < max_y;
        if (inside && query == ContainsRect)
        {
            const double right_x = right[0] + right[2], right_y = right[1] + right[3];
            inside = right_x > left[0] && right_x <= max_x && right_y > left[1] && right_y <= max_y;
        }
        fvm_value_boolean(&out, inside);
        return FVM_OK;
    }
    if (query == Union && (empty(left) || empty(right)))
    {
        return new_rectangle(context, empty(left) ? right : left, out);
    }
    double bounds[4] = {0, 0, 0, 0};
    if (!intersects || !empty(right))
    {
        const bool outer = query == Union;
        for (size_t axis = 0; axis < 2; ++axis)
        {
            const double origin = math_extremum(left[axis], right[axis], outer);
            const double edge = math_extremum(left[axis] + left[axis + 2], right[axis] + right[axis + 2], !outer);
            bounds[axis] = origin;
            bounds[axis + 2] = edge - origin;
        }
    }
    if (query == Intersects)
    {
        fvm_value_boolean(&out, !empty(bounds));
        return FVM_OK;
    }
    return new_rectangle(context, query == Intersection && empty(bounds) ? zero : bounds, out);
}


/* [GC:] EN/RU: See geometry_queries.hpp. / См. geometry_queries.hpp. */
FVM_Result normalize_point(FVM_Object &point, double length, FVM_Value &out)
{
    fvm_value_undefined(&out);
    FVM_Context *context = point.owner;
    double coordinates[2];
    FVM_Result result = fvm_geometry_detail::numbers(context, &point, PointFields, 2, coordinates);
    if (result != FVM_OK)
    {
        return result;
    }
    const double old = std::sqrt(coordinates[0] * coordinates[0] + coordinates[1] * coordinates[1]);
    if (old > 0)
    {
        const double factor = length / old;
        for (unsigned int axis = 0; axis < 2 && result == FVM_OK; ++axis)
        {
            const FVM_Value value = fvm_geometry_detail::scalar(coordinates[axis] * factor);
            result = fvm_object_set(context, &point, PointFields[axis], &value);
        }
    }
    return result;
}
}
