/* Copyright (c) 2026 bhgv
 * EN: Evaluate a structured PBJ branch from native C90, without a display.
 * RU: Вычислить структурную ветвь PBJ из C90 без дисплея.
 */
#include <stdio.h>
#include "flashvm/pbj_float.h"


/* EN: Compile a shader once; evaluate true and false paths; release the plan.
 * RU: Скомпилировать шейдер один раз; вычислить оба пути; освободить план. */
int main(void)
{
    /* EN: Version, x=(condition,true,false), y, F2I, IF, MOV, ELSE, MOV, ENDIF.
     * Use nonzero padding in the same unused bytes as historical Player.
     * RU: Версия, x=(условие,истина,ложь), y, F2I, IF, MOV, ELSE, MOV, ENDIF.
     * Ненулевое заполнение только в неиспользуемых байтах Player. */
    const unsigned char code[] = {
        0xa5, 1, 0, 0, 0,
        0xa1, 1, 3, 0, 0, 14, 'x', 0,
        0xa1, 2, 1, 1, 0, 8, 'y', 0,
        0x1e, 0, 0x80, 0x80, 0, 0, 0, 0,
        0x34, 1, 2, 3, 0, 0x80, 0, 4,
        0x1d, 1, 0, 0x80, 0, 0, 0x40, 5,
        0x35, 6, 7, 8, 9, 10, 11, 12,
        0x1d, 1, 0, 0x80, 0, 0, 0x80, 13,
        0x36, 14, 15, 16, 17, 18, 19, 20
    };
    float input[3] = {0, 7, 9};
    float output = -1;
    FVM_Pbj *source = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result result;

    result = fvm_pbj_open(code, sizeof(code), &source, NULL);
    if (result == FVM_OK) {
        result = fvm_pbj_float_plan_create(source, &plan, &info);
    }
    fvm_pbj_close(source);
    if (result == FVM_OK && info.input_count == 3 && info.output_count == 1) {
        result = fvm_pbj_float_plan_run(plan, input, 3, &output, 1);
    }
    if (result != FVM_OK || output != 9) {
        fvm_pbj_float_plan_destroy(plan);
        return 1;
    }
    printf("false: %.0f\n", (double)output);
    input[0] = 2;
    result = fvm_pbj_float_plan_run(plan, input, 3, &output, 1);
    fvm_pbj_float_plan_destroy(plan);
    if (result != FVM_OK || output != 7) {
        return 1;
    }
    printf("true: %.0f\n", (double)output);
    return 0;
}
