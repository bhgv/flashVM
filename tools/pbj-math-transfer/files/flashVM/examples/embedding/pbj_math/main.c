/* Copyright (c) 2026 bhgv
 * EN: Compile a tiny PBJ program in memory and evaluate its square root.
 * RU: Скомпилировать маленькую программу PBJ в памяти и вычислить корень.
 */
#include <stdio.h>
#include "flashvm/pbj_float.h"


int main(void)
{
    /* EN: Version, scalar input r0.r, output r1.r, sqrt r1.r <- r0.r.
     * RU: Версия, скалярный вход r0.r, выход r1.r, sqrt r1.r <- r0.r. */
    const unsigned char code[] = {
        0xa5, 1, 0, 0, 0,
        0xa1, 1, 1, 0, 0, 8, 'x', 0,
        0xa1, 2, 1, 1, 0, 8, 'y', 0,
        0x16, 1, 0, 0x80, 0, 0, 0, 0
    };
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;
    float input = 9.0f;
    float output = 0.0f;

    status = fvm_pbj_open(code, sizeof(code), &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_run(plan, &input, 1, &output, 1);
    }
    if (status != FVM_OK || output != 3.0f) {
        fvm_pbj_float_plan_destroy(plan);
        return 1;
    }
    printf("sqrt(9) = %.0f\n", (double)output);
    input = -1.0f;
    status = fvm_pbj_float_plan_run(plan, &input, 1, &output, 1);
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_ERROR || output != 3.0f) {
        return 1;
    }
    printf("invalid domain preserves %.0f\n", (double)output);
    return 0;
}
