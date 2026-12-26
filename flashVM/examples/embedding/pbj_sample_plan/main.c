/* Copyright (c) 2026 bhgv
 * EN: Execute a source-built image lookup via the common C plan and grid.
 * RU: Выполнить выборку изображения из исходника через общий C-план и сетку.
 */
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_sample_plan.h"


/* EN: Emit a float2 declaration in a PBJ record stream.
 * RU: Записать объявление float2 в поток записей PBJ. */
static size_t parameter(unsigned char *dst, size_t pos, int output,
                        unsigned int reg, const char *name)
{
    size_t count;

    dst[pos++] = FVM_PBJ_OP_PARAMETER;
    dst[pos++] = output ? 2 : 1;
    dst[pos++] = 2;
    dst[pos++] = (unsigned char)reg;
    dst[pos++] = 0;
    dst[pos++] = 12;
    count = strlen(name) + 1;
    memcpy(dst + pos, name, count);
    return pos + count;
}


/* EN: Bind texture index 7 to one immutable float view.
 * RU: Связать индекс текстуры 7 с неизменяемым float-представлением. */
static FVM_Result sample(void *opaque, unsigned int index, FVM_PbjTextureFilter filter,
                        float x, float y, float *result, size_t count)
{
    if (index != 7) {
        return FVM_NOT_FOUND;
    }
    return fvm_pbj_texture_sample((const FVM_PbjTextureView *)opaque, x, y,
        filter, FVM_PBJ_TEXTURE_CLAMP, result, count);
}


/* EN: Build a copy shader and print its 2x2 texture samples.
 * RU: Сформировать шейдер копирования и вывести его отсчёты текстуры 2x2. */
int main(void)
{
    unsigned char bytes[128];
    size_t pos;
    FVM_Pbj *program;
    FVM_PbjFloatPlan *plan;
    FVM_PbjFloatInfo info;
    FVM_PbjTextureView view;
    FVM_PbjFloatGrid grid;
    float cells[8] = {0, 10, 2, 12, 4, 14, 6, 16};
    float coords[2] = {0, 0};
    float output[8];
    FVM_Result status;
    size_t i;

    pos = 0;
    bytes[pos++] = FVM_PBJ_OP_VERSION;
    bytes[pos++] = 1;
    memset(bytes + pos, 0, 3);
    pos += 3;
    pos = parameter(bytes, pos, 0, 0, "_OutCoord");
    pos = parameter(bytes, pos, 1, 1, "output");
    bytes[pos++] = FVM_PBJ_OP_TEXTURE;
    bytes[pos++] = 7;
    bytes[pos++] = 2;
    memcpy(bytes + pos, "pixels", 7);
    pos += 7;
    bytes[pos++] = FVM_PBJ_OP_SAMPLE_NEAREST;
    bytes[pos++] = 1;
    bytes[pos++] = 0;
    bytes[pos++] = 0xc0;
    bytes[pos++] = 0;
    bytes[pos++] = 0;
    bytes[pos++] = 0x10;
    bytes[pos++] = 7;

    program = NULL;
    plan = NULL;
    status = fvm_pbj_open(bytes, pos, &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create_sampled(program, &plan, &info);
    }
    fvm_pbj_close(program);
    view.cells = cells;
    view.cell_count = 8;
    view.width = 2;
    view.height = 2;
    view.channels = 2;
    grid.width = grid.height = 2;
    grid.coordinate = 0;
    grid.origin_x = grid.origin_y = 0.5;
    grid.step_x = grid.step_y = 1;
    if (status == FVM_OK) {
        status = fvm_pbj_float_grid_run_sampled(plan, &grid, coords, 2, sample,
            &view, output, 8, NULL, NULL, NULL);
    }
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_OK) {
        return 1;
    }
    for (i = 0; i < 8; i += 2) {
        printf("%.1f %.1f\n", output[i], output[i + 1]);
    }
    return 0;
}
