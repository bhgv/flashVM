/* Copyright (c) 2026 bhgv
 * EN: Cancel PBJ preparation without publishing partial ownership, then retry.
 * RU: Отменить подготовку PBJ без публикации частичного владения, затем повторить.
 */
#include "flashvm/pbj_number_plan.h"
#include "flashvm/pbj_info.h"
#include <stdio.h>
#include <stdlib.h>


/* EN: Stop before the second compile record when cancellation is armed.
 * RU: Остановиться перед второй записью компиляции при включённой отмене. */
static FVM_Result poll(void *opaque, FVM_PbjPrepareStage stage, size_t completed, size_t total)
{
    const int *cancel = (const int *)opaque;
    printf("stage %d: %lu/%lu\n", (int)stage, (unsigned long)completed, (unsigned long)total);
    if (*cancel && stage == FVM_PBJ_PREPARE_COMPILE && completed == 1) {
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN: Prepare an original scalar identity program in C90 and release every
 * successful allocation. No VM, binary program file or external SDK required.
 * RU: Подготовить свою скалярную программу тождества в C90 и освободить
 * выделенные данные. Не нужны VM, бинарный файл программы или внешний SDK. */
int main(void)
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 1, 0, 0, 8, 'x', 0,
        FVM_PBJ_OP_PARAMETER, 2, 1, 1, 0, 8, 'y', 0,
        0x1d, 1, 0, 0x80, 0, 0, 0, 0
    };
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_PbjParameterInfo selected;
    int cancel = 1;
    const double input = 2.5;
    float output = 0;
    FVM_Result result;
    result = fvm_pbj_open_diagnostic_poll(code, sizeof(code), &program, NULL, NULL, poll, &cancel);
    if (result != FVM_OK) {
        return EXIT_FAILURE;
    }
    /* EN: Decoder already cached these two results during the fill pass.
     * RU: Декодер уже сохранил оба результата при заполнении каталога. */
    if (fvm_pbj_last_output(program, &selected) != FVM_OK ||
        selected.record_index != 2 || selected.register_index != 1 ||
        fvm_pbj_validate_control_banks(program) != FVM_OK) {
        fvm_pbj_close(program);
        return EXIT_FAILURE;
    }
    puts("directory: output record 2, valid control banks");
    result = fvm_pbj_number_plan_create_profile_poll(program, 0, &plan, &info, poll, &cancel);
    if (result != FVM_ERROR || plan != NULL) {
        fvm_pbj_float_plan_destroy(plan);
        fvm_pbj_close(program);
        return EXIT_FAILURE;
    }
    puts("cancelled: no plan published");
    cancel = 0;
    result = fvm_pbj_number_plan_create_profile_poll(program, 0, &plan, &info, poll, &cancel);
    fvm_pbj_close(program);
    if (result != FVM_OK) {
        return EXIT_FAILURE;
    }
    result = fvm_pbj_number_plan_run(plan, &input, 1, NULL, NULL, &output, 1);
    fvm_pbj_float_plan_destroy(plan);
    if (result != FVM_OK || output != 2.5f) {
        return EXIT_FAILURE;
    }
    printf("retry: %g\n", (double)output);
    return EXIT_SUCCESS;
}
