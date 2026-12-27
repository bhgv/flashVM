/* Copyright (c) 2026 bhgv
 * EN: Evaluate a float2 vector length into a scalar output.
 * RU: Вычислить длину float2 в скалярный выход.
 */
#include <stdio.h>
#include "flashvm/pbj_float.h"


int main(void)
{
    /* EN: Version, float2 input r0.rg, scalar output r1.r, length.
     * RU: Версия, вход float2 r0.rg, скалярный выход r1.r, длина. */
    const unsigned char code[] = {
        0xa5, 1, 0, 0, 0,
        0xa1, 1, 2, 0, 0, 12, 'x', 0,
        0xa1, 2, 1, 1, 0, 8, 'y', 0,
        0x24, 1, 0, 0x81, 0, 0, 0x10, 0
    };
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;
    const float input[2] = {3, 4};
    float output = 0.0f;

    status = fvm_pbj_open(code, sizeof(code), &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_run(plan, input, 2, &output, 1);
    }
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_OK || output != 5.0f) {
        return 1;
    }
    printf("length(3,4) = %.0f\n", (double)output);
    return 0;
}
