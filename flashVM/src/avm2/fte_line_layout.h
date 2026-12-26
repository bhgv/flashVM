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
    FVM_Path *path;           /* Owned outlines at y=0 baseline / Свой контур с базовой линией y=0. */
} FVM_FTELineLayout;


/* [GC:] EN: Compose one line starting at a UTF-16 scalar boundary of the rooted
 * TextElement or homogeneous GroupElement in movie's context, on its owner
 * thread. Shared explicit locked format
 * required. Horizontal roman baseline, LTR simple levels, common/none optional
 * ligatures, kerning on/off, zero tracking/shifts, default 36 px tab interval.
 * Width in [0,1000000], fit=1 permits first oversized grapheme; fit=0 rejects it.
 * No graph mutations or guest callbacks. Success publishes out; SUCCESS owns
 * path (even if empty), caller destroys with fvm_path_destroy; COMPLETE or
 * INSUFFICIENT_WIDTH have null path. Supply unused output storage, no existing
 * owned path. Nonempty unsupported style, unpaired surrogate, missing face,
 * resource/work limits propagate as native failures, out unchanged.
 * RU: Скомпоновать строку от границы скаляра UTF-16 удерживаемого TextElement
 * или однородного GroupElement в контексте movie и потоке владельца. Нужен
 * общий явный заблокированный формат.
 * Горизонтальная латинская базовая линия, простые уровни LTR, common/none
 * лигатуры, кернинг on/off, нулевые трекинг/смещение, шаг табуляции 36 px.
 * Ширина [0,1000000], fit=1 допускает первый слишком широкий графемный
 * кластер; fit=0 отклоняет. Без изменений графа и гостевых вызовов.
 * При успехе записать out; SUCCESS владеет path (даже пустым), освобождать
 * fvm_path_destroy; COMPLETE/INSUFFICIENT_WIDTH имеют null path. Передавать
 * свободную выходную память без существующего владельца контура.
 * Ошибки неподдержанного стиля, одиночного суррогата, отсутствия шрифта,
 * лимитов работы/ресурсов передаются, out неизменен. */
FVM_Result fvm_fte_compose_line(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, FVM_FTELineLayout *out);

#ifdef __cplusplus
}
#endif
#endif
