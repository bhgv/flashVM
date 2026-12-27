/* Copyright (c) 2026 bhgv
 * EN: Compile a partial result using explicit historical PBJ initialization.
 * RU: Скомпилировать частичный результат с исторической инициализацией PBJ.
 */
#include "flashvm/pbj_number_plan.h"
#include "flashvm/pbj_info.h"
#include <stdio.h>


/* EN: Only green and alpha are written; red and blue must remain zero.
 * RU: Записаны только зелёный и альфа; красный и синий остаются нулём.
 */
int main(void)
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 2, FVM_PBJ_TYPE_FLOAT4, 0, 0, 15, 'o', 0,
        FVM_PBJ_OP_LOAD, 0, 0, 0x40, 0x3f, 0, 0, 0,
        FVM_PBJ_OP_LOAD, 0, 0, 0x10, 0x3f, 0x80, 0, 0
    };
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;
    float output[4] = {9, 9, 9, 9};

    status = fvm_pbj_open(code, sizeof(code), &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_validate_control_banks(program);
    }
    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_create_profile(program,
            FVM_PBJ_NUMBER_ZERO_OUTPUT, &plan, &info);
    }
    /* EN/RU: Independent plan. / Независимый план. */
    fvm_pbj_close(program);
    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_run(plan, NULL, 0, NULL, NULL, output, 4);
    }
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_OK || output[0] != 0 || output[1] != 0.5f ||
        output[2] != 0 || output[3] != 1) {
        fprintf(stderr, "partial output failed: %d\n", (int)status);
        return 1;
    }
    printf("RGBA = %g %g %g %g\n", output[0], output[1], output[2], output[3]);
    return 0;
}
