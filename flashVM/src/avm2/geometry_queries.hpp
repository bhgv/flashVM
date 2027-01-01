/* Copyright (c) 2026 bhgv
 * EN: Expose typed geometry operations with Player 9 Number semantics.
 * RU: Предоставлять операции типизированной геометрии по правилам Number в Player 9.
 */
#ifndef FVM_AVM2_GEOMETRY_QUERIES_HPP
#define FVM_AVM2_GEOMETRY_QUERIES_HPP
#include "names.hpp"

namespace fvm_avm2
{

namespace geometry_math
{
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


/* EN: Compute a typed predicate or write union/intersection bounds without
 * allocating guest objects. Pass four left fields and the required right fields.
 * RU: Вычислить условие или границы объединения либо пересечения без объектов
 * гостя. Передать четыре координаты left и нужные координаты right. */
bool evaluate(Query query, const double *left, const double *right, double *bounds);


/* EN: Normalize two coordinates in place. False leaves zero or unordered input intact.
 * RU: Нормировать две координаты на месте. При false нуль и NaN остаются без изменений. */
bool normalize(double *coordinates, double length);
}


/* [GC:] EN: Evaluate a Rectangle query on rooted target and converted args.
 * Return FVM_NOT_FOUND for a method handled by the shared geometry adapter.
 * RU: Выполнить запрос к удерживаемому Rectangle с приведёнными args.
 * Вернуть FVM_NOT_FOUND для метода, который выполняет общий адаптер геометрии. */
FVM_Result rectangle_query(FVM_Object &target, const FVM_Value &name, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Scale a rooted Point to length, preserving it when unordered or zero.
 * RU: Нормировать удерживаемый Point до length и сохранить точку при нулевой длине или NaN. */
FVM_Result normalize_point(FVM_Object &point, double length, FVM_Value &out);
}
#endif
