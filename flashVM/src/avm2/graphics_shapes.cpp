/* Copyright (c) 2026 bhgv
 * EN: Append rectangular and rounded primitive shapes to the retained MovieClip pen.
 * RU: Добавлять прямоугольные и скруглённые фигуры в сохраняемый контур MovieClip.
 */
#include "graphics.hpp"
#include "graphics_numeric.hpp"
#include "host_bindings.hpp"
#include "abc_ids.h"
#include <new>
#include "core_members.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/movieclip_path_hull.hpp"
#include <algorithm>
#include <cmath>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const double PiOverFour = 0.78539816339744830962; /* Angle between adjacent arc endpoints. */
const double ArcScale = 1.08239220029239396880;  /* Secant of the arc half angle. */
const size_t RectCommandLimit = 13;              /* Move, four sides and eight rounded arcs. */


/* EN: One local-space path verb and its endpoint and control point.
 * RU: Одна команда контура, её конечная и контрольная точки. */
struct Command
{
    double x;        /* End point X. */
    double y;        /* End point Y. */
    double cx;       /* Quadratic control X. */
    double cy;       /* Quadratic control Y. */
    bool move;       /* Start a new subpath. */
    bool quadratic;  /* A quadratic curve instead of a line. */
};


/* EN: Stage geometry before touching the drawing state.
 * RU: Подготовить геометрию до изменения состояния рисования. */
class Plan
{
    Command commands_[RectCommandLimit]; /* Fixed storage for the largest primitive. */
    size_t count_;                     /* Active prefix of commands_. */

  public:

    /* EN: Prepare empty command storage. / RU: Подготовить пустое хранилище команд. */
    Plan() : count_(0)
    {
    }

    /* EN: Append a move or line. / RU: Добавить перемещение или прямую. */
    void point(double x, double y, bool move = false)
    {
        const Command command = {x, y, 0, 0, move, false};
        commands_[count_++] = command;
    }

    /* EN: Append one eighth of an ellipse ending at the specified point.
     * RU: Добавить одну восьмую эллипса с указанной конечной точкой. */
    void arc(double x, double y, double rx, double ry, unsigned int step, double end_x, double end_y)
    {
        const double middle = PiOverFour * (static_cast<double>(step) - 0.5);
        const Command command = {end_x, end_y, x + rx * ArcScale * std::cos(middle),
            y + ry * ArcScale * std::sin(middle), false, true};
        commands_[count_++] = command;
    }

    /* EN: Fill the plan with a four-sided polygon.
     * RU: Заполнить план четырёхсторонним многоугольником. */
    void rect(double left, double top, double right, double bottom)
    {
        point(left, top, true);
        point(right, top);
        point(right, bottom);
        point(left, bottom);
        point(left, top);
    }

    /* EN: Use eight quadratic arcs for a closed ellipse.
     * RU: Собрать замкнутый эллипс из восьми квадратичных дуг. */
    void ellipse(double x, double y, double rx, double ry)
    {
        point(x + rx, y, true);
        for (unsigned int step = 1; step <= 8; ++step)
        {
            const double angle = PiOverFour * step;
            const double end_x = step == 8 ? x + rx : x + rx * std::cos(angle);
            const double end_y = step == 8 ? y : y + ry * std::sin(angle);
            arc(x, y, rx, ry, step, end_x, end_y);
        }
    }

    /* EN: Add straight sides and two arcs per rounded corner.
     * RU: Добавить прямые стороны и по две дуги для каждого скругления. */
    void rounded(double left, double top, double right, double bottom, double rx, double ry)
    {
        rx = std::min(rx, (right - left) / 2);
        ry = std::min(ry, (bottom - top) / 2);
        if (rx == 0 || ry == 0)
        {
            rect(left, top, right, bottom);
            return;
        }
        const double x[] = {right - rx, right - rx, left + rx, left + rx};
        const double y[] = {top + ry, bottom - ry, bottom - ry, top + ry};
        point(left + rx, top, true);
        for (unsigned int corner = 0; corner < 4; ++corner)
        {
            const unsigned int start = 6 + corner * 2;
            point(x[corner] + rx * std::cos(PiOverFour * start), y[corner] + ry * std::sin(PiOverFour * start));
            for (unsigned int step = start + 1; step <= start + 2; ++step)
            {
                const double angle = PiOverFour * step;
                const double end_x = step == 14 ? left + rx : x[corner] + rx * std::cos(angle);
                const double end_y = step == 14 ? top : y[corner] + ry * std::sin(angle);
                arc(x[corner], y[corner], rx, ry, step, end_x, end_y);
            }
        }
    }

    /* EN: Draw four independent corners. Clip each radius along each axis and
     * start and end at the diagonal of the bottom-right corner as Player 9 does.
     * RU: Построить четыре независимых скругления. Ограничить радиус по каждой
     * оси и замкнуть контур на диагонали правого нижнего угла, как Player 9. */
    void complex_round_rect(double left, double top, double width, double height,
                            double top_left, double top_right, double bottom_left, double bottom_right)
    {
        const double right = left + width, bottom = top + height;
        const double radius[] = {bottom_right, bottom_left, top_left, top_right};
        double x[4], y[4], rx[4], ry[4];
        for (size_t corner = 0; corner < 4; ++corner)
        {
            rx[corner] = std::min(radius[corner], width / 2);
            ry[corner] = std::min(radius[corner], height / 2);
            const bool on_right = corner == 0 || corner == 3;
            const bool on_bottom = corner < 2;
            x[corner] = on_right ? right - rx[corner] : left + rx[corner];
            y[corner] = on_bottom ? bottom - ry[corner] : top + ry[corner];
        }
        const double start_x = x[0] + rx[0] * std::cos(PiOverFour);
        const double start_y = y[0] + ry[0] * std::sin(PiOverFour);
        point(start_x, start_y, true);
        arc(x[0], y[0], rx[0], ry[0], 2, x[0], bottom);
        const double side_x[] = {0, x[1], left, x[3]};
        const double side_y[] = {0, bottom, y[2], top};
        const double end_x[] = {0, left, x[2], right};
        const double end_y[] = {0, y[1], top, y[3]};
        for (unsigned int corner = 1; corner < 4; ++corner)
        {
            point(side_x[corner], side_y[corner]);
            const unsigned int step = 2 * corner + 1;
            const double angle = PiOverFour * step;
            arc(x[corner], y[corner], rx[corner], ry[corner], step,
                x[corner] + rx[corner] * std::cos(angle), y[corner] + ry[corner] * std::sin(angle));
            arc(x[corner], y[corner], rx[corner], ry[corner], step + 1, end_x[corner], end_y[corner]);
        }
        point(right, y[0]);
        arc(x[0], y[0], rx[0], ry[0], 9, start_x, start_y);
    }

    /* EN: Check all planned points before any clip mutation.
     * RU: Проверить все точки плана до первого изменения клипа. */
    bool valid() const
    {
        for (size_t i = 0; i < count_; ++i)
        {
            const Command &c = commands_[i];
            if (!(std::fabs(c.x) <= FVM_MOVIECLIP_MAX_DRAW_COORDINATE &&
                  std::fabs(c.y) <= FVM_MOVIECLIP_MAX_DRAW_COORDINATE &&
                  std::fabs(c.cx) <= FVM_MOVIECLIP_MAX_DRAW_COORDINATE &&
                  std::fabs(c.cy) <= FVM_MOVIECLIP_MAX_DRAW_COORDINATE))
            {
                return false;
            }
        }
        return true;
    }

    /* EN: Send the verified plan to the shared native Move, Line and Curve operations.
     * RU: Передать проверенный план общим нативным операциям перемещения, прямой и кривой. */
    FVM_Result apply(FVM_Object &clip, FVM_Object &data, FVM_Object &paths, FVM_Value *out) const
    {
        for (size_t i = 0; i < count_; ++i)
        {
            const Command &c = commands_[i];
            if (!out)
            {
                const fvm_pen::Operation verb = c.quadratic ? fvm_pen::Quadratic : c.move ? fvm_pen::Move : fvm_pen::Line;
                const FVM_Result status = fvm_pen::append(data, paths, verb,
                    c.quadratic ? c.cx : c.x, c.quadratic ? c.cy : c.y, c.x, c.y, 0, 0);
                if (status != FVM_OK)
                {
                    return status;
                }
                continue;
            }
            const unsigned int at = c.quadratic ? 2 : 0;
            FVM_Value values[4];
            fvm_value_number(values, c.cx);
            fvm_value_number(values + 1, c.cy);
            fvm_value_number(values + at, c.x);
            fvm_value_number(values + at + 1, c.y);
            const FVM_Result status = call_native_pen(clip, c.quadratic ? "curveTo" : c.move ? "moveTo" : "lineTo", at + 2, values, *out);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        return FVM_OK;
    }
};


/* [GC:] EN: Restore the previous cursor and remove appended commands on failure.
 * RU: Восстановить прежний курсор и убрать добавленные команды при ошибке. */
FVM_Result append_plan(FVM_Object &clip, const Plan &plan, FVM_Value *out)
{
    FVM_NativeCallGuard guard(clip.owner);
    FVM_Object *data = 0, *paths = 0;
    if (state(&clip, data) != FVM_OK || private_object(data, "paths", paths) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Properties::iterator active = data->properties.find("active");
    Properties::iterator x = data->properties.find("cx");
    Properties::iterator y = data->properties.find("cy");
    if (active == data->properties.end() || x == data->properties.end() || y == data->properties.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value old = active->second, old_x = x->second, old_y = y->second;
    FVM_Object *commands = 0;
    if (old.type == FVM_VALUE_OBJECT && private_object(old.object, "commands", commands) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t path_count = paths->indexed.size();
    const size_t command_count = commands ? commands->indexed.size() : 0;
    const fvm_movieclip_path::Hull *saved = commands ? fvm_movieclip_path::retained_hull(*commands) : 0;
    const fvm_movieclip_path::Hull old_hull = saved ? *saved : fvm_movieclip_path::Hull();
    FVM_Result status;
    try
    {
        status = plan.apply(clip, *data, *paths, out);
    }
    catch (const std::bad_alloc &)
    {
        status = FVM_OUT_OF_MEMORY;
    }
    if (status != FVM_OK)
    {
        while (commands && commands->indexed.size() > command_count)
        {
            commands->indexed.erase(static_cast<unsigned long>(commands->indexed.size() - 1));
        }
        if (saved)
        {
            fvm_movieclip_path::restore_hull(*commands, old_hull);
        }
        while (paths->indexed.size() > path_count)
        {
            paths->indexed.erase(static_cast<unsigned long>(paths->indexed.size() - 1));
        }
        active->second = old;
        x->second = old_x;
        y->second = old_y;
    }
    return status;
}


/* [GC:] EN: Plan once using raw geometry. A non-null out selects the ordinary
 * callback route for replaced prototype methods. No change precedes valid().
 * RU: Один раз собрать план из чисел. Ненулевой out выбирает обычный вызов
 * для заменённых методов прототипа. До valid() изменений нет. */
FVM_Result apply_shape(FVM_Object &clip, fvm_pen::Operation op, double x, double y, double width,
                       double height, double rx, double ry, double r2, double r3, FVM_Value *out)
{
    Plan plan;
    switch (op)
    {
    case fvm_pen::Circle:
        plan.ellipse(x, y, std::fabs(width), std::fabs(width));
        break;
    case fvm_pen::Ellipse:
        plan.ellipse(x + width / 2, y + height / 2, std::fabs(width) / 2, std::fabs(height) / 2);
        break;
    case fvm_pen::Corners:
        plan.complex_round_rect(x, y, width, height, rx, ry, r2, r3);
        break;
    case fvm_pen::Rounded:
        plan.rounded(std::min(x, x + width), std::min(y, y + height),
            std::max(x, x + width), std::max(y, y + height), std::fabs(rx) / 2, std::fabs(ry) / 2);
        break;
    case fvm_pen::Rectangle:
        plan.rect(x, y, x + width, y + height);
        break;
    default:
        return FVM_INVALID_ARGUMENT;
    }
    return plan.valid() ? append_plan(clip, plan, out) : FVM_INVALID_ARGUMENT;
}
}


/* [GC:] EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result draw_graphics_shape(FVM_Object &clip, const FVM_Value &key, const FVM_Value *args, FVM_Value &out)
{
    const fvm_pen::Operation op = core_name(key, "drawCircle") ? fvm_pen::Circle :
        core_name(key, "drawEllipse") ? fvm_pen::Ellipse :
        core_name(key, "drawRoundRectComplex") ? fvm_pen::Corners :
        core_name(key, "drawRoundRect") ? fvm_pen::Rounded : fvm_pen::Rectangle;
    const bool rounded = op == fvm_pen::Rounded || op == fvm_pen::Corners;
    return apply_shape(clip, op, args[0].number, args[1].number, args[2].number,
        op == fvm_pen::Circle ? 0 : args[3].number, rounded ? args[4].number : 0, rounded ? args[5].number : 0,
        op == fvm_pen::Corners ? args[6].number : 0, op == fvm_pen::Corners ? args[7].number : 0, &out);
}


/* [GC:] EN/RU: See graphics_numeric.hpp. / См. graphics_numeric.hpp. */
FVM_Result numeric_graphics(FVM_Object &clip, fvm_pen::Operation op, double a, double b,
                            double c, double d, double e, double f, double g, double h)
{
    if (op < fvm_pen::Rectangle)
    {
        FVM_NativeCallGuard guard(clip.owner);
        return fvm_pen::simple(clip, op, a, b, c, d, e, f);
    }
    const FVM_Result status = apply_shape(clip, op, a, b, c, d, e, f, g, h, 0);
    return status == FVM_INVALID_ARGUMENT ?
        raise_error(clip.owner, NativeArgumentError, "Invalid Graphics shape", FVM_AVM2_GRAPHICS_COORDINATE_ERROR) : status;
}
}
