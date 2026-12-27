/* Copyright (c) 2026 bhgv
 * EN: Source-generated textured PBJ plan, callback and grid regression.
 * RU: Текстурный PBJ-план из исходников, выборка и регрессия сетки.
 */
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_sample_plan.h"

typedef struct SampleState {
    FVM_PbjTextureView view;     /* EN: Borrowed finite pixels; RU: заимствованные конечные пиксели. */
    FVM_PbjTextureBorder border; /* EN: Edge policy; RU: политика границ. */
    size_t calls;                /* EN: Successful callback count; RU: число успешных вызовов. */
    size_t fail_at;              /* EN: Inject failure at this call; RU: отказ на этом вызове. */
    unsigned int index;          /* EN: Expected wire index; RU: ожидаемый индекс текстуры. */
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
    if (index != state->index || state->calls == state->fail_at) {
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


/* EN: Emit an explicitly typed register with a possible wide wire mask.
 * RU: Записать типизированный регистр с возможной широкой маской. */
static size_t parameter(unsigned char *bytes, size_t at, unsigned int qualifier,
                        unsigned int type, unsigned int reg, unsigned int mask)
{
    bytes[at++] = FVM_PBJ_OP_PARAMETER;
    bytes[at++] = (unsigned char)qualifier;
    bytes[at++] = (unsigned char)type;
    bytes[at++] = (unsigned char)reg;
    bytes[at++] = 0;
    bytes[at++] = (unsigned char)mask;
    bytes[at++] = (unsigned char)('a' + reg);
    bytes[at++] = 0;
    return at;
}


/* EN: Source-authored variations of wide scalar operations.
 * RU: Исходные варианты широких скалярных операций.
 */
#define WIDE_BROADCAST 0 /* EN: Scalar broadcast division; RU: деление с размножением. */
#define WIDE_UNIFORM 1   /* EN: Expose uniform padding; RU: показать дополнение входа. */
#define WIDE_SAMPLE 2    /* EN: Expose sample padding; RU: показать дополнение выборки. */
#define WIDE_DEAD 3      /* EN: Unread padding after divide; RU: нечитаемое дополнение после деления. */
#define WIDE_VISIBLE 4   /* EN: Padding in output; RU: дополнение в выходе. */
#define WIDE_READ 5      /* EN: Read a padded result later; RU: прочитать дополненный результат позже. */
#define WIDE_REAL 6      /* EN: Real write to otherwise dead lane; RU: реальная запись в мёртвый канал. */
#define WIDE_OVERWRITE 7 /* EN: Replace padded results before output; RU: заменить дополненные результаты до вывода. */


/* EN: Emit a scalar LOAD of zero to selected channels at register 2.
 * RU: Записать скалярную LOAD нуля в выбранные каналы регистра 2.
 */
static size_t load_zero(unsigned char *bytes, size_t at, unsigned int mask)
{
    bytes[at++] = FVM_PBJ_OP_LOAD;
    bytes[at++] = 2;
    bytes[at++] = 0;
    bytes[at++] = (unsigned char)(mask << 4);
    memset(bytes + at, 0, 4);
    return at + 4;
}


/* EN: Emit a full RGBA sample and exercise declared and physical widths.
 * RU: Записать выборку RGBA и проверить объявленную и физическую ширину.
 */
static size_t wide_wire(unsigned char *bytes, unsigned int channels, int padding_mode)
{
    size_t at;
    unsigned int outputs;

    at = 0;
    outputs = (padding_mode == WIDE_UNIFORM || padding_mode == WIDE_SAMPLE ||
        padding_mode == WIDE_VISIBLE || padding_mode == WIDE_OVERWRITE) ? 4 : channels;
    bytes[at++] = FVM_PBJ_OP_VERSION;
    bytes[at++] = 1;
    memset(bytes + at, 0, 3);
    at += 3;
    at = parameter(bytes, at, 1, 2, 0, 12);
    at = parameter(bytes, at, 1, 1, 1, 15);
    at = parameter(bytes, at, 2, outputs, 2, (15U << (4 - outputs)) & 15U);
    bytes[at++] = FVM_PBJ_OP_TEXTURE;
    bytes[at++] = 7;
    bytes[at++] = (unsigned char)channels;
    memcpy(bytes + at, "image", 6);
    at += 6;
    bytes[at++] = FVM_PBJ_OP_SAMPLE_NEAREST;
    bytes[at++] = 2;
    bytes[at++] = 0;
    bytes[at++] = 0xf1;
    bytes[at++] = 0;
    bytes[at++] = 0;
    bytes[at++] = 0x10;
    bytes[at++] = 7;
    if (padding_mode == WIDE_SAMPLE) {
        return at;
    }
    if (padding_mode == WIDE_REAL) {
        at = load_zero(bytes, at, 4);
    }
    bytes[at++] = padding_mode == WIDE_UNIFORM ? 0x1d : 0x05;
    bytes[at++] = 2;
    bytes[at++] = 0;
    bytes[at++] = 0xf3;
    bytes[at++] = 1;
    bytes[at++] = 0;
    bytes[at++] = padding_mode == WIDE_BROADCAST ? 0 : 0x1b;
    bytes[at++] = 0;
    if (padding_mode == WIDE_READ) {
        /* EN: Aliasing swizzle reads the former green result into red.
         * RU: Самоперестановка читает прежний зелёный результат в красный. */
        bytes[at++] = 0x1d;
        bytes[at++] = 2;
        bytes[at++] = 0;
        bytes[at++] = 0x80;
        bytes[at++] = 2;
        bytes[at++] = 0;
        bytes[at++] = 0x40;
        bytes[at++] = 0;
    } else if (padding_mode == WIDE_OVERWRITE) {
        at = load_zero(bytes, at, 7);
    }
    return at;
}


/* EN: Compile original PBJ bytes and compare a two-row sampled grid.
 * Callback sees declared channels, not the four-register write width.
 * RU: Скомпилировать исходные байты PBJ, сравнить сетку из двух строк.
 * Функция выборки получает объявленные каналы, не ширину регистра.
 */
static int wide_grid(const unsigned char *bytes, size_t length, unsigned int channels,
                     unsigned int texture_index, int padding_mode)
{
    FVM_Pbj *program;
    FVM_PbjFloatPlan *p;
    FVM_PbjFloatInfo info;
    FVM_PbjFloatGrid grid;
    FVM_Result status;
    SampleState state;
    float cells[24];
    float result[24];
    float input[3] = {0, 0, 2};
    size_t i;
    size_t done;
    int ok;

    program = NULL;
    p = NULL;
    status = fvm_pbj_open(bytes, length, &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create_sampled(program, &p, &info);
    }
    fvm_pbj_close(program);
    if (!check(status == FVM_OK, "wide sample and scalar uniform admission")) {
        return 0;
    }
    if (!check(info.input_count == 3 && info.output_count == ((padding_mode == WIDE_UNIFORM || padding_mode == WIDE_SAMPLE) ? 4U : channels) &&
        fvm_pbj_float_texture_channels(p, texture_index) == channels,
        "public counts exclude uniform padding")) {
        fvm_pbj_float_plan_destroy(p);
        return 0;
    }
    for (i = 0; i < 24; ++i) {
        cells[i] = (float)(i + 1);
        result[i] = -1;
    }
    state.view.cells = cells;
    state.view.cell_count = 24;
    state.view.width = 12U / channels;
    state.view.height = 2;
    state.view.channels = channels;
    state.border = FVM_PBJ_TEXTURE_CLAMP;
    state.calls = 0;
    state.fail_at = (size_t)-1;
    state.index = texture_index;
    if (padding_mode == WIDE_UNIFORM) {
        ok = check(fvm_pbj_float_plan_run_sampled(p, input, 3, sample, &state, result, 4) == FVM_OK &&
            result[0] == 2 && result[1] == 0 && result[2] == 0 && result[3] == 0,
            "explicit RGBA uniform zero padding");
    } else if (padding_mode == WIDE_SAMPLE) {
        ok = check(fvm_pbj_float_plan_run_sampled(p, input, 3, sample, &state, result, 4) == FVM_OK &&
            result[0] == 1 && result[1] == 2 && result[2] == 0 && result[3] == 0,
            "explicit RGBA sample zero padding");
    } else {
        grid.width = state.view.width;
        grid.height = state.view.height;
        grid.coordinate = 0;
        grid.origin_x = grid.origin_y = 0.5;
        grid.step_x = grid.step_y = 1;
        done = 0;
        ok = check(fvm_pbj_float_grid_run_sampled(p, &grid, input, 3, sample, &state,
            result, 24, NULL, NULL, &done) == FVM_OK &&
            done == grid.width * grid.height && state.calls == done, "wide sample grid");
        for (i = 0; i < 24; ++i) {
            ok = check(result[i] == cells[i] * 0.5f, "raw grid cell") && ok;
        }
    }
    fvm_pbj_float_plan_destroy(p);
    return ok;
}


/* EN: Failure remains transactional for observed or real arithmetic.
 * RU: Для наблюдаемой или реальной арифметики ошибка оставляет выход неизменным.
 */
static int padding_case(int mode, float divisor, FVM_Result expected, int fail_sample)
{
    unsigned char bytes[128];
    FVM_Pbj *program;
    FVM_PbjFloatPlan *p;
    FVM_PbjFloatInfo info;
    SampleState state;
    float cell = 6;
    float input[3] = {0, 0, 2};
    float output[4] = {91, 92, 93, 94};
    FVM_Result status;
    int ok;

    program = NULL;
    p = NULL;
    status = fvm_pbj_open(bytes, wide_wire(bytes, 1, mode), &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create_sampled(program, &p, &info);
    }
    fvm_pbj_close(program);
    if (!check(status == FVM_OK, "padding diagnostic plan")) {
        return 0;
    }
    state.view.cells = &cell;
    state.view.cell_count = 1;
    state.view.width = 1;
    state.view.height = 1;
    state.view.channels = 1;
    state.index = 7;
    state.border = FVM_PBJ_TEXTURE_CLAMP;
    state.calls = 0;
    state.fail_at = fail_sample ? 0 : (size_t)-1;
    input[2] = divisor;
    status = fvm_pbj_float_plan_run_sampled(p, input, 3, sample, &state, output, info.output_count);
    ok = check(status == expected && state.calls == (fail_sample ? 0U : 1U),
        "padding diagnostic result");
    if (expected == FVM_OK) {
        ok = check(output[0] == 3 && output[1] == 0 &&
            output[2] == 0 && output[3] == 0, "overwrite before output") && ok;
    } else {
        ok = check(output[0] == 91 && output[1] == 92 &&
            output[2] == 93 && output[3] == 94, "padding diagnostic rollback") && ok;
    }
    fvm_pbj_float_plan_destroy(p);
    return ok;
}


/* EN: Independently authored cases exercise widths one through four.
 * RU: Независимые исходные случаи проверяют ширину от одного до четырёх. */
static int wide_cases(void)
{
    unsigned char bytes[128];
    unsigned int channels;
    int ok;

    ok = 1;
    for (channels = 1; channels <= 4; ++channels) {
        ok = wide_grid(bytes, wide_wire(bytes, channels, WIDE_BROADCAST), channels, 7, WIDE_BROADCAST) && ok;
    }
    ok = wide_grid(bytes, wide_wire(bytes, 2, WIDE_UNIFORM), 2, 7, WIDE_UNIFORM) && ok;
    ok = wide_grid(bytes, wide_wire(bytes, 2, WIDE_SAMPLE), 2, 7, WIDE_SAMPLE) && ok;
    ok = wide_grid(bytes, wide_wire(bytes, 1, WIDE_DEAD), 1, 7, WIDE_DEAD) && ok;
    ok = padding_case(WIDE_VISIBLE, 2, FVM_ERROR, 0) && ok;
    ok = padding_case(WIDE_READ, 2, FVM_ERROR, 0) && ok;
    ok = padding_case(WIDE_REAL, 2, FVM_ERROR, 0) && ok;
    ok = padding_case(WIDE_DEAD, 0, FVM_ERROR, 0) && ok;
    ok = padding_case(WIDE_DEAD, 2, FVM_NOT_FOUND, 1) && ok;
    ok = padding_case(WIDE_OVERWRITE, 2, FVM_OK, 0) && ok;
    return ok;
}


/* EN: Optional external reference files are the original float1/2/3/4 PBJ,
 * supplied by a caller from a pinned test checkout, never tracked here.
 * RU: Необязательные внешние эталоны — исходные PBJ float1/2/3/4, переданные
 * вызывающим из закреплённой ревизии тестов, не хранятся здесь. */
static int wide_reference(const char *path, unsigned int channels)
{
    FILE *file;
    unsigned char bytes[4096];
    size_t length;
    int ok;

    file = fopen(path, "rb");
    if (file == NULL) {
        return check(0, "cannot open external shader");
    }
    length = fread(bytes, 1, sizeof(bytes), file);
    ok = !ferror(file) && length > 0 && feof(file);
    fclose(file);
    return check(ok, "external shader size") && wide_grid(bytes, length, channels, 0, 0);
}


/* EN: Check both plan constructors, sampling modes, grid and error rollback.
 * RU: Проверить оба конструктора, режимы выборки, сетку и откат при ошибках. */
int main(int argc, char **argv)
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
    state.index = 7;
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
    ok = wide_cases() && ok;
    if (argc == 5) {
        ok = wide_reference(argv[1], 1) && ok;
        ok = wide_reference(argv[2], 2) && ok;
        ok = wide_reference(argv[3], 3) && ok;
        ok = wide_reference(argv[4], 4) && ok;
    } else if (argc == 4) {
        ok = wide_reference(argv[1], 2) && ok;
        ok = wide_reference(argv[2], 3) && ok;
        ok = wide_reference(argv[3], 4) && ok;
    } else if (argc != 1) {
        ok = check(0, "usage: pbj_sample_plan [[float1.pbj] float2.pbj float3.pbj float4.pbj]") && ok;
    }
    if (ok) {
        puts("PBJ sampled plan texture descriptors, wide masks, nearest/linear grid and rollback passed");
    }
    return ok ? 0 : 1;
}
