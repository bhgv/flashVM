/* Copyright (c) 2026 bhgv
 * EN: Preserve a signed32 value beyond float precision at the C API boundary.
 * RU: Сохранить signed32 за пределами точности float на границе C API.
 */
#include <stdio.h> /* EN: Print the result; RU: вывести результат. */
#include "flashvm/pbj_number_plan.h" /* EN: Public numeric plan ABI; RU: публичный ABI плана. */


/* EN: Reduce a bool4 through the same detached numeric C plan; late invalid
 * operands cannot modify either result. No VM, texture or binary asset.
 * RU: Свернуть bool4 тем же независимым числовым планом C; поздний неверный
 * операнд не меняет ни один результат. Без VM, текстуры и бинарных ресурсов. */
static int reductions(void)
{
    static const unsigned char source[] = {
        0xa5, 1, 0, 0, 0,                          /* EN/RU: PBJ v1. */
        0xa1, 1, 16, 1, 128, 15, 'b', 0,           /* EN/RU: bool4 input / вход. */
        0xa1, 2, 2, 0, 0, 12, 'y', 0,             /* EN/RU: float2 output / выход. */
        0x3d, 2, 128, 0x83, 1, 128, 0xe4, 0,      /* EN/RU: ANY, reversed / обратный. */
        0x3e, 2, 128, 0x43, 1, 128, 0xe4, 0,      /* EN/RU: ALL, reversed / обратный. */
        0x1f, 0, 0, 0xc1, 2, 128, 0x10, 0         /* EN: Convert; RU: преобразовать. */
    };
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    double input[4] = {1, 0, 1, 0};
    float output[2] = {-1, -1};
    FVM_Result status;
    int ok;

    status = fvm_pbj_open(source, sizeof(source), &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_create(program, 0, &plan, &info);
    }
    fvm_pbj_close(program);
    ok = status == FVM_OK && info.input_count == 4 && info.output_count == 2;
    if (ok) {
        status = fvm_pbj_number_plan_run(plan, input, 4, NULL, NULL, output, 2);
        ok = status == FVM_OK && output[0] == 1 && output[1] == 0;
    }
    if (ok) {
        input[0] = 2;
        input[3] = 1;
        status = fvm_pbj_number_plan_run(plan, input, 4, NULL, NULL, output, 2);
        ok = status == FVM_ERROR && output[0] == 1 && output[1] == 0;
    }
    printf("reduction any/all = %.0f %.0f; atomic = %d\n", (double)output[0], (double)output[1], ok);
    fvm_pbj_float_plan_destroy(plan);
    return ok;
}


/* EN: Decode the authored test program and return failure if equality is lost.
 * No VM or external device is needed. All owned objects are released.
 * RU: Декодировать учебную программу и вернуть ошибку при потере равенства.
 * VM и устройства не нужны; все владеемые объекты освобождаются. */
int main(void)
{
    /* EN: Version 1, int input i1.r, float output f0.r; compare to 16777217
     * within the int bank, then convert the result (0 or 1) to float.
     * RU: Версия 1, int-вход i1.r, float-выход f0.r; сравнить с 16777217
     * в int-банке, затем преобразовать результат (0 или 1) во float. */
    const unsigned char source[] = {
        0xa5, 1, 0, 0, 0,                       /* EN/RU: PBJ v1. */
        0xa1, 1, 8, 1, 128, 8, 'x', 0,           /* EN/RU: int input / вход. */
        0xa1, 2, 1, 0, 0, 8, 'y', 0,             /* EN/RU: float output / выход. */
        0x32, 2, 128, 0x80, 1, 0, 0, 1,         /* EN: LOAD int; RU: загрузить int. */
        0x28, 1, 128, 0x80, 2, 128, 0, 0,       /* EN: EQ to i0.r; RU: сравнить. */
        0x3a, 0, 128, 0x80, 0, 128, 0, 0,       /* EN: B2I; RU: bool в int. */
        0x1f, 0, 0, 0x80, 0, 128, 0, 0          /* EN: To float; RU: во float. */
    };
    FVM_Pbj *program = NULL;          /* EN: Owned parsed data; RU: владеемый каталог. */
    FVM_PbjFloatPlan *plan = NULL;    /* EN: Owned plan; RU: владеемый план. */
    FVM_PbjFloatInfo info;            /* EN: Exact plan arity; RU: точные размеры. */
    double input = 16777217.0;        /* EN: Beyond float exactness; RU: вне точности float. */
    float output = -1;               /* EN: Error sentinel; RU: признак ошибки. */
    FVM_Result result;               /* EN: First operation error; RU: статус операции. */

    /* EN: Copy/validate source before compilation. RU: Копировать/проверить до компиляции. */
    result = fvm_pbj_open(source, sizeof(source), &program, NULL);
    if (result == FVM_OK) {
        /* EN: No texture callbacks needed. RU: Текстуры не нужны. */
        result = fvm_pbj_number_plan_create(program, 0, &plan, &info);
    }
    fvm_pbj_close(program); /* EN: Plan is independent. RU: План независим. */
    if (result == FVM_OK) {
        /* EN: Compare before float conversion. RU: Сравнить до преобразования. */
        result = fvm_pbj_number_plan_run(plan, &input, 1, NULL, NULL, &output, 1);
    }
    printf("input %.0f: exact equality = %.0f\n", input, (double)output);
    fvm_pbj_float_plan_destroy(plan); /* EN: Release plan. RU: Освободить план. */
    return result != FVM_OK || output != 1.0f || !reductions();
}
