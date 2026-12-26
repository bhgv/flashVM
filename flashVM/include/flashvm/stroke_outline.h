/* Copyright (c) 2026 bhgv
 * EN: Backend-independent local stroke coverage geometry.
 * RU: Локальная геометрия покрытия обводок без зависимости от backend.
 */
#ifndef FLASHVM_STROKE_OUTLINE_H
#define FLASHVM_STROKE_OUTLINE_H
#include "flashvm/path.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* EN: Match the SWF LINESTYLE2 selector values.
 * RU: Соответствуют значениям селекторов SWF LINESTYLE2. */
typedef enum FVM_PathStrokeCap
{
    FVM_PATH_STROKE_CAP_ROUND = 0,
    FVM_PATH_STROKE_CAP_BUTT = 1,
    FVM_PATH_STROKE_CAP_SQUARE = 2
} FVM_PathStrokeCap;

typedef enum FVM_PathStrokeJoin
{
    FVM_PATH_STROKE_JOIN_ROUND = 0,
    FVM_PATH_STROKE_JOIN_BEVEL = 1,
    FVM_PATH_STROKE_JOIN_MITER = 2
} FVM_PathStrokeJoin;

#define FVM_PATH_STROKE_OUTLINE_MAX_WORK 262144UL

/* EN: Build closed, consistently oriented coverage polygons from a local
 * centerline. Fill the returned owned path with the nonzero winding rule,
 * never stroke it again. Overlapping polygons form a union, not repeated
 * alpha blends. Width > 0 and <= 4096; miter limit in [1,255.99609375].
 * Tolerance (1e-6..1 local pixel) bounds curve and circular-arc approximation;
 * max_work (1..MAX_WORK) bounds subdivision and output commands.
 * Isolated points produce no coverage. No input changes, no output assignment
 * on error; FVM_UNSUPPORTED on exhausted work.
 * RU: Построить замкнутые однонаправленные полигоны покрытия из локальной
 * осевой линии. Полученный собственный путь заливать по правилу nonzero,
 * не обводить повторно. Перекрытия образуют объединение, а не многократное
 * наложение alpha. Width > 0 и <= 4096; miter limit в [1,255.99609375].
 * Tolerance (1e-6..1 локальный пиксель) — допуск кривых и дуг;
 * max_work (1..MAX_WORK) ограничивает разбиение и команды.
 * Одиночные точки не дают покрытия. При ошибке вход и out неизменны;
 * при исчерпании бюджета — FVM_UNSUPPORTED. */
FVM_API FVM_Result fvm_path_stroke_outline(const FVM_Path *centerline, double width,
    unsigned start_cap, unsigned end_cap, unsigned join, double miter_limit,
    double tolerance, unsigned long max_work, FVM_Path **out);

#ifdef __cplusplus
}
#endif
#endif
