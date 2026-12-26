/* Copyright (c) 2026 bhgv
 * EN: Source-built coordinate grid, overlap, cancellation and overflow probes.
 * RU: Проверки сетки координат из исходников, пересечения, отмены и переполнения.
 */
#include <stdio.h>
#include <string.h>
#include <float.h>
#include "flashvm/pbj_grid.h"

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


/* EN: Create independent plan copying the two input channels to output.
 * RU: Создать независимый план копирования двух входных каналов на выход.
 */
static FVM_PbjFloatPlan *make_plan(void)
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
    data[pos++] = GRID_MOV;
    data[pos++] = 1;
    data[pos++] = 0;
    data[pos++] = (GRID_RG << 4) | 1;
    data[pos++] = 0;
    data[pos++] = 0;
    data[pos++] = 0x10;
    data[pos++] = 0;
    program = NULL;
    plan = NULL;
    if (fvm_pbj_open(data, pos, &program, NULL) == FVM_OK) {
        if (fvm_pbj_float_plan_create(program, &plan, &info) != FVM_OK) {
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

    plan = make_plan();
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
    fvm_pbj_float_plan_destroy(plan);
    if (ok) {
        puts("PBJ grid coordinates, overlap, cancellation and overflow passed");
    }
    return ok ? 0 : 1;
}
