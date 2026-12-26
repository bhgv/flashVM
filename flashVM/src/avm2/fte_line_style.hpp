/* Copyright (c) 2026 bhgv
 * EN: Parameters admitted by the initial horizontal FTE composition profile.
 * RU: Параметры первого профиля горизонтальной компоновки FTE.
 */
#ifndef FVM_AVM2_FTE_LINE_STYLE_HPP
#define FVM_AVM2_FTE_LINE_STYLE_HPP
#include "fte_font_request.h"

namespace fvm_avm2
{


/* EN: Validated parameters borrowed from an explicit style for one call.
 * RU: Проверенные параметры явного стиля для одного вызова. */
struct FTELineStyle
{
    FVM_FTEFaceRequest face; /* Exact face request / Точный запрос шрифта. */
    unsigned int flags;     /* Shaping flags / Флаги шейпинга. */
    unsigned long color;    /* Fill RGB / Цвет заливки. */
    double alpha;           /* Fill opacity / Непрозрачность заливки. */
    char language[65];      /* Terminated locale / Завершённая строка локали. */
};


/* [GC:] EN: Borrow rooted element, reject any geometry we cannot compose yet.
 * No allocations or script invocation; style valid only on success.
 * RU: Заимствовать удерживаемый элемент, отклонить неподдерживаемую геометрию.
 * Без аллокаций и вызовов скрипта; style действителен только при успехе. */
FVM_Result fte_line_style(FVM_Context *context, FVM_Object &element, FTELineStyle &style);
}
#endif
