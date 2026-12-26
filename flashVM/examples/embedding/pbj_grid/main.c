/* Copyright (c) 2026 bhgv
 * EN: Evaluate a source-built float1 constant on a 2 x 2 grid.
 * RU: Вычислить константу float1 из исходника на сетке 2 x 2.
 */
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_grid.h"


/* EN: Build version-1 PBJ and run a constant sample four times.
 * RU: Сформировать PBJ версии 1 и вычислить константу четыре раза.
 */
int main(void)
{
    unsigned char bytes[64];
    size_t pos;
    FVM_Pbj *program;
    FVM_PbjFloatPlan *plan;
    FVM_PbjFloatInfo info;
    FVM_PbjFloatGrid grid;
    float output[4];
    FVM_Result status;
    size_t samples;

    pos = 0;
    bytes[pos++] = FVM_PBJ_OP_VERSION;
    bytes[pos++] = 1;
    memset(bytes + pos, 0, 3);
    pos += 3;
    bytes[pos++] = FVM_PBJ_OP_PARAMETER;
    bytes[pos++] = 2;  /* EN: Output; RU: выход. */
    bytes[pos++] = 1;  /* EN: float; RU: float. */
    bytes[pos++] = 0;
    bytes[pos++] = 0;
    bytes[pos++] = 8;  /* EN: R lane; RU: канал R. */
    memcpy(bytes + pos, "out", 4);
    pos += 4;
    bytes[pos++] = FVM_PBJ_OP_LOAD;
    bytes[pos++] = 0;
    bytes[pos++] = 0;
    bytes[pos++] = 0x80;
    bytes[pos++] = 0x40; /* EN: Big-endian binary32 2.0; RU: BE binary32 2.0. */
    memset(bytes + pos, 0, 3);
    pos += 3;

    program = NULL;
    plan = NULL;
    status = fvm_pbj_open(bytes, pos, &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    grid.width = 2;
    grid.height = 2;
    grid.coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    grid.origin_x = 0;
    grid.origin_y = 0;
    grid.step_x = 0;
    grid.step_y = 0;
    if (status == FVM_OK) {
        status = fvm_pbj_float_grid_run(plan, &grid, NULL, 0, output, 4,
            NULL, NULL, &samples);
    }
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_OK || samples != 4) {
        return 1;
    }
    printf("PBJ grid: %.1f %.1f %.1f %.1f\n", output[0], output[1], output[2], output[3]);
    return 0;
}
