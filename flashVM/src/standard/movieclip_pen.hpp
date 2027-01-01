/* Copyright (c) 2027 bhgv
 * [GC:] EN: Checked native pen identities and unboxed operations on an owner-thread clip.
 * RU: Проверенные нативные методы пера и числовые операции над клипом в потоке владельца.
 */
#ifndef FVM_MOVIECLIP_PEN_HPP
#define FVM_MOVIECLIP_PEN_HPP
#include "flashvm/value.h"

namespace fvm_pen
{


/* EN: Internal operations, independent of ABC opcode numbers.
 * RU: Внутренние операции, независимые от номеров команд ABC. */
enum Operation
{
    None,          /* Use ordinary dynamic dispatch. */
    Move,          /* Start a new contour. */
    Line,          /* Append a line. */
    Quadratic,     /* One control point and an endpoint. */
    Cubic,         /* Two control points and an endpoint. */
    Fill,          /* Solid RGB and opacity in percent. */
    EndFill,       /* End the current fill. */
    Stroke,        /* Width, RGB and opacity in percent. */
    NoStroke,      /* Disable the current stroke. */
    Clear,         /* Drop geometry and reset the pen. */
    Rectangle,     /* Four straight sides. */
    Circle,        /* Centre and radius. */
    Ellipse,       /* Bounding rectangle. */
    Rounded,       /* Shared corner diameters. */
    Corners,       /* Four independent corner radii. */
    OperationCount /* Radix of the compiled call descriptor. */
};


/* EN: Verify every prototype method used by op before the first effect on clip.
 * RU: Проверить все методы прототипа для op до первого изменения clip. */
bool bound(const FVM_Object &clip, Operation op);


/* [GC:] EN: Append one checked verb to the clip's data and paths. The owner
 * holds a native call guard. Coordinates are in pen order. Ignore unused pairs.
 * RU: Дописать проверенную команду в данные data и пути paths. Владелец
 * удерживает барьер нативного вызова. Лишние пары координат не используются. */
FVM_Result append(FVM_Object &data, FVM_Object &paths, Operation op, double x, double y,
                  double x1, double y1, double x2, double y2);


/* [GC:] EN: Apply a non-composite op to a rooted clip under the native guard.
 * Arguments follow the enum. Return the native status of this void operation.
 * RU: Выполнить простую op на удерживаемом клипе под нативным барьером.
 * Аргументы описаны в перечислении. Вернуть статус операции без результата. */
FVM_Result simple(FVM_Object &clip, Operation op, double a, double b, double c, double d, double e, double f);
}
#endif
