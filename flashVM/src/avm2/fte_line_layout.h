/* Copyright (c) 2026 bhgv
 * [GC:] EN: Detached first-line composition for native FTE TextLine adapters.
 * RU: Независимая компоновка первой строки для нативных адаптеров FTE TextLine.
 */
#ifndef FVM_AVM2_FTE_LINE_LAYOUT_H
#define FVM_AVM2_FTE_LINE_LAYOUT_H
#include "flashvm/value.h"
#include "flashvm/path.h"

#ifdef __cplusplus
extern "C" {
#endif

struct FVM_AVM2Movie;
typedef struct FVM_FTEPaintTable FVM_FTEPaintTable; /* Owned styled paths / Свои цветовые контуры. */


/* EN: Success outcomes, distinct from native failures.
 * RU: Результаты успешного вызова, отдельно от нативных ошибок. */
typedef enum FVM_FTELineResult
{
    FVM_FTE_LINE_SUCCESS,             /* One composed line / Скомпонована строка. */
    FVM_FTE_LINE_COMPLETE,            /* No remaining text / Текст закончился. */
    FVM_FTE_LINE_INSUFFICIENT_WIDTH   /* No line fits / Строка не помещается. */
} FVM_FTELineResult;


/* EN: Detached result: no managed edges or references to layouts or font faces.
 * RU: Независимый результат: без управляемых ссылок на раскладки или шрифты. */
typedef struct FVM_FTELineLayout
{
    FVM_FTELineResult outcome; /* Creation status / Результат создания. */
    size_t begin;             /* UTF-16 start in the leaf / Начало UTF-16 в листе. */
    size_t length;            /* UTF-16 consumed, including hard breaks / Длина с переводом строки. */
    double specified_width;   /* Requested width, px / Запрошенная ширина, px. */
    double advance;           /* Logical width incl. spaces / Логическая ширина с пробелами. */
    double ascent;            /* Above roman baseline / Выше латинской базовой линии. */
    double descent;           /* Below roman baseline / Ниже латинской базовой линии. */
    double leading;           /* Recommended extra spacing / Рекомендуемый интервал. */
    unsigned long color;      /* 24-bit RGB / 24-битный RGB. */
    double alpha;             /* Opacity in [0,1] / Непрозрачность в [0,1]. */
    int has_tabs;             /* A consumed U+0009 / В строке присутствует U+0009. */
    FVM_Path *path;           /* Owned aggregate outlines, baseline y=0 / Свой общий контур, y=0. */
    FVM_FTEPaintTable *paints; /* Optional owned paint runs / Свои цветовые участки, если нужны. */
    double unjustified_advance; /* Logical width before expansion / Логическая ширина до растяжения. */
} FVM_FTELineLayout;


/* [GC:] EN: Compose one line starting at a UTF-16 scalar boundary of the rooted
 * TextElement or styled GroupElement in movie's context, on its owner
 * thread. Explicit locked formats with common shaping policy
 * required. Horizontal roman baseline, LTR simple levels, common/none optional
 * ligatures, kerning on/off, zero tracking/shifts, default 36 px tab interval.
 * Width in [0,1000000], fit=1 permits first oversized grapheme; fit=0 rejects it.
 * No graph mutations or guest callbacks. Success publishes out; SUCCESS owns
 * path (even if empty) and optional paints. Release both with
 * fvm_fte_line_layout_dispose. COMPLETE or INSUFFICIENT_WIDTH have null handles.
 * Supply unused output storage, no existing owned handles. Nonempty unsupported style, unpaired surrogate, missing face,
 * resource/work limits propagate as native failures, out unchanged.
 * RU: Скомпоновать строку от границы скаляра UTF-16 удерживаемого TextElement
 * или стилизованного GroupElement в контексте movie и потоке владельца. Нужен
 * явные заблокированные форматы с общей политикой шейпинга.
 * Горизонтальная латинская базовая линия, простые уровни LTR, common/none
 * лигатуры, кернинг on/off, нулевые трекинг/смещение, шаг табуляции 36 px.
 * Ширина [0,1000000], fit=1 допускает первый слишком широкий графемный
 * кластер; fit=0 отклоняет. Без изменений графа и гостевых вызовов.
 * При успехе SUCCESS владеет path (даже пустым) и возможным paints.
 * Освобождать оба через fvm_fte_line_layout_dispose; COMPLETE/INSUFFICIENT_WIDTH
 * имеют null-дескрипторы. Передавать свободную выходную память.
 * Ошибки неподдержанного стиля, одиночного суррогата, отсутствия шрифта,
 * лимитов работы/ресурсов передаются, out неизменен. */
FVM_Result fvm_fte_compose_line(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, FVM_FTELineLayout *out);


/* EN: Borrow one paint run in scene order. The path is valid until disposal;
 * color is RGB, alpha [0,1]. A single-paint layout exposes its aggregate path.
 * RU: Заимствовать цветовой участок в порядке сцены. Контур действителен до
 * освобождения; color — RGB, alpha [0,1]. Один цвет использует общий контур. */
typedef struct FVM_FTEPaint
{
    const FVM_Path *path; /* Borrowed outlines / Заимствованные контуры. */
    unsigned long color; /* 24-bit RGB / 24-битный RGB. */
    double alpha;        /* Opacity / Непрозрачность. */
} FVM_FTEPaint;


/* EN: Count paint runs in a successful snapshot, or zero for null/no line.
 * RU: Число цветовых участков снимка или ноль при null/отсутствии строки. */
size_t fvm_fte_line_paint_count(const FVM_FTELineLayout *line);


/* EN: Copy borrowed paint view at index; bad input leaves out unchanged.
 * RU: Скопировать заимствованный участок index; при ошибке out неизменен. */
FVM_Result fvm_fte_line_paint(const FVM_FTELineLayout *line, size_t index, FVM_FTEPaint *out);


/* EN: Destroy owned path/table and clear handles; null and repeated calls allowed.
 * No context required, no concurrent readers during disposal.
 * RU: Освободить контур/таблицу и обнулить дескрипторы; разрешены null и повторный
 * вызов. Контекст не нужен, при освобождении не должно быть читателей. */
void fvm_fte_line_layout_dispose(FVM_FTELineLayout *line);

#ifdef __cplusplus
}
#endif
#endif
