/* Copyright (c) 2026 bhgv
 * EN: Carry the two independent cap styles through a stroke operation.
 * RU: Хранить независимые формы обоих торцов при обработке штриха.
 */
#ifndef FVM_RENDER_STROKE_CAPS_HPP
#define FVM_RENDER_STROKE_CAPS_HPP /* Private stroke-cap representation. */
#include "stroke_constants.h"


/* EN: Caps at the start and end of an open contour, in path order.
 * RU: Торцы начала и конца открытого контура в порядке обхода. */
struct FVM_StrokeCaps
{
    unsigned start; /* Style at the first endpoint. */
    unsigned end;   /* Style at the last endpoint. */


    /* EN: A single cap style applies to both endpoints of a legacy or script path.
     * RU: Один стиль применяется к обоим торцам прежнего или скриптового пути. */
    FVM_StrokeCaps(unsigned style = FVM_STROKE_CAP_ROUND) : start(style), end(style)
    {
    }


    /* EN: Hold the independent first and last selectors from an authored stroke.
     * RU: Сохранить независимые селекторы первого и последнего торцов из SWF. */
    FVM_StrokeCaps(unsigned first, unsigned last) : start(first), end(last)
    {
    }


    /* EN: Check both selectors before consuming the stroke geometry.
     * RU: Проверить оба селектора перед обработкой геометрии штриха. */
    bool valid() const
    {
        return start <= FVM_STROKE_CAP_SQUARE && end <= FVM_STROKE_CAP_SQUARE;
    }
};

namespace fvm_stroke
{


/* EN: Bound stroke reach from the centerline, including both caps and the outer joins.
 * RU: Ограничить вылет от оси обводки с учётом обоих торцов и внешних стыков. */
inline double max_reach(double radius, FVM_StrokeCaps caps, unsigned join, double miter_limit)
{
    if (join == FVM_STROKE_JOIN_MITER)
    {
        /* EN: Add one perpendicular half width to the clipped tip's distance.
         * RU: Добавить к расстоянию до среза половину ширины по перпендикуляру. */
        return radius * (miter_limit + 1);
    }
    if (caps.start == FVM_STROKE_CAP_SQUARE || caps.end == FVM_STROKE_CAP_SQUARE)
    {
        return 2 * radius;
    }
    return radius;
}
}
#endif
