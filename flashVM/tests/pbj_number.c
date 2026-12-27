/* Copyright (c) 2026 bhgv
 * EN: Mixed uniform declarations, exact signed32 inputs and grid transactions.
 * RU: Смешанные объявления, точные входы signed32 и транзакции сетки.
 */
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_number_plan.h"


/* EN: All fixtures are original PBJ records built from source at runtime.
 * RU: Все тестовые PBJ-записи созданы из исходника при запуске. */
static size_t parameter(unsigned char *b, size_t p, unsigned int qualifier,
    unsigned int type, unsigned int reg, unsigned int mask, unsigned char name)
{
    b[p++] = FVM_PBJ_OP_PARAMETER;
    b[p++] = (unsigned char)qualifier;
    b[p++] = (unsigned char)type;
    b[p++] = (unsigned char)reg;
    b[p++] = (unsigned char)(reg >> 8);
    b[p++] = (unsigned char)mask;
    b[p++] = name;
    b[p++] = 0;
    return p;
}


/* EN: Emit signed32 constant or ordinary 8-byte wire instruction.
 * RU: Записать signed32-константу или обычную 8-байтовую команду. */
static size_t load(unsigned char *b, size_t p, unsigned long bits)
{
    unsigned int i;

    b[p++] = FVM_PBJ_OP_LOAD;
    b[p++] = 3;
    b[p++] = 128;
    b[p++] = 0x80;
    for (i = 0; i < 4; ++i) {
        b[p++] = (unsigned char)(bits >> (8 * i));
    }
    return p;
}


static size_t op(unsigned char *b, size_t p, unsigned int code,
    unsigned int dst, unsigned int mode, unsigned int src, unsigned int swizzle)
{
    b[p++] = (unsigned char)code;
    b[p++] = (unsigned char)dst;
    b[p++] = (unsigned char)(dst >> 8);
    b[p++] = (unsigned char)mode;
    b[p++] = (unsigned char)src;
    b[p++] = (unsigned char)(src >> 8);
    b[p++] = (unsigned char)swizzle;
    b[p++] = 0;
    return p;
}


/* EN: Check both exact integer comparisons before converting their results
 * to float. The bool is raw, and float inputs share register index 1.
 * RU: Проверить точные целые сравнения до преобразования результатов во float.
 * Bool сырой, а float-входы используют тот же индекс регистра 1. */
static size_t program(unsigned char *b)
{
    size_t p = 5;

    p = parameter(b, p, 1, 9, 0x8001, 12, 'a');
    p = parameter(b, p, 1, 13, 0x8002, 8, 'b');
    p = parameter(b, p, 1, 2, 1, 12, 'c');
    p = parameter(b, p, 2, 4, 0, 15, 'y');
    p = load(b, p, 16777217UL);
    p = op(b, p, 0x28, 0x8001, 0x80, 0x8003, 0);
    p = op(b, p, 0x1f, 0, 0x80, 0x8000, 0);
    p = load(b, p, 0x80000000UL);
    p = op(b, p, 0x28, 0x8001, 0x40, 0x8003, 0);
    p = op(b, p, 0x1f, 0, 0x40, 0x8000, 0);
    p = op(b, p, 0x1f, 0, 0x20, 0x8002, 0);
    p = op(b, p, 0x1d, 0, 0x10, 1, 0);
    return p;
}


/* EN: Log each failed assertion; do not hide failures behind short-circuiting.
 * RU: Сообщать каждую ошибку проверки, не скрывать коротким замыканием. */
static unsigned int checks;
static unsigned int failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) {
        ++failures;
        fprintf(stderr, "failed: %s\n", label);
    }
}


static void bad_declaration(const unsigned char *b, size_t size, size_t offset,
    unsigned char changed, const char *label)
{
    unsigned char copy[128];
    FVM_Pbj *pbj = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;

    memcpy(copy, b, size);
    copy[offset] = changed;
    status = fvm_pbj_open(copy, size, &pbj, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_create(pbj, 1, &plan, &info);
    }
    check(status != FVM_OK && plan == NULL, label);
    fvm_pbj_float_plan_destroy(plan);
    fvm_pbj_close(pbj);
}


/* EN: One invalid input must leave the entire sample unchanged.
 * RU: Один неверный вход должен сохранить весь выходной отсчёт. */
static void bad_input(const FVM_PbjFloatPlan *plan, size_t cell, double value,
    const char *label)
{
    double input[5] = {16777217.0, -2147483648.0, -2.0, 4.5, 6.0};
    float out[4] = {99, 99, 99, 99};

    input[cell] = value;
    check(fvm_pbj_number_plan_run(plan, input, 5, NULL, NULL, out, 4) == FVM_INVALID_ARGUMENT &&
        out[0] == 99 && out[1] == 99 && out[2] == 99 && out[3] == 99, label);
}


/* EN: Grid poll mutates the caller's input, not the snapshot. Cancel sample 2.
 * RU: Опрос сетки меняет вход вызывающего, но не снимок. Отменить отсчёт 2. */
static FVM_Result poll(void *opaque, size_t completed, size_t total)
{
    double *input = (double *)opaque;

    if (total != 3) {
        return FVM_INVALID_ARGUMENT;
    }
    input[0] = 0;
    return completed == 2 ? FVM_ERROR : FVM_OK;
}


int main(void)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t size = program(b);
    double input[5] = {16777217.0, -2147483648.0, -2.0, 4.5, 6.0};
    float narrow[5] = {16777216.0f, -2147483648.0f, -2.0f, 4.5f, 6.0f};
    float out[12] = {99,99,99,99,99,99,99,99,99,99,99,99};
    FVM_Pbj *pbj = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_PbjFloatGrid grid;
    size_t completed = 99;
    FVM_Result status;

    status = fvm_pbj_open(b, size, &pbj, NULL);
    check(status == FVM_OK, "open");
    if (status != FVM_OK) {
        return 1;
    }
    check(fvm_pbj_float_plan_create(pbj, &plan, &info) == FVM_UNSUPPORTED && !plan,
        "legacy constructor");
    check(fvm_pbj_float_plan_create_sampled(pbj, &plan, &info) == FVM_UNSUPPORTED && !plan,
        "legacy sampled constructor");
    status = fvm_pbj_number_plan_create(pbj, 0, &plan, &info);
    check(status == FVM_OK && info.input_count == 5 && info.output_count == 4, "number plan");
    fvm_pbj_close(pbj);
    if (status != FVM_OK) {
        return 1;
    }

    check(fvm_pbj_number_plan_run(plan, input, 5, NULL, NULL, out, 4) == FVM_OK &&
        out[0] == 1 && out[1] == 1 && out[2] == -2 && out[3] == 4.5f,
        "exact input above binary32 precision, minimum, raw bool, float");
    input[0] = 16777216.0;
    check(fvm_pbj_number_plan_run(plan, input, 5, NULL, NULL, out, 4) == FVM_OK &&
        out[0] == 0 && out[1] == 1, "adjacent integer differs");
    input[0] = 2147483647.0;
    check(fvm_pbj_number_plan_run(plan, input, 5, NULL, NULL, out, 4) == FVM_OK &&
        out[0] == 0, "maximum");
    check(fvm_pbj_float_plan_run(plan, narrow, 5, out, 4) == FVM_UNSUPPORTED &&
        out[0] == 0 && out[1] == 1, "legacy runner rejection");
    bad_input(plan, 0, 2147483648.0, "above signed32 range");
    bad_input(plan, 1, -2147483649.0, "below signed32 range");
    bad_input(plan, 2, 1.5, "fractional bool");
    bad_input(plan, 0, HUGE_VAL, "nonfinite int");
    bad_input(plan, 3, (double)FLT_MAX * 2.0, "float range");
    bad_input(plan, 4, -HUGE_VAL, "nonfinite float");

    memset(&grid, 0, sizeof(grid));
    grid.width = 3;
    grid.height = 1;
    grid.coordinate = 0;
    check(fvm_pbj_number_grid_run(plan, &grid, input, 5, NULL, NULL, out, 12,
        NULL, NULL, &completed) == FVM_INVALID_ARGUMENT && completed == 99,
        "integer coordinate rejected");
    grid.coordinate = 3;
    grid.origin_x = 0.5;
    grid.step_x = 1;
    check(fvm_pbj_float_grid_run(plan, &grid, narrow, 5, out, 12, NULL, NULL,
        &completed) == FVM_UNSUPPORTED && completed == 99, "legacy grid rejection");
    input[0] = 16777217.0;
    check(fvm_pbj_number_grid_run(plan, &grid, input, 5, NULL, NULL, out, 12,
        poll, input, &completed) == FVM_ERROR && completed == 2 &&
        out[0] == 1 && out[4] == 1 && out[3] == 0.5f && out[7] == 1.5f &&
        out[8] == 99 && out[11] == 99, "grid snapshot, coordinate, cancellation");
    input[0] = 16777217.0;
    check(fvm_pbj_number_grid_run_range(plan, &grid, input, 5, completed, 1,
        NULL, NULL, out, 12, NULL, NULL, &completed) == FVM_OK &&
        completed == 3 && out[8] == 1 && out[9] == 1 && out[10] == -2 &&
        out[11] == 2.5f && out[3] == 0.5f && out[7] == 1.5f,
        "resume exact mixed numeric input");
    fvm_pbj_float_plan_destroy(plan);

    bad_declaration(b, size, 9, 0, "integer type with float bank");
    bad_declaration(b, size, 10, 8, "wrong integer arity");
    bad_declaration(b, size, 16, 1, "overlapping integer input");
    bad_declaration(b, size, 6, 2, "integer output not admitted");
    bad_declaration(b, size, 7, 12, "string is not numeric input");
    /* EN: Exercise aliases on exact integer, bool and float bindings.
     * RU: Проверить входные алиасы для точных int, bool и float. */
    b[6] = 0;
    b[14] = 255;
    b[22] = 3;
    pbj = NULL;
    plan = NULL;
    input[0] = 16777217.0;
    status = fvm_pbj_open(b, size, &pbj, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_create(pbj, 0, &plan, &info);
    }
    fvm_pbj_close(pbj);
    check(status == FVM_OK && info.input_count == 5 &&
        fvm_pbj_number_plan_run(plan, input, 5, NULL, NULL, out, 4) == FVM_OK &&
        out[0] == 1 && out[1] == 1 && out[2] == -2 && out[3] == 4.5f,
        "normalized aliases in mixed numeric plan");
    fvm_pbj_float_plan_destroy(plan);

    printf("PBJ exact numeric uniform checks: %u, failures: %u\n", checks, failures);
    return failures != 0;
}
