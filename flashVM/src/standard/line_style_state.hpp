/* Copyright (c) 2026 bhgv
 * EN: Shared raw line selectors and retained pen state, without script calls.
 * RU: Общие селекторы и сохранённое состояние пера, без вызова скрипта.
 */
#ifndef FVM_LINE_STYLE_STATE_HPP
#define FVM_LINE_STYLE_STATE_HPP
#include "../core/runtime.hpp"
#include "../render/stroke_constants.h"

struct FVM_LineStyle
{
    bool enabled;       /* EN: Draw strokes. / RU: Рисовать обводку. */
    double width;       /* EN: Thickness in local pixels. / RU: Толщина в локальных пикселях. */
    unsigned long rgb;  /* EN: Packed RGB. / RU: Упакованный RGB. */
    double alpha;       /* EN: Opacity in percent. / RU: Прозрачность в процентах. */
    unsigned cap;       /* EN: Symmetric cap. / RU: Симметричный торец. */
    unsigned join;      /* EN: Join selector. / RU: Тип соединения. */
    unsigned scale;     /* EN: Thickness scaling. / RU: Масштабирование толщины. */
    bool hint;          /* EN: Pixel hinting. / RU: Привязка к пикселям. */
    double miter;       /* EN: Limit in stroke widths. / RU: Предел в толщинах линии. */

    FVM_LineStyle() : enabled(false), width(0), rgb(0), alpha(100),
        cap(FVM_STROKE_CAP_ROUND), join(FVM_STROKE_JOIN_ROUND),
        scale(FVM_STROKE_SCALE_NORMAL), hint(false), miter(FVM_STROKE_MITER_DEFAULT_LIMIT)
    {
    }
};

/* EN: Decode a single already-coerced option from lineStyle's argument order.
 * RU: Декодировать один приведённый параметр в порядке аргументов lineStyle. */
FVM_Result fvm_line_selector(unsigned index, const FVM_Value &value, FVM_LineStyle &style);

/* [GC:] EN: Atomically replace just the current stroke; keep existing paths/fill.
 * RU: Атомарно заменить только текущую обводку, сохраняя пути и заливку. */
void fvm_movieclip_line_style(FVM_Object &data, const FVM_LineStyle &style);
#endif
