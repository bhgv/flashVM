/* Copyright (c) 2026 bhgv
 * EN: Renderer-independent packed finite float grid execution.
 * RU: Независимое от рендерера исполнение конечной float-сетки.
 */
#ifndef FVM_PBJ_GRID_H
#define FVM_PBJ_GRID_H
#include "flashvm/pbj_float.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_PBJ_GRID_NO_COORDINATE ((size_t)-1) /* EN: Uniform-only input; RU: только постоянные входы. */


/* EN: Grid geometry and optional two adjacent coordinate input cells.
 * Coordinates are origin + index * step. Caller chooses the convention.
 * RU: Геометрия сетки и необязательные две соседние ячейки координат.
 * Координаты origin + index * step. Соглашение выбирает вызывающий.
 */
typedef struct FVM_PbjFloatGrid {
    size_t width;           /* EN: Samples per row; RU: отсчётов в строке. */
    size_t height;          /* EN: Rows; RU: строк. */
    size_t coordinate;      /* EN: X then Y input cell, or sentinel; RU: ячейка X, затем Y, либо маркер. */
    double origin_x;        /* EN: First X; RU: начальная X. */
    double origin_y;        /* EN: First Y; RU: начальная Y. */
    double step_x;          /* EN: X increment; RU: шаг X. */
    double step_y;          /* EN: Y increment; RU: шаг Y. */
} FVM_PbjFloatGrid;


/* EN: Called before each sample, with count already completed. Return OK
 * to proceed or another result to stop. May account for work/cancellation.
 * Must not mutate or release the plan, grid or buffers during the run.
 * RU: Вызывается до каждого отсчёта с числом завершённых. OK продолжает,
 * другой статус останавливает. Может учитывать работу/отмену.
 * Не изменять и не освобождать plan, grid и буферы во время исполнения.
 */
typedef FVM_Result (*FVM_PbjGridPoll)(void *opaque, size_t completed, size_t total);


/* EN: Execute a row-major packed grid using plan, uniform inputs and optional
 * coordinates. Positive dimensions and exact output_count (width*height*
 * plan output arity) required; all products checked. Snapshot inputs before
 * writing output. Each successful sample is committed; on failure the
 * unfinished suffix is untouched. *completed (optional) counts committed
 * samples; unchanged on invalid shape/count arguments. No allocation.
 * Callers requiring whole-target transactions pass a private staging buffer.
 * RU: Исполнить упакованную сетку по строкам по plan, постоянным входам и
 * необязательным координатам. Положительные размеры и точный output_count
 * (width*height*арность выхода), все произведения проверяются. Снимок
 * входов до записи. Успешный отсчёт записывается; при ошибке остаток
 * не меняется. Необязательный completed — число записанных отсчётов,
 * неизменен при неверных размерах/количествах. Без выделения памяти.
 * Для транзакции всего результата передать частный промежуточный буфер.
 */
FVM_API FVM_Result fvm_pbj_float_grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const float *input, size_t input_count,
    float *output, size_t output_count, FVM_PbjGridPoll poll, void *opaque,
    size_t *completed);

#ifdef __cplusplus
}
#endif
#endif
