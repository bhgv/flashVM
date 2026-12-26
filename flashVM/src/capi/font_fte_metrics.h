/* Copyright (c) 2026 bhgv
 * EN: Internal C90 design metrics for FTE, copied from an existing font handle.
 * RU: Внутренние метрики FTE на C90, копируемые из существующего дескриптора шрифта.
 */
#ifndef FVM_FONT_FTE_METRICS_H
#define FVM_FONT_FTE_METRICS_H
#include "flashvm/font.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Scalar snapshot in pixels (y down), except dimensionless size ratios.
 * Unknown optional measurements contain NaN, not a guessed value.
 * RU: Снимок в пикселях (y вниз), кроме безразмерных коэффициентов.
 * Неизвестные необязательные измерения содержат NaN, а не догадку. */
typedef struct FVM_FTEFontMetrics
{
    double em_y;                 /* Roman-baseline origin / Начало от базовой линии. */
    double em_size;              /* Em-square extent / Размер квадрата em. */
    double strikethrough_offset; /* Bar center / Центр зачёркивания. */
    double strikethrough_size;   /* Full thickness / Толщина зачёркивания. */
    double underline_offset;     /* Bar center / Центр подчёркивания. */
    double underline_size;       /* Full thickness / Толщина подчёркивания. */
    double subscript_offset;     /* Position / Положение нижнего индекса. */
    double subscript_scale;      /* Size ratio / Масштаб нижнего индекса. */
    double superscript_offset;   /* Position / Положение верхнего индекса. */
    double superscript_scale;    /* Size ratio / Масштаб верхнего индекса. */
    double line_gap;             /* Design line gap / Межстрочный промежуток. */
} FVM_FTEFontMetrics;


/* EN: Borrow font on its owner thread. Scale design data to pixels in [0,4096].
 * Write out only on success; missing optional metrics are NaN. No VM or GC calls.
 * Invalid parameters -> INVALID_ARGUMENT; unavailable scalable face -> UNSUPPORTED.
 * RU: Заимствовать шрифт в потоке владельца. Масштабировать метрики к [0,4096] px.
 * Записать out только при успехе; не заданные метрики — NaN. Без VM/GC.
 * Неверные параметры -> INVALID_ARGUMENT; нет контурного шрифта -> UNSUPPORTED. */
FVM_Result fvm_font_fte_metrics(const FVM_Font *font, double pixels, FVM_FTEFontMetrics *out);

#ifdef __cplusplus
}
#endif
#endif
