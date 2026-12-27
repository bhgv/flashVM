/* Copyright (c) 2026 bhgv
 * EN: Historical selected-output initialization and control bank validation.
 * RU: Историческое обнуление выбранного выхода и проверка банков управления.
 */
#include "flashvm/pbj_number_plan.h"
#include "flashvm/pbj_info.h"
#include <stdio.h>
#include <stdlib.h>


/* EN: Report one failed contract, avoiding assertion-only tests.
 * RU: Сообщить о нарушении контракта без проверок только через assert. */
static int check(int ok, const char *label)
{
    if (!ok) {
        fprintf(stderr, "PBJ Player 10: %s\n", label);
    }
    return ok;
}


/* EN: Compile a strict or profile plan, preserve outputs on errors and
 * evaluate two samples against four selected output cells.
 * RU: Скомпилировать строгий или профильный план, сохранить выходы при отказе
 * и проверить два отсчёта по четырём выбранным ячейкам. */
static int source_cases(void)
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 2, FVM_PBJ_TYPE_FLOAT4, 0, 0, 15, 'o', 0,
        FVM_PBJ_OP_LOAD, 0, 0, 0x40, 0x3f, 0, 0, 0,
        FVM_PBJ_OP_LOAD, 0, 0, 0x10, 0x3f, 0x80, 0, 0
    };
    const unsigned char invalid_temp[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 2, FVM_PBJ_TYPE_FLOAT4, 0, 0, 15, 'o', 0,
        0x1d, 0, 0, 0x80, 1, 0, 0, 0
    };
    const unsigned char earlier_output[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 2, FVM_PBJ_TYPE_FLOAT, 1, 0, 8, 'a', 0,
        FVM_PBJ_OP_PARAMETER, 2, FVM_PBJ_TYPE_FLOAT4, 0, 0, 15, 'b', 0,
        0x1d, 0, 0, 0x80, 1, 0, 0, 0
    };
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    float output[4] = {9, 9, 9, 9};
    int ok;
    unsigned int i;

    info.input_count = 77;
    info.output_count = 88;
    info.operation_count = 99;
    ok = check(fvm_pbj_open(code, sizeof(code), &program, NULL) == FVM_OK, "open partial output");
    if (ok) {
        ok = check(fvm_pbj_number_plan_create(program, 0, &plan, &info) == FVM_INVALID_ARGUMENT &&
            plan == NULL && info.input_count == 77 && info.output_count == 88 &&
            info.operation_count == 99, "legacy constructor remains strict");
    }
    if (ok) {
        ok = check(fvm_pbj_number_plan_create_profile(program, 4U, &plan, &info) == FVM_INVALID_ARGUMENT &&
            plan == NULL && info.input_count == 77, "unknown profile flags");
    }
    if (ok) {
        ok = check(fvm_pbj_number_plan_create_profile(program, FVM_PBJ_NUMBER_ZERO_OUTPUT,
            &plan, &info) == FVM_OK && info.output_count == 4 && info.input_count == 0,
            "historical selected output profile");
    }
    for (i = 0; ok && i < 2; ++i) {
        output[0] = output[1] = output[2] = output[3] = 9;
        ok = check(fvm_pbj_number_plan_run(plan, NULL, 0, NULL, NULL, output, 4) == FVM_OK &&
            output[0] == 0 && output[1] == 0.5f && output[2] == 0 && output[3] == 1,
            "unwritten selected lanes are zero each sample");
    }
    fvm_pbj_float_plan_destroy(plan);
    fvm_pbj_close(program);
    plan = NULL;
    program = NULL;
    ok = check(fvm_pbj_open(invalid_temp, sizeof(invalid_temp), &program, NULL) == FVM_OK &&
        fvm_pbj_number_plan_create_profile(program, FVM_PBJ_NUMBER_ZERO_OUTPUT,
            &plan, &info) == FVM_INVALID_ARGUMENT && plan == NULL, "temporary still uninitialized") && ok;
    fvm_pbj_close(program);
    program = NULL;
    ok = check(fvm_pbj_open(earlier_output, sizeof(earlier_output), &program, NULL) == FVM_OK &&
        fvm_pbj_number_plan_create_profile(program, FVM_PBJ_NUMBER_ZERO_OUTPUT,
            &plan, &info) == FVM_INVALID_ARGUMENT && plan == NULL, "earlier output not implicitly initialized") && ok;
    fvm_pbj_float_plan_destroy(plan);
    fvm_pbj_close(program);
    return ok;
}


/* EN: Test all eight destination/true/false bank patterns and both condition
 * banks from structurally valid original records, including wide swizzle bits.
 * RU: Проверить восемь сочетаний банков назначения/истины/лжи и оба банка
 * условия на структурных исходных записях, включая широкий swizzle. */
static int banks(void)
{
    unsigned char select[16] = {FVM_PBJ_OP_SELECT, 0, 0, 0x80, 0, 0x80, 0xe4, 0,
        0, 0, 0xe4, 0, 0, 0, 0xe4, 0};
    unsigned char branch[16] = {FVM_PBJ_OP_IF, 0, 0, 0, 0, 0x80, 0xe4, 0,
        FVM_PBJ_OP_ENDIF, 0, 0, 0, 0, 0, 0, 0};
    FVM_Pbj *program;
    FVM_Result expected;
    unsigned int mask;
    unsigned int condition;
    int ok = check(fvm_pbj_validate_control_banks(NULL) == FVM_INVALID_ARGUMENT, "null program");

    for (condition = 0; condition < 2; ++condition) {
        for (mask = 0; mask < 8; ++mask) {
            select[2] = (unsigned char)((mask & 4U) ? 0x80 : 0);
            select[5] = (unsigned char)(condition ? 0x80 : 0);
            select[9] = (unsigned char)((mask & 2U) ? 0x80 : 0);
            select[13] = (unsigned char)((mask & 1U) ? 0x80 : 0);
            expected = condition && (mask == 0 || mask == 7) ? FVM_OK : FVM_INVALID_ARGUMENT;
            program = NULL;
            ok = check(fvm_pbj_open(select, sizeof(select), &program, NULL) == FVM_OK &&
                fvm_pbj_validate_control_banks(program) == expected, "SELECT bank pattern") && ok;
            fvm_pbj_close(program);
        }
        branch[5] = (unsigned char)(condition ? 0x80 : 0);
        program = NULL;
        ok = check(fvm_pbj_open(branch, sizeof(branch), &program, NULL) == FVM_OK &&
            fvm_pbj_validate_control_banks(program) == (condition ? FVM_OK : FVM_INVALID_ARGUMENT),
            "IF condition bank") && ok;
        fvm_pbj_close(program);
    }
    return ok;
}


/* EN: Open one independent historical file outside the repository.
 * RU: Открыть один независимый исторический файл вне репозитория. */
static FVM_Pbj *file_program(const char *path)
{
    unsigned char bytes[4096];
    FVM_Pbj *program = NULL;
    size_t size;
    FILE *file = fopen(path, "rb");

    if (file == NULL) {
        return NULL;
    }
    size = fread(bytes, 1, sizeof(bytes), file);
    if (!feof(file) || ferror(file) || fvm_pbj_open(bytes, size, &program, NULL) != FVM_OK) {
        program = NULL;
    }
    fclose(file);
    return program;
}


/* EN: Compare independent scalar and wide integer condition programs.
 * Wide cases use the first swizzle lane and distinguish IF nonzero from
 * SELECT equality to one. Scalar fixtures leave the red output unwritten.
 * RU: Сравнить независимые скалярные и широкие целые условия.
 * Широкие берут первый канал swizzle, IF проверяет неноль, SELECT — единицу.
 * Скалярные эталоны не записывают красный выход. */
static int historical_run(const char *path, int select, int wide)
{
    FVM_Pbj *program = file_program(path);
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    double input[4];
    float output[4];
    const int cases[][4] = {{0, 0, 0, 0}, {1, 0, 0, 0}, {0, 1, 0, 0},
        {0, 0, 1, 0}, {0, 0, 0, 1}, {2, 0, 0, 0}, {0, 0, 0, 2},
        {1, 0, 0, 2}, {-1, -1, 0, 0}};
    size_t i;
    size_t j;
    int first;
    int alpha;
    int ok = check(program != NULL && fvm_pbj_validate_control_banks(program) == FVM_OK &&
        fvm_pbj_number_plan_create_profile(program, FVM_PBJ_NUMBER_ZERO_OUTPUT, &plan, &info) == FVM_OK &&
        info.output_count == 4 && info.input_count == (wide ? 4U : 2U), path);

    for (i = 0; ok && i < sizeof(cases) / sizeof(*cases); ++i) {
        for (j = 0; j < 4; ++j) {
            input[j] = cases[i][j];
        }
        if (!wide) {
            input[1] = input[0];
        }
        first = select ? input[0] == 1 : input[0] != 0;
        alpha = select ? input[3] == 1 : input[3] != 0;
        ok = check(fvm_pbj_number_plan_run(plan, input, info.input_count, NULL, NULL, output, 4) == FVM_OK &&
            output[0] == (wide ? first : 0) && output[1] == first &&
            output[2] == (wide ? alpha : first) && output[3] == 1, path);
    }
    fvm_pbj_float_plan_destroy(plan);
    fvm_pbj_close(program);
    return ok;
}


/* EN: Optional external oracle: four valid IF/SELECT, two invalid float
 * conditions, eight SELECT destination/choice bank combinations.
 * RU: Необязательный внешний эталон: четыре IF/SELECT, два неверных float
 * условия, восемь сочетаний банков назначения и вариантов SELECT. */
int main(int argc, char **argv)
{
    int ok = source_cases() && banks();
    int i;
    FVM_Pbj *program;
    FVM_Result expected;

    if (argc != 1 && argc != 15) {
        return 2;
    }
    if (argc == 15) {
        for (i = 1; i <= 4; ++i) {
            ok = historical_run(argv[i], i == 2 || i == 4, i >= 3) && ok;
        }
        for (i = 5; i < argc; ++i) {
            program = file_program(argv[i]);
            expected = i == 7 || i == 14 ? FVM_OK : FVM_INVALID_ARGUMENT;
            ok = check(program != NULL && fvm_pbj_validate_control_banks(program) == expected, argv[i]) && ok;
            fvm_pbj_close(program);
        }
    }
    if (ok) {
        puts("PBJ selected output and historical control banks passed");
    }
    return ok ? 0 : 1;
}
