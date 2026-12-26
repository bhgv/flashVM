/* Copyright (c) 2026 bhgv
 * EN: Checked signed division and historical bitwise NOT in the C90 PBJ plan.
 * RU: Проверенное знаковое деление и историческое побитовое НЕ в плане PBJ C90.
 */
#include <stdio.h>
#include "flashvm/pbj_float.h"


/* EN: Build, run and release an integer-register PBJ program.
 * RU: Построить, исполнить и освободить программу PBJ с int-регистрами. */
int main(void)
{
    /* EN: Version, float2 output, two signed32 LOADs, DIV, NOT, two I2F.
     * RU: Версия, float2-выход, два LOAD signed32, DIV, NOT, два I2F. */
    const unsigned char code[] = {
        0xa5, 1, 0, 0, 0,
        0xa1, 2, 2, 0, 0, 12, 'y', 0,
        0x32, 1, 0x80, 0x80, 0xf9, 0xff, 0xff, 0xff,
        0x32, 2, 0x80, 0x80, 3, 0, 0, 0,
        0x05, 1, 0x80, 0x80, 2, 0x80, 0, 0,
        0x2c, 2, 0x80, 0x80, 1, 0x80, 0, 0,
        0x1f, 0, 0, 0x80, 1, 0x80, 0, 0,
        0x1f, 0, 0, 0x40, 2, 0x80, 0, 0
    };
    float output[2] = {0, 0};
    FVM_Pbj *source = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result result;

    result = fvm_pbj_open(code, sizeof(code), &source, NULL);
    if (result == FVM_OK) {
        result = fvm_pbj_float_plan_create(source, &plan, &info);
    }
    fvm_pbj_close(source);
    if (result == FVM_OK && info.input_count == 0 && info.output_count == 2) {
        result = fvm_pbj_float_plan_run(plan, NULL, 0, output, 2);
    }
    fvm_pbj_float_plan_destroy(plan);
    if (result != FVM_OK || output[0] != -2 || output[1] != 1) {
        fprintf(stderr, "Integer example failed: %d\n", (int)result);
        return 1;
    }
    printf("-7 / 3 = %.0f; NOT = %.0f\n", (double)output[0], (double)output[1]);
    return 0;
}
