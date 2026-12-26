/* Copyright (c) 2026 bhgv
 * EN: Demonstrate finite float-to-int conversion and integer comparison.
 * RU: Показать конечное float-to-int преобразование и целое сравнение.
 */
#include <stdio.h>
#include "flashvm/pbj_float.h"


/* EN: Build a local PBJ plan, evaluate one input, release all owned handles.
 * RU: Построить локальный план PBJ, вычислить один вход, освободить дескрипторы.
 */
int main(void)
{
    /* EN: Version, float input/output, FLOAT_INT, LOAD, LESS, INT_FLOAT.
     * RU: Версия, float-вход/выход, FLOAT_INT, LOAD, LESS, INT_FLOAT. */
    const unsigned char code[] = {
        0xa5, 1, 0, 0, 0,
        0xa1, 1, 1, 0, 0, 8, 'x', 0,
        0xa1, 2, 1, 1, 0, 8, 'y', 0,
        0x1e, 1, 0x80, 0x80, 0, 0, 0, 0,
        0x32, 2, 0x80, 0x80, 3, 0, 0, 0,
        0x2a, 1, 0x80, 0x80, 2, 0x80, 0, 0,
        0x1f, 1, 0, 0x80, 0, 0x80, 0, 0
    };
    float input = 1.5f;
    float output = -1.0f;
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;

    status = fvm_pbj_open(code, sizeof(code), &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    if (status == FVM_OK && info.input_count == 1 && info.output_count == 1) {
        status = fvm_pbj_float_plan_run(plan, &input, 1, &output, 1);
    }
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_OK || output != 1.0f) {
        fprintf(stderr, "Typed PBJ example failed: %d\n", (int)status);
        return 1;
    }
    printf("round(1.5) < 3 = %.0f\n", (double)output);
    return 0;
}
