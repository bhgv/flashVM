/* Copyright (c) 2026 bhgv
 * EN: Evaluate a source-defined two-coordinate PBJ program in affine slices.
 * RU: Вычислить PBJ-программу двух координат из исходника аффинными срезами.
 */
#include <stdio.h>
#include "flashvm/pbj_info.h"
#include "flashvm/pbj_number_plan.h"


/* EN: Open a float2 coordinate-copy program, create an independent plan,
 * run two adjacent ranges and check the complete output. No external files.
 * RU: Открыть программу копирования float2, создать независимый план,
 * вычислить два соседних диапазона и проверить полный выход. Без файлов.
 */
int main(void)
{
    /* EN: Version, two declarations and MOV r1.rg, r0.rg.
     * RU: Версия, два объявления и MOV r1.rg, r0.rg. */
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, 'x', 'y', 0,
        FVM_PBJ_OP_PARAMETER, 2, 2, 1, 0, 12, 'o', 'u', 't', 0,
        0x1d, 1, 0, 0xc1, 0, 0, 0x10, 0
    };
    const double input[2] = {0, 0};
    const FVM_PbjFloatGrid grid = {2, 2, 0, 0.5, 0.5, 1, 1};
    const float expected[8] = {0.5f, 0.5f, 1.5f, -2.5f, 2.5f, 1.5f, 3.5f, -1.5f};
    float out[8] = {-9, -9, -9, -9, -9, -9, -9, -9};
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    size_t next = 0;
    size_t i;
    FVM_Result status = fvm_pbj_open(code, sizeof(code), &program, NULL);

    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_create(program, 0, &plan, &info);
    }
    fvm_pbj_close(program);
    if (status == FVM_OK) {
        status = fvm_pbj_number_grid_run_affine_range(plan, &grid, 2, -3,
            input, 2, 0, 2, NULL, NULL, out, 8, NULL, NULL, &next);
    }
    if (status == FVM_OK && next == 2 && out[4] == -9 && out[7] == -9) {
        status = fvm_pbj_number_grid_run_affine_range(plan, &grid, 2, -3,
            input, 2, next, 2, NULL, NULL, out, 8, NULL, NULL, &next);
    }
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_OK || next != 4) {
        fprintf(stderr, "Affine PBJ grid failed: %d\n", (int)status);
        return 1;
    }
    for (i = 0; i < 8; ++i) {
        if (out[i] != expected[i]) {
            fprintf(stderr, "Unexpected coordinate at %lu\n", (unsigned long)i);
            return 1;
        }
    }
    for (i = 0; i < 8; i += 2) {
        printf("(%.1f, %.1f)\n", out[i], out[i + 1]);
    }
    return 0;
}
