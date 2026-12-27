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
static int grid_coordinate(double origin, double step, size_t index,
    double cross, size_t other, float *out)
{
    double value;

    value = origin + step * (double)index;
    /* EN: Preserve the legacy evaluation exactly when the cross term is zero.
     * RU: Сохранить прежнее вычисление при нулевом перекрёстном члене. */
    if (cross != 0.0) {
        value += cross * (double)other;
    }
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
                      const void *input, size_t input_count, float *output,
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
        (input_count < 2 || grid->coordinate > input_count - 2 ||
         plan->input_bank[grid->coordinate] || plan->input_bank[grid->coordinate + 1])) {
        return 0;
    }
    *total = samples;
    return 1;
}


/* EN: Snapshot either input representation and use one traversal, whole or
 * bounded by first/count. completed is the absolute next sample index.
 * RU: Скопировать любое представление входа и выполнить единый обход,
 * весь либо в пределах first/count. completed — абсолютный следующий индекс. */
static FVM_Result grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, double x_per_row, double y_per_column,
    const float *narrow, const double *wide,
    int number_input, size_t input_count,
    size_t first, size_t count, int whole,
    FVM_PbjSampleFunction sample_fn, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed,
    FVM_PbjGridCoordinateMap map, void *map_opaque, unsigned char *valid, size_t valid_count)
{
    double values[FVM_PBJ_FLOAT_INPUTS];
    float coordinate_x;
    float coordinate_y;
    double mapped_x, mapped_y;
    size_t total;
    size_t sample;
    size_t end;
    size_t i;
    size_t x;
    size_t y;
    FVM_Result status;

    if (!grid_shape(plan, grid, number_input ? (const void *)wide : (const void *)narrow,
        input_count, output, output_count, &total)) {
        return FVM_INVALID_ARGUMENT;
    }
    if (map != NULL && (valid == NULL || valid_count != total)) {
        return FVM_INVALID_ARGUMENT;
    }
    if (whole) {
        first = 0;
        count = total;
    } else if (first > total || count > total - first) {
        return FVM_INVALID_ARGUMENT;
    }
    end = first + count;
    if ((!number_input && plan->has_integer_inputs) ||
        (plan->texture_count != 0 && sample_fn == NULL)) {
        return FVM_UNSUPPORTED;
    }
    for (i = 0; i < input_count; ++i) {
        values[i] = number_input ? wide[i] : (double)narrow[i];
    }
    if (completed != NULL) {
        *completed = first;
    }
    for (sample = first; sample < end; ++sample) {
        if (poll != NULL) {
            status = poll(poll_opaque, sample, total);
            if (status != FVM_OK) {
                return status;
            }
        }
        x = y = 0;
        if (map != NULL || grid->coordinate != FVM_PBJ_GRID_NO_COORDINATE) {
            x = sample % grid->width;
            y = sample / grid->width;
        }
        if (map != NULL) {
            mapped_x = mapped_y = 0.0;
            status = map(map_opaque, x, y, &mapped_x, &mapped_y);
            if (status == FVM_NOT_FOUND) {
                for (i = 0; i < plan->info.output_count; ++i) {
                    output[sample * plan->info.output_count + i] = 0.0f;
                }
                valid[sample] = 0;
                if (completed != NULL) {
                    *completed = sample + 1;
                }
                continue;
            }
            if (status != FVM_OK) {
                return status;
            }
        }
        if (grid->coordinate != FVM_PBJ_GRID_NO_COORDINATE) {
            if (map != NULL) {
                if (!(mapped_x >= -FLT_MAX && mapped_x <= FLT_MAX &&
                    mapped_y >= -FLT_MAX && mapped_y <= FLT_MAX)) {
                    return FVM_ERROR;
                }
                coordinate_x = (float)mapped_x;
                coordinate_y = (float)mapped_y;
            } else if (!grid_coordinate(grid->origin_x, grid->step_x, x, x_per_row, y, &coordinate_x) ||
                !grid_coordinate(grid->origin_y, grid->step_y, y, y_per_column, x, &coordinate_y)) {
                return FVM_ERROR;
            }
            values[grid->coordinate] = coordinate_x;
            values[grid->coordinate + 1] = coordinate_y;
        }
        status = fvm_pbj_number_plan_run(plan, values, input_count, sample_fn, sample_opaque,
            output + sample * plan->info.output_count, plan->info.output_count);
        if (status != FVM_OK) {
            return status;
        }
        if (map != NULL) {
            valid[sample] = 1;
        }
        if (completed != NULL) {
            *completed = sample + 1;
        }
    }
    return FVM_OK;
}


/* EN/RU: See pbj_number_plan.h. / См. pbj_number_plan.h. */
FVM_Result fvm_pbj_number_grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const double *input, size_t input_count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed)
{
    return grid_run(plan, grid, 0.0, 0.0, NULL, input, 1, input_count, 0, 0, 1, sample, sample_opaque,
        output, output_count, poll, poll_opaque, completed, NULL, NULL, NULL, 0);
}


/* EN/RU: See pbj_number_plan.h. / См. pbj_number_plan.h. */
FVM_Result fvm_pbj_number_grid_run_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const double *input, size_t input_count,
    size_t first, size_t count, FVM_PbjSampleFunction sample, void *sample_opaque,
    float *output, size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque,
    size_t *completed)
{
    return grid_run(plan, grid, 0.0, 0.0, NULL, input, 1, input_count, first, count, 0,
        sample, sample_opaque, output, output_count, poll, poll_opaque, completed, NULL, NULL, NULL, 0);
}


/* EN/RU: See pbj_number_plan.h. / См. pbj_number_plan.h. */
FVM_Result fvm_pbj_number_grid_run_affine_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, double x_per_row, double y_per_column,
    const double *input, size_t input_count, size_t first, size_t count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed)
{
    return grid_run(plan, grid, x_per_row, y_per_column, NULL, input, 1,
        input_count, first, count, 0, sample, sample_opaque, output,
        output_count, poll, poll_opaque, completed, NULL, NULL, NULL, 0);
}


/* EN/RU: See pbj_number_plan.h. / См. pbj_number_plan.h. */
FVM_Result fvm_pbj_number_grid_run_mapped_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, FVM_PbjGridCoordinateMap map, void *map_opaque,
    const double *input, size_t input_count, size_t first, size_t count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, unsigned char *valid, size_t valid_count,
    FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed)
{
    if (map == NULL) {
        return FVM_INVALID_ARGUMENT;
    }
    return grid_run(plan, grid, 0.0, 0.0, NULL, input, 1, input_count,
        first, count, 0, sample, sample_opaque, output, output_count, poll,
        poll_opaque, completed, map, map_opaque, valid, valid_count);
}


/* EN/RU: See pbj_sample_plan.h. / См. pbj_sample_plan.h. */
FVM_Result fvm_pbj_float_grid_run_sampled(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const float *input, size_t input_count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed)
{
    return grid_run(plan, grid, 0.0, 0.0, input, NULL, 0, input_count, 0, 0, 1, sample, sample_opaque,
        output, output_count, poll, poll_opaque, completed, NULL, NULL, NULL, 0);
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
