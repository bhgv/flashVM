/* Copyright (c) 2026 bhgv
 * EN: Evaluate a column-major matrix times a vector with shared C90 plan.
 * RU: Вычислить произведение матрицы по столбцам на вектор общим планом C90.
 */
#include <stdio.h>
#include "flashvm/pbj_float.h"


int main(void)
{
    /* EN: Version, matrix2x2 r0, vector r1.rg, float2 output r2.rg, MOV, MATVEC.
     * RU: Версия, matrix2x2 r0, вектор r1.rg, выход float2 r2.rg, MOV, MATVEC. */
    const unsigned char code[] = {
        0xa5, 1, 0, 0, 0,
        0xa1, 1, 5, 0, 0, 2, 'm', 0,
        0xa1, 1, 2, 1, 0, 12, 'v', 0,
        0xa1, 2, 2, 2, 0, 12, 'y', 0,
        0x1d, 2, 0, 0xc1, 1, 0, 0x1b, 0,
        0x22, 2, 0, 0xc4, 0, 0, 0, 0
    };
    const float input[6] = {1, 3, 2, 4, 5, 6};
    float output[2] = {0, 0};
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;

    status = fvm_pbj_open(code, sizeof(code), &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_run(plan, input, 6, output, 2);
    }
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_OK || output[0] != 17 || output[1] != 39) {
        return 1;
    }
    printf("matrix * vector = (%.0f, %.0f)\n", (double)output[0], (double)output[1]);
    return 0;
}
