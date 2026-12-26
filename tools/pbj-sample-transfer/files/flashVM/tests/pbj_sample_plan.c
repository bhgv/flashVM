/* Copyright (c) 2026 bhgv
 * EN: Source-generated textured PBJ plan, callback and grid regression.
 * RU: Текстурный PBJ-план из исходников, выборка и регрессия сетки.
 */
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_sample_plan.h"

typedef struct SampleState {
    FVM_PbjTextureView view;
    FVM_PbjTextureBorder border;
    size_t calls;
    size_t fail_at;
} SampleState;


/* EN: Report check failures. / RU: Сообщить о неудачной проверке. */
static int check(int ok, const char *label)
{
    if (!ok) {
        fprintf(stderr, "PBJ sampled plan: %s\n", label);
    }
    return ok;
}


/* EN: Write float2 input or output register, mask RG.
 * RU: Записать входной или выходной регистр float2, маска RG. */
static size_t declare(unsigned char *bytes, size_t at, int output,
                      unsigned int reg, const char *name)
{
    size_t length;

    bytes[at++] = FVM_PBJ_OP_PARAMETER;
    bytes[at++] = output ? 2 : 1;
    bytes[at++] = 2;
    bytes[at++] = (unsigned char)reg;
    bytes[at++] = 0;
    bytes[at++] = 12;
    length = strlen(name) + 1;
    memcpy(bytes + at, name, length);
    return at + length;
}


/* EN: Construct a texture index 7 and an output sample instruction.
 * RU: Сформировать текстуру с индексом 7 и команду выходной выборки. */
static size_t wire(unsigned char *bytes, unsigned int opcode, unsigned int channels,
                   unsigned int source)
{
    size_t at;

    at = 0;
    bytes[at++] = FVM_PBJ_OP_VERSION;
    bytes[at++] = 1;
    memset(bytes + at, 0, 3);
    at += 3;
    at = declare(bytes, at, 0, 0, "_OutCoord");
    at = declare(bytes, at, 1, 1, "output");
    bytes[at++] = FVM_PBJ_OP_TEXTURE;
    bytes[at++] = 7;
    bytes[at++] = (unsigned char)channels;
    memcpy(bytes + at, "image", 6);
    at += 6;
    bytes[at++] = (unsigned char)opcode;
    bytes[at++] = 1;
    bytes[at++] = 0;
    bytes[at++] = 0xc0;
    bytes[at++] = (unsigned char)source;
    bytes[at++] = 0;
    bytes[at++] = 0x10;
    bytes[at++] = 7;
    return at;
}


/* EN: Use the common counted texture view for this host callback.
 * RU: Использовать общее представление текстуры для выборки хоста. */
static FVM_Result sample(void *opaque, unsigned int index, FVM_PbjTextureFilter filter,
                        float x, float y, float *result, size_t count)
{
    SampleState *state;

    state = (SampleState *)opaque;
    if (index != 7 || state->calls == state->fail_at) {
        return FVM_NOT_FOUND;
    }
    ++state->calls;
    return fvm_pbj_texture_sample(&state->view, x, y, filter, state->border,
        result, count);
}


/* EN: Construct original or sampled plan, releasing source before return.
 * RU: Построить исходный или текстурный план, освободить источник до возврата. */
static FVM_Result plan(unsigned int op, unsigned int channels, unsigned int source,
                       int sampled, FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info)
{
    unsigned char bytes[128];
    size_t length;
    FVM_Pbj *program;
    FVM_Result status;

    program = NULL;
    length = wire(bytes, op, channels, source);
    status = fvm_pbj_open(bytes, length, &program, NULL);
    if (status == FVM_OK) {
        status = sampled ? fvm_pbj_float_plan_create_sampled(program, out, info) :
            fvm_pbj_float_plan_create(program, out, info);
    }
    fvm_pbj_close(program);
    return status;
}


/* EN: Check both plan constructors, sampling modes, grid and error rollback.
 * RU: Проверить оба конструктора, режимы выборки, сетку и откат при ошибках. */
int main(void)
{
    FVM_PbjFloatPlan *p;
    FVM_PbjFloatInfo info;
    FVM_PbjFloatGrid grid;
    SampleState state;
    float cells[8] = {0, 10, 2, 12, 4, 14, 6, 16};
    float input[2] = {1, 1};
    float output[8] = {91, 92, 93, 94, 95, 96, 97, 98};
    size_t completed;
    int ok;

    p = NULL;
    info.input_count = 99;
    ok = check(plan(FVM_PBJ_OP_SAMPLE_NEAREST, 2, 0, 0, &p, &info) == FVM_UNSUPPORTED &&
        p == NULL && info.input_count == 99, "legacy constructor rejects texture");
    ok = check(plan(FVM_PBJ_OP_SAMPLE_NEAREST, 3, 0, 1, &p, &info) == FVM_UNSUPPORTED &&
        p == NULL && info.input_count == 99, "incompatible sample arity") && ok;
    ok = check(plan(FVM_PBJ_OP_SAMPLE_NEAREST, 2, 2, 1, &p, &info) == FVM_INVALID_ARGUMENT &&
        p == NULL && info.input_count == 99, "uninitialized coordinates") && ok;
    if (!check(plan(FVM_PBJ_OP_SAMPLE_NEAREST, 2, 0, 1, &p, &info) == FVM_OK,
        "sampled plan construction")) {
        return 1;
    }
    ok = check(info.input_count == 2 && info.output_count == 2 && info.operation_count == 1 &&
        fvm_pbj_float_texture_channels(p, 7) == 2 &&
        fvm_pbj_float_texture_channels(p, 0) == 0 &&
        fvm_pbj_float_texture_channels(p, 256) == 0, "texture descriptor") && ok;
    ok = check(fvm_pbj_float_plan_run(p, input, 2, output, 2) == FVM_UNSUPPORTED &&
        output[0] == 91 && output[1] == 92, "missing sampling callback") && ok;
    state.view.cells = cells;
    state.view.cell_count = 8;
    state.view.width = 2;
    state.view.height = 2;
    state.view.channels = 2;
    state.border = FVM_PBJ_TEXTURE_CLAMP;
    state.calls = 0;
    state.fail_at = (size_t)-1;
    ok = check(fvm_pbj_float_plan_run_sampled(p, input, 2, sample, &state, output, 2) == FVM_OK &&
        output[0] == 6 && output[1] == 16 && state.calls == 1, "nearest sample callback") && ok;

    grid.width = grid.height = 2;
    grid.coordinate = 0;
    grid.origin_x = grid.origin_y = 0.5;
    grid.step_x = grid.step_y = 1;
    completed = 99;
    ok = check(fvm_pbj_float_grid_run(p, &grid, input, 2, output, 8, NULL, NULL,
        &completed) == FVM_UNSUPPORTED && completed == 99 && output[0] == 6,
        "legacy grid rejects sampled plan without mutation") && ok;
    ok = check(fvm_pbj_float_grid_run_sampled(p, &grid, input, 2, sample, &state,
        output, 8, NULL, NULL, &completed) == FVM_OK && completed == 4 &&
        memcmp(output, cells, sizeof(cells)) == 0, "nearest grid all pixels") && ok;
    state.calls = 0;
    state.fail_at = 1;
    output[2] = 77;
    ok = check(fvm_pbj_float_grid_run_sampled(p, &grid, input, 2, sample, &state,
        output, 8, NULL, NULL, &completed) == FVM_NOT_FOUND && completed == 1 &&
        output[2] == 77, "failed sample stops before writing") && ok;
    fvm_pbj_float_plan_destroy(p);
    p = NULL;

    if (!check(plan(FVM_PBJ_OP_SAMPLE_LINEAR, 2, 0, 1, &p, &info) == FVM_OK,
        "linear plan construction")) {
        return 1;
    }
    state.calls = 0;
    state.fail_at = (size_t)-1;
    ok = check(fvm_pbj_float_plan_run_sampled(p, input, 2, sample, &state, output, 2) == FVM_OK &&
        output[0] == 3 && output[1] == 13, "linear sample callback") && ok;
    fvm_pbj_float_plan_destroy(p);
    if (ok) {
        puts("PBJ sampled plan texture descriptors, nearest/linear grid and rollback passed");
    }
    return ok ? 0 : 1;
}
