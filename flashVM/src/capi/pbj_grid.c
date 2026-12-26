/* Copyright (c) 2026 bhgv
 * EN: Common bounded grid traversal over the finite float C executor.
 * RU: Общий ограниченный обход сетки поверх C-исполнителя конечных float.
 */
#include <float.h>
#include "flashvm/pbj_grid.h"
#include "pbj_float_private.h"


/* EN: Reject nonfinite or unrepresentable coordinate before conversion.
 * RU: Отклонить неконечную/непредставимую координату до преобразования.
 */
static int grid_coordinate(double origin, double step, size_t index, float *out)
{
    double value;

    value = origin + step * (double)index;
    if (!(value >= -FLT_MAX && value <= FLT_MAX)) {
        return 0;
    }
    *out = (float)value;
    return 1;
}


/* EN: Validate all dimensions, capacities and coordinate cell indices before
 * committing a sample. Return exact number of samples in total.
 * RU: Проверить размеры, ёмкости и индексы координат до записи отсчёта.
 * Вернуть точное число отсчётов в total.
 */
static int grid_shape(const FVM_PbjFloatPlan *plan, const FVM_PbjFloatGrid *grid,
                      const float *input, size_t input_count, float *output,
                      size_t output_count, size_t *total)
{
    size_t samples;

    if (plan == NULL || grid == NULL || output == NULL ||
        input_count != plan->info.input_count ||
        (input_count != 0 && input == NULL) ||
        grid->width == 0 || grid->height == 0 ||
        grid->width > (size_t)-1 / grid->height) {
        return 0;
    }
    samples = grid->width * grid->height;
    if (plan->info.output_count == 0 ||
        samples > (size_t)-1 / plan->info.output_count ||
        samples * plan->info.output_count != output_count ||
        output_count > (size_t)-1 / sizeof(float)) {
        return 0;
    }
    if (grid->coordinate != FVM_PBJ_GRID_NO_COORDINATE &&
        (input_count < 2 || grid->coordinate > input_count - 2)) {
        return 0;
    }
    *total = samples;
    return 1;
}


/* EN/RU: See pbj_sample_plan.h. / См. pbj_sample_plan.h. */
FVM_Result fvm_pbj_float_grid_run_sampled(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const float *input, size_t input_count,
    FVM_PbjSampleFunction sample_fn, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed)
{
    float values[FVM_PBJ_FLOAT_INPUTS];
    size_t total;
    size_t sample;
    size_t i;
    size_t x;
    size_t y;
    FVM_Result status;

    if (!grid_shape(plan, grid, input, input_count, output, output_count, &total)) {
        return FVM_INVALID_ARGUMENT;
    }
    if (plan->texture_count != 0 && sample_fn == NULL) {
        return FVM_UNSUPPORTED;
    }
    for (i = 0; i < input_count; ++i) {
        values[i] = input[i];
    }
    if (completed != NULL) {
        *completed = 0;
    }
    for (sample = 0; sample < total; ++sample) {
        if (poll != NULL) {
            status = poll(poll_opaque, sample, total);
            if (status != FVM_OK) {
                return status;
            }
        }
        if (grid->coordinate != FVM_PBJ_GRID_NO_COORDINATE) {
            x = sample % grid->width;
            y = sample / grid->width;
            if (!grid_coordinate(grid->origin_x, grid->step_x, x, &values[grid->coordinate]) ||
                !grid_coordinate(grid->origin_y, grid->step_y, y, &values[grid->coordinate + 1])) {
                return FVM_ERROR;
            }
        }
        status = fvm_pbj_float_plan_run_sampled(plan, values, input_count, sample_fn, sample_opaque,
            output + sample * plan->info.output_count, plan->info.output_count);
        if (status != FVM_OK) {
            return status;
        }
        if (completed != NULL) {
            *completed = sample + 1;
        }
    }
    return FVM_OK;
}


/* EN/RU: See pbj_grid.h. / См. pbj_grid.h. */
FVM_Result fvm_pbj_float_grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const float *input, size_t input_count,
    float *output, size_t output_count, FVM_PbjGridPoll poll, void *opaque,
    size_t *completed)
{
    return fvm_pbj_float_grid_run_sampled(plan, grid, input, input_count,
        NULL, NULL, output, output_count, poll, opaque, completed);
}
