/* Copyright (c) 2026 bhgv
 * EN: Evaluate a source-defined two-coordinate PBJ program in affine and mapped slices.
 * RU: Вычислить PBJ-программу двух координат из исходника аффинными и отображаемыми срезами.
 */
#include <stdio.h>
#include "flashvm/pbj_info.h"
#include "flashvm/pbj_number_plan.h"


/* EN: Map an absolute pixel center through a simple rational transform.
 * opaque points to a positive depth increment. Write x/y only for visible
 * points; row 1, column 0 is hidden. No ownership or VM access.
 * RU: Отобразить абсолютный центр пикселя рациональным преобразованием.
 * opaque указывает на положительный шаг глубины. Записать x/y только для
 * видимых точек; строка 1, столбец 0 скрыты. Без владения и доступа к VM.
 */
static FVM_Result projected(void *opaque, size_t column, size_t row, double *x, double *y)
{
    const double depth = 1.0 + column * *(const double *)opaque; /* EN: Reciprocal divisor. / RU: Делитель. */
    if (row == 1 && column == 0) {
        return FVM_NOT_FOUND; /* EN: Skip this sample entirely. / RU: Пропустить отсчёт. */
    }
    *x = (column + 0.5) / depth; /* EN: Local horizontal coordinate. / RU: Локальная X. */
    *y = (row + 0.5) / depth; /* EN: Local vertical coordinate. / RU: Локальная Y. */
    return FVM_OK;
}


/* EN: Reuse the same borrowed plan/grid/input; execute two mapped ranges
 * with one hidden point. Print mask and coordinates only after full success.
 * Return 0 on success; 1 on execution or value mismatch.
 * RU: Повторно использовать заимствованные план/сетку/вход; выполнить
 * два интервала с одной скрытой точкой. Печать только после полного успеха.
 * Результат 0 при успехе, 1 при ошибке исполнения или значений.
 */
static int mapped_grid(const FVM_PbjFloatPlan *plan, const FVM_PbjFloatGrid *grid,
    const double *input)
{
    double depth_step = 1.0; /* EN: Borrowed callback state. / RU: Состояние callback. */
    float out[8] = {-9,-9,-9,-9,-9,-9,-9,-9}; /* EN: Private staging. / RU: Частный буфер. */
    unsigned char mask[4] = {9,9,9,9}; /* EN: Untouched marker. / RU: Признак нетронутого. */
    const float expected[8] = {0.5f,0.5f,0.75f,0.25f,0,0,0.75f,0.75f};
    const unsigned char expected_mask[4] = {1,1,0,1};
    size_t i;
    size_t next = 0;
    FVM_Result status = fvm_pbj_number_grid_run_mapped_range(plan, grid, projected, &depth_step,
        input, 2, 0, 3, NULL, NULL, out, 8, mask, 4, NULL, NULL, &next);
    if (status != FVM_OK || next != 3 || out[6] != -9 || mask[3] != 9) {
        fprintf(stderr, "Mapped grid first slice failed: %d\n", (int)status);
        return 1;
    }
    /* EN: Resume using absolute next index, including the hidden third sample.
     * RU: Продолжить по абсолютному индексу с учётом скрытого третьего отсчёта. */
    status = fvm_pbj_number_grid_run_mapped_range(plan, grid, projected, &depth_step,
        input, 2, next, 1, NULL, NULL, out, 8, mask, 4, NULL, NULL, &next);
    if (status != FVM_OK || next != 4) {
        fprintf(stderr, "Mapped grid resume failed: %d\n", (int)status);
        return 1;
    }
    for (i = 0; i < 4; ++i) {
        if (mask[i] != expected_mask[i] || out[i * 2] != expected[i * 2] ||
            out[i * 2 + 1] != expected[i * 2 + 1]) {
            fprintf(stderr, "Unexpected mapped sample %lu\n", (unsigned long)i);
            return 1;
        }
    }
    for (i = 0; i < 4; ++i) {
        printf("mapped %u (%.2f, %.2f)\n", (unsigned int)mask[i], out[i * 2], out[i * 2 + 1]);
    }
    return 0;
}


/* EN: Open a float2 coordinate-copy program, create an independent plan,
 * run two adjacent ranges and check the complete output. No external files.
 * RU: Открыть программу копирования float2, создать независимый план,
 * вычислить два соседних диапазона и проверить полный выход. Без файлов.
 */
int main(void)
{
    /* EN: Version, two declarations and MOV r1.rg, r0.rg.
     * RU: Версия, два объявления и MOV r1.rg, r0.rg. */
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, 'x', 'y', 0,
        FVM_PBJ_OP_PARAMETER, 2, 2, 1, 0, 12, 'o', 'u', 't', 0,
        0x1d, 1, 0, 0xc1, 0, 0, 0x10, 0
    };
    const double input[2] = {0, 0};
    const FVM_PbjFloatGrid grid = {2, 2, 0, 0.5, 0.5, 1, 1};
    const float expected[8] = {0.5f, 0.5f, 1.5f, -2.5f, 2.5f, 1.5f, 3.5f, -1.5f};
    float out[8] = {-9, -9, -9, -9, -9, -9, -9, -9};
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    size_t next = 0;
    size_t i;
    FVM_Result status = fvm_pbj_open(code, sizeof(code), &program, NULL);

    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_create(program, 0, &plan, &info);
    }
    fvm_pbj_close(program);
    if (status == FVM_OK) {
        status = fvm_pbj_number_grid_run_affine_range(plan, &grid, 2, -3,
            input, 2, 0, 2, NULL, NULL, out, 8, NULL, NULL, &next);
    }
    if (status == FVM_OK && next == 2 && out[4] == -9 && out[7] == -9) {
        status = fvm_pbj_number_grid_run_affine_range(plan, &grid, 2, -3,
            input, 2, next, 2, NULL, NULL, out, 8, NULL, NULL, &next);
    }
    if (status != FVM_OK || next != 4) {
        fvm_pbj_float_plan_destroy(plan);
        fprintf(stderr, "Affine PBJ grid failed: %d\n", (int)status);
        return 1;
    }
    for (i = 0; i < 8; ++i) {
        if (out[i] != expected[i]) {
            fprintf(stderr, "Unexpected coordinate at %lu\n", (unsigned long)i);
            fvm_pbj_float_plan_destroy(plan);
            return 1;
        }
    }
    for (i = 0; i < 8; i += 2) {
        printf("(%.1f, %.1f)\n", out[i], out[i + 1]);
    }
    i = mapped_grid(plan, &grid, input); /* EN: Reuse immutable plan. / RU: Повторное использование плана. */
    fvm_pbj_float_plan_destroy(plan); /* EN: Last borrowed call has ended. / RU: Последний вызов завершён. */
    return (int)i;
}
