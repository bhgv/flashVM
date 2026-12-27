/* Copyright (c) 2026 bhgv
 * EN: Source-built coordinate grid, overlap, cancellation and overflow probes.
 * RU: Проверки сетки координат из исходников, пересечения, отмены и переполнения.
 */
#include <stdio.h>
#include <string.h>
#include <float.h>
#include "flashvm/pbj_number_plan.h"

#define GRID_MOV 0x1d  /* EN: MOV opcode; RU: копирование. */
#define GRID_RG 12     /* EN: Two written channels; RU: два канала записи. */


/* EN: Check one result or print its label. / RU: Проверить результат, иначе вывести метку. */
static int check(int condition, const char *label)
{
    if (!condition) {
        fprintf(stderr, "PBJ grid: %s\n", label);
    }
    return condition;
}


/* EN: Generate float2 register declaration. / RU: Сформировать объявление float2. */
static size_t declare(unsigned char *dst, size_t pos, int output, unsigned int reg, const char *name)
{
    size_t n;

    dst[pos++] = FVM_PBJ_OP_PARAMETER;
    dst[pos++] = output ? 2 : 1;
    dst[pos++] = 2;
    dst[pos++] = (unsigned char)reg;
    dst[pos++] = 0;
    dst[pos++] = GRID_RG;
    n = strlen(name) + 1;
    memcpy(dst + pos, name, n);
    return pos + n;
}


/* EN: Create a plan copying the two coordinate channels, or sampling texture
 * index 7 when sampled is nonzero.
 * RU: Создать план копирования двух координат либо выборки текстуры
 * с индексом 7 при ненулевом sampled.
 */
static FVM_PbjFloatPlan *make_plan(int sampled)
{
    unsigned char data[80];
    size_t pos;
    FVM_Pbj *program;
    FVM_PbjFloatPlan *plan;
    FVM_PbjFloatInfo info;

    pos = 0;
    data[pos++] = FVM_PBJ_OP_VERSION;
    data[pos++] = 1;
    memset(data + pos, 0, 3);
    pos += 3;
    pos = declare(data, pos, 0, 0, "coordinates");
    pos = declare(data, pos, 1, 1, "output");
    if (sampled) {
        data[pos++] = FVM_PBJ_OP_TEXTURE;
        data[pos++] = 7;
        data[pos++] = 2;
        memcpy(data + pos, "texture", 8);
        pos += 8;
    }
    data[pos++] = sampled ? FVM_PBJ_OP_SAMPLE_NEAREST : GRID_MOV;
    data[pos++] = 1;
    data[pos++] = 0;
    data[pos++] = (GRID_RG << 4) | 1;
    data[pos++] = 0;
    data[pos++] = 0;
    data[pos++] = 0x10;
    data[pos++] = sampled ? 7 : 0;
    program = NULL;
    plan = NULL;
    if (fvm_pbj_open(data, pos, &program, NULL) == FVM_OK) {
        if (fvm_pbj_number_plan_create(program, sampled, &plan, &info) != FVM_OK) {
            plan = NULL;
        }
    }
    fvm_pbj_close(program);
    return plan;
}


/* EN: Stop before sample chosen by the test. / RU: Остановиться перед выбранным отсчётом. */
static FVM_Result stop(void *opaque, size_t completed, size_t total)
{
    size_t *limit;

    limit = (size_t *)opaque;
    return total == 4 && completed < *limit ? FVM_OK : FVM_ERROR;
}


/* EN: Reset output to a recognizable untouched value.
 * RU: Заполнить выход узнаваемым неизменённым значением.
 */
static void reset(float *output, size_t n)
{
    size_t i;

    for (i = 0; i < n; ++i) {
        output[i] = -9.0f;
    }
}


/* EN: Check disjoint intervals, absolute poll index, resume and admission.
 * RU: Проверить раздельные интервалы, абсолютный индекс опроса, продолжение и допуск.
 */
static int range_cases(const FVM_PbjFloatPlan *plan, FVM_PbjFloatGrid *grid)
{
    double input[2] = {0, 0};
    float out[8];
    float full[8];
    size_t next;
    size_t limit;
    int ok;

    reset(out, 8);
    next = 99;
    ok = check(fvm_pbj_number_grid_run(plan, grid, input, 2, NULL, NULL,
        full, 8, NULL, NULL, NULL) == FVM_OK, "whole grid baseline");
    limit = 2;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, 1, 2,
        NULL, NULL, out, 8, stop, &limit, &next) == FVM_ERROR && next == 2 &&
        out[0] == -9 && out[1] == -9 && out[2] == 1.5f && out[3] == 0.5f &&
        out[4] == -9 && out[7] == -9, "absolute poll stops within interval") && ok;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, next, 2,
        NULL, NULL, out, 8, NULL, NULL, &next) == FVM_OK && next == 4 &&
        out[0] == -9 && out[4] == 0.5f && out[5] == 1.5f &&
        out[6] == 1.5f && out[7] == 1.5f, "resume across row with absolute coordinates") && ok;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, 0, 1,
        NULL, NULL, out, 8, NULL, NULL, NULL) == FVM_OK &&
        memcmp(out, full, sizeof(out)) == 0, "disjoint intervals equal complete run") && ok;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, 4, 0,
        NULL, NULL, out, 8, stop, &limit, &next) == FVM_OK && next == 4 &&
        memcmp(out, full, sizeof(out)) == 0, "empty terminal range does not poll") && ok;
    next = 99;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, 5, 0,
        NULL, NULL, out, 8, NULL, NULL, &next) == FVM_INVALID_ARGUMENT && next == 99 &&
        memcmp(out, full, sizeof(out)) == 0, "invalid first rejection") && ok;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, 1, (size_t)-1,
        NULL, NULL, out, 8, NULL, NULL, &next) == FVM_INVALID_ARGUMENT && next == 99 &&
        memcmp(out, full, sizeof(out)) == 0, "range overflow rejection") && ok;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, 1, 1,
        NULL, NULL, out, 2, NULL, NULL, &next) == FVM_INVALID_ARGUMENT && next == 99,
        "range still requires full output capacity") && ok;
    reset(out, 8);
    grid->step_x = (double)FLT_MAX * 2.0;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, 1, 1,
        NULL, NULL, out, 8, NULL, NULL, &next) == FVM_ERROR && next == 1 &&
        out[0] == -9 && out[2] == -9 && out[7] == -9,
        "failure at first requested sample leaves output untouched") && ok;
    grid->step_x = 1.0;
    return ok;
}


/* EN: Exercise affine coordinates over disjoint ranges and preserve the
 * unfinished suffix on cancellation or nonrepresentable coordinates.
 * RU: Проверить аффинные координаты раздельными интервалами и сохранение
 * незавершённой части при отмене или непредставимых координатах. */
static int affine_cases(const FVM_PbjFloatPlan *plan, FVM_PbjFloatGrid *grid)
{
    double input[2] = {0, 0};
    float out[8];
    float full[8];
    size_t next = 99;
    size_t limit = 2;
    int ok;

    reset(out, 8);
    ok = check(fvm_pbj_number_grid_run_affine_range(plan, grid, 2, -3,
        input, 2, 0, 4, NULL, NULL, full, 8, NULL, NULL, &next) == FVM_OK &&
        next == 4 && full[0] == 0.5f && full[1] == 0.5f &&
        full[2] == 1.5f && full[3] == -2.5f &&
        full[4] == 2.5f && full[5] == 1.5f &&
        full[6] == 3.5f && full[7] == -1.5f, "affine row and column steps");
    ok = check(fvm_pbj_number_grid_run_affine_range(plan, grid, 2, -3,
        input, 2, 1, 3, NULL, NULL, out, 8, stop, &limit, &next) == FVM_ERROR &&
        next == 2 && out[0] == -9 && out[2] == 1.5f && out[3] == -2.5f &&
        out[4] == -9 && out[7] == -9, "affine cancellation") && ok;
    ok = check(fvm_pbj_number_grid_run_affine_range(plan, grid, 2, -3,
        input, 2, 2, 2, NULL, NULL, out, 8, NULL, NULL, &next) == FVM_OK &&
        next == 4 && out[0] == -9 && out[4] == 2.5f && out[7] == -1.5f,
        "affine resume") && ok;
    ok = check(fvm_pbj_number_grid_run_affine_range(plan, grid, 2, -3,
        input, 2, 0, 1, NULL, NULL, out, 8, NULL, NULL, NULL) == FVM_OK &&
        memcmp(out, full, sizeof(out)) == 0, "disjoint affine intervals") && ok;
    reset(out, 8);
    ok = check(fvm_pbj_number_grid_run_affine_range(plan, grid, (double)FLT_MAX * 2, 0,
        input, 2, 0, 4, NULL, NULL, out, 8, NULL, NULL, &next) == FVM_ERROR &&
        next == 2 && out[2] == 1.5f && out[4] == -9 && out[7] == -9,
        "cross-step overflows only at affected sample") && ok;
    grid->coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    input[0] = 4;
    input[1] = -2;
    ok = check(fvm_pbj_number_grid_run_affine_range(plan, grid, 2, -3,
        input, 2, 0, 4, NULL, NULL, out, 8, NULL, NULL, &next) == FVM_OK &&
        next == 4 && out[0] == 4 && out[1] == -2 && out[6] == 4 && out[7] == -2,
        "uniform-only affine run ignores coordinates") && ok;
    grid->coordinate = 0;
    return ok;
}


/* EN: Map a test grid with one hidden cell and optional mapping error.
 * RU: Отобразить тестовую сетку с одним скрытым отсчётом и возможным отказом. */
static FVM_Result mapped(void *opaque, size_t x, size_t y, double *out_x, double *out_y)
{
    const int fail = *(const int *)opaque;
    if (x == 1 && y == 0) {
        return FVM_NOT_FOUND;
    }
    if (x == 1 && y == 1 && fail == 1) {
        return FVM_OUT_OF_MEMORY;
    }
    *out_x = x + 0.5;
    *out_y = (y + 0.5) / (x + 1);
    if (x == 1 && y == 1 && fail == 2) {
        *out_y = (double)FLT_MAX * 2;
    }
    return FVM_OK;
}


/* EN: Verify exact mapped mask, clipping, cancellation and callback failure.
 * RU: Проверить точную маску, отсечение, отмену и отказ отображения. */
static int mapped_cases(const FVM_PbjFloatPlan *plan, FVM_PbjFloatGrid *grid)
{
    double input[2] = {4, -2};
    unsigned char mask[4] = {9, 9, 9, 9};
    float out[8];
    size_t next = 99;
    size_t limit = 2;
    int fail = 1;
    int ok;

    reset(out, 8);
    ok = check(fvm_pbj_number_grid_run_mapped_range(plan, grid, mapped, &fail,
        input, 2, 0, 4, NULL, NULL, out, 8, mask, 3, NULL, NULL, &next) ==
        FVM_INVALID_ARGUMENT && next == 99 && mask[0] == 9 && out[0] == -9,
        "mapped admission requires exact full mask");
    ok = check(fvm_pbj_number_grid_run_mapped_range(plan, grid, mapped, &fail,
        input, 2, 0, 4, NULL, NULL, out, 8, mask, 4, stop, &limit, &next) ==
        FVM_ERROR && next == 2 && mask[0] == 1 && mask[1] == 0 && mask[2] == 9 &&
        out[0] == 0.5f && out[1] == 0.5f && out[2] == 0 && out[3] == 0 &&
        out[4] == -9 && out[7] == -9, "mapped cancel after hidden sample") && ok;
    ok = check(fvm_pbj_number_grid_run_mapped_range(plan, grid, mapped, &fail,
        input, 2, next, 2, NULL, NULL, out, 8, mask, 4, NULL, NULL, &next) ==
        FVM_OUT_OF_MEMORY && next == 3 && mask[2] == 1 && mask[3] == 9 &&
        out[4] == 0.5f && out[5] == 1.5f && out[6] == -9,
        "mapped callback error preserves sample and mask") && ok;
    fail = 2;
    ok = check(fvm_pbj_number_grid_run_mapped_range(plan, grid, mapped, &fail,
        input, 2, next, 1, NULL, NULL, out, 8, mask, 4, NULL, NULL, &next) ==
        FVM_ERROR && next == 3 && mask[3] == 9 && out[6] == -9,
        "mapped coordinate overflow preserves sample") && ok;
    fail = 0;
    ok = check(fvm_pbj_number_grid_run_mapped_range(plan, grid, mapped, &fail,
        input, 2, next, 1, NULL, NULL, out, 8, mask, 4, NULL, NULL, &next) ==
        FVM_OK && next == 4 && mask[3] == 1 && out[6] == 1.5f && out[7] == 0.75f,
        "mapped resume on absolute indices") && ok;
    grid->coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    ok = check(fvm_pbj_number_grid_run_mapped_range(plan, grid, mapped, &fail,
        input, 2, 0, 4, NULL, NULL, out, 8, mask, 4, NULL, NULL, &next) ==
        FVM_OK && next == 4 && mask[1] == 0 && out[0] == 4 && out[1] == -2 &&
        out[2] == 0 && out[3] == 0 && out[6] == 4 && out[7] == -2,
        "uniform-only map still clips") && ok;
    grid->coordinate = 0;
    return ok;
}


/* EN: Return coordinates as texture values, fail at the fourth sample if asked.
 * RU: Вернуть координаты как значения текстуры, при запросе отказать на четвёртом отсчёте.
 */
static FVM_Result sample_coordinates(void *opaque, unsigned int image_index,
    FVM_PbjTextureFilter filter, float x, float y, float *result, size_t count)
{
    int *fail;

    fail = (int *)opaque;
    if (image_index != 7 || count != 2 || filter != FVM_PBJ_TEXTURE_NEAREST ||
        (*fail && x == 1.5f && y == 1.5f)) {
        return FVM_NOT_FOUND;
    }
    result[0] = x;
    result[1] = y;
    return FVM_OK;
}


/* EN: Count real texture callbacks; hidden coordinates must not reach it.
 * RU: Считать реальные обращения к текстуре; скрытые координаты не доходят. */
static FVM_Result count_samples(void *opaque, unsigned int image_index,
    FVM_PbjTextureFilter filter, float x, float y, float *result, size_t count)
{
    size_t *calls = (size_t *)opaque;
    ++*calls;
    if (image_index != 7 || count != 2 || filter != FVM_PBJ_TEXTURE_NEAREST) {
        return FVM_INVALID_ARGUMENT;
    }
    result[0] = x;
    result[1] = y;
    return FVM_OK;
}


/* EN: Exercise sampled range and callback failure; no later sample is written.
 * RU: Проверить текстурный интервал и отказ выборки; дальнейшие отсчёты не записываются.
 */
static int sampled_ranges(FVM_PbjFloatGrid *grid)
{
    FVM_PbjFloatPlan *plan;
    double input[2] = {0, 0};
    float out[8];
    int fail;
    size_t next;
    int ok;

    plan = make_plan(1);
    if (!check(plan != NULL, "compile texture range plan")) {
        return 0;
    }
    reset(out, 8);
    next = 99;
    fail = 1;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, 2, 2,
        NULL, NULL, out, 8, NULL, NULL, &next) == FVM_UNSUPPORTED && next == 99,
        "textured range requires callback");
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, 2, 2,
        sample_coordinates, &fail, out, 8, NULL, NULL, &next) == FVM_NOT_FOUND &&
        next == 3 && out[0] == -9 && out[3] == -9 && out[4] == 0.5f &&
        out[5] == 1.5f && out[6] == -9 && out[7] == -9, "sample callback failure") && ok;
    fail = 0;
    ok = check(fvm_pbj_number_grid_run_range(plan, grid, input, 2, next, 1,
        sample_coordinates, &fail, out, 8, NULL, NULL, &next) == FVM_OK &&
        next == 4 && out[6] == 1.5f && out[7] == 1.5f && out[0] == -9,
        "resume after callback failure with stable inputs") && ok;
    {
        unsigned char mask[4] = {9, 9, 9, 9};
        size_t calls = 0;
        fail = 0;
        next = 99;
        ok = check(fvm_pbj_number_grid_run_mapped_range(plan, grid, mapped, &fail,
            input, 2, 0, 4, count_samples, &calls, out, 8, mask, 4, NULL, NULL, &next) ==
            FVM_OK && calls == 3 && next == 4 && mask[1] == 0 &&
            out[2] == 0 && out[3] == 0, "hidden sample skips texture callback") && ok;
    }
    fvm_pbj_float_plan_destroy(plan);
    return ok;
}


/* EN: Compare grid ordering, exact completed count and untouched suffix.
 * RU: Сверить порядок сетки, точное число завершённых и неизменный остаток.
 */
int main(void)
{
    FVM_PbjFloatPlan *plan;
    FVM_PbjFloatGrid grid;
    float output[8];
    float input[2];
    size_t completed;
    size_t limit;
    int ok;

    plan = make_plan(0);
    if (!check(plan != NULL, "compile copy")) {
        return 1;
    }
    grid.width = 2;
    grid.height = 2;
    grid.coordinate = 0;
    grid.origin_x = 0.5;
    grid.origin_y = 0.5;
    grid.step_x = 1.0;
    grid.step_y = 1.0;
    input[0] = 0.0f;
    input[1] = 0.0f;
    reset(output, 8);
    completed = 99;
    ok = check(fvm_pbj_float_grid_run(plan, &grid, input, 2, output, 8,
        NULL, NULL, &completed) == FVM_OK && completed == 4 &&
        output[0] == 0.5f && output[1] == 0.5f &&
        output[2] == 1.5f && output[3] == 0.5f &&
        output[4] == 0.5f && output[5] == 1.5f &&
        output[6] == 1.5f && output[7] == 1.5f, "row-major coordinates");

    grid.coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    reset(output, 8);
    output[0] = 3.0f;
    output[1] = 7.0f;
    ok = check(fvm_pbj_float_grid_run(plan, &grid, output, 2, output, 8,
        NULL, NULL, &completed) == FVM_OK && completed == 4 &&
        output[6] == 3.0f && output[7] == 7.0f, "input snapshot") && ok;
    reset(output, 8);
    grid.coordinate = 0;
    limit = 2;
    ok = check(fvm_pbj_float_grid_run(plan, &grid, input, 2, output, 8,
        stop, &limit, &completed) == FVM_ERROR && completed == 2 &&
        output[2] == 1.5f && output[3] == 0.5f &&
        output[4] == -9.0f && output[7] == -9.0f, "cancel before third sample") && ok;

    reset(output, 8);
    completed = 99;
    grid.coordinate = 1;
    ok = check(fvm_pbj_float_grid_run(plan, &grid, input, 2, output, 8,
        NULL, NULL, &completed) == FVM_INVALID_ARGUMENT && completed == 99 &&
        output[0] == -9.0f, "invalid coordinate unchanged") && ok;
    grid.coordinate = 0;
    grid.width = (size_t)-1;
    ok = check(fvm_pbj_float_grid_run(plan, &grid, input, 2, output, 8,
        NULL, NULL, &completed) == FVM_INVALID_ARGUMENT && completed == 99,
        "dimension overflow") && ok;
    grid.width = 2;
    grid.step_x = (double)FLT_MAX * 2.0;
    ok = check(fvm_pbj_float_grid_run(plan, &grid, input, 2, output, 8,
        NULL, NULL, &completed) == FVM_ERROR && completed == 1 &&
        output[0] == 0.5f && output[1] == 0.5f && output[2] == -9.0f,
        "coordinate overflow leaves failing sample unchanged") && ok;
    grid.step_x = 1.0;
    ok = range_cases(plan, &grid) && ok;
    ok = affine_cases(plan, &grid) && ok;
    ok = mapped_cases(plan, &grid) && ok;
    ok = sampled_ranges(&grid) && ok;
    fvm_pbj_float_plan_destroy(plan);
    if (ok) {
        puts("PBJ grid coordinates, overlap, cancellation, ranges and overflow passed");
    }
    return ok ? 0 : 1;
}
