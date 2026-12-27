/* Copyright (c) 2026 bhgv
 * EN: Native RGBA filter execution with source-generated PBJ and failure probes.
 * RU: Нативный RGBA-фильтр с PBJ из исходников и проверками отказов.
 */
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_filter_render.h"


/* EN: Report failed case. / RU: Сообщить о неудачной проверке. */
static int check(int ok, const char *label)
{
    if (!ok) {
        fprintf(stderr, "PBJ filter render: %s\n", label);
    }
    return ok;
}


/* EN: Compile a source-generated nearest-sampling RGBA shader, optionally
 * using a second declared texture. Free the decoder before executing.
 * RU: Скомпилировать RGBA-шейдер ближайшей выборки, при необходимости
 * используя вторую текстуру. Освободить декодер до исполнения.
 */
static FVM_Result make_plan(int extra, FVM_PbjFloatPlan **plan, FVM_PbjFloatInfo *info)
{
    const unsigned char header[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, '_', 'O', 'u', 't', 'C', 'o', 'o', 'r', 'd', 0,
        FVM_PBJ_OP_PARAMETER, 2, 4, 1, 0, 15, 'o', 'u', 't', 0,
        FVM_PBJ_OP_TEXTURE, 7, 4, 's', 'r', 'c', 0
    };
    const unsigned char extra_texture[] = {FVM_PBJ_OP_TEXTURE, 8, 4, 't', 'e', 'x', 0};
    unsigned char instruction[] = {FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0, 0xf0, 0, 0, 0x10, 7};
    unsigned char bytes[128];
    size_t size;
    FVM_Pbj *decoded;
    FVM_Result result;

    memcpy(bytes, header, sizeof(header));
    size = sizeof(header);
    if (extra) {
        memcpy(bytes + size, extra_texture, sizeof(extra_texture));
        size += sizeof(extra_texture);
        instruction[7] = 8;
    }
    memcpy(bytes + size, instruction, sizeof(instruction));
    size += sizeof(instruction);
    decoded = NULL;
    result = fvm_pbj_open(bytes, size, &decoded, NULL);
    if (result == FVM_OK) {
        result = fvm_pbj_number_plan_create(decoded, 1, plan, info);
    }
    fvm_pbj_close(decoded);
    return result;
}


/* EN: Cancel at the last output sample. / RU: Отменить на последнем отсчёте. */
static FVM_Result cancel_last(void *opaque, size_t completed, size_t total)
{
    size_t *calls;

    calls = (size_t *)opaque;
    ++*calls;
    return completed + 1 == total ? FVM_ERROR : FVM_OK;
}


/* EN: Provide a deterministic additional texture, optionally failing.
 * RU: Предоставить определённую дополнительную текстуру с возможным отказом.
 */
static FVM_Result sample_extra(void *opaque, unsigned int index, FVM_PbjTextureFilter filter,
    float x, float y, float *result, size_t count)
{
    int *remaining;

    remaining = (int *)opaque;
    (void)filter;
    (void)x;
    (void)y;
    if (index != 8 || count != 4 || *remaining == 0) {
        return FVM_NOT_FOUND;
    }
    --*remaining;
    result[0] = 1;
    result[1] = 0;
    result[2] = 1;
    result[3] = 0.5f;
    return FVM_OK;
}


/* EN: Exercise complete clipped publication, in-place aliasing and rollback.
 * RU: Проверить отсечённую публикацию, применение на месте и откат.
 */
int main(void)
{
    unsigned char input[18] = {
        255, 0, 0, 255, 0, 255, 0, 128, 99, 99,
        0, 0, 255, 255, 255, 255, 255, 64
    };
    unsigned char output[57];
    unsigned char expected[57];
    unsigned char previous[57];
    FVM_RasterSurface source;
    FVM_RasterSurface destination;
    FVM_PbjFilterRender request = {0};
    FVM_PbjFloatPlan *plan;
    FVM_PbjFloatInfo info;
    double uniforms[2] = {0, 0};
    float texture[16];
    float stage[48];
    size_t calls;
    int remaining;
    int ok;

    plan = NULL;
    if (!check(make_plan(0, &plan, &info) == FVM_OK &&
        info.input_count == 2 && info.output_count == 4, "compile sample program")) {
        return 1;
    }
    source.pixels = input;
    source.width = source.height = 2;
    source.stride = 10;
    destination.pixels = output;
    destination.width = 4;
    destination.height = 3;
    destination.stride = 19;
    request.plan = plan;
    request.input = uniforms;
    request.input_count = 2;
    request.coordinate = 0;
    request.source_index = 7;
    request.x = 1;
    request.transparent = 1;
    request.extensions.left = request.extensions.right = request.extensions.bottom = 1;
    memset(output, 42, sizeof(output));
    memset(expected, 42, sizeof(expected));
    memset(expected, 0, 16);
    memset(expected + 19, 0, 16);
    memset(expected + 38, 0, 16);
    memcpy(expected + 4, input, 8);
    memcpy(expected + 23, input + 10, 8);
    ok = check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &destination, sizeof(output), texture, 16, stage, 48) == FVM_OK &&
        memcmp(output, expected, sizeof(output)) == 0, "native extended pitched filter");
    memcpy(previous, output, sizeof(output));
    request.poll = cancel_last;
    calls = 0;
    request.poll_opaque = &calls;
    ok = check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &destination, sizeof(output), texture, 16, stage, 48) == FVM_ERROR && calls == 12 &&
        memcmp(output, previous, sizeof(output)) == 0, "late cancel leaves target unchanged") && ok;
    ok = check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &destination, 53, texture, 16, stage, 48) == FVM_INVALID_ARGUMENT && calls == 12 &&
        memcmp(output, previous, sizeof(output)) == 0, "short target rejected before poll") && ok;
    ok = check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &destination, sizeof(output), texture, 16, stage, 47) == FVM_INVALID_ARGUMENT &&
        memcmp(output, previous, sizeof(output)) == 0, "short scratch rejected") && ok;
    request.extensions.left = -3;
    request.extensions.right = 0;
    ok = check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &destination, sizeof(output), NULL, 0, NULL, 0) == FVM_OK && calls == 12 &&
        memcmp(output, previous, sizeof(output)) == 0, "empty extent needs no scratch") && ok;
    request.poll = NULL;
    request.extensions.left = request.extensions.right = request.extensions.bottom = 0;
    memcpy(previous, input, sizeof(input));
    ok = check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &source, sizeof(input), texture, 16, stage, 16) == FVM_OK &&
        memcmp(input, previous, 4) == 0 && memcmp(input + 4, previous, 4) == 0 &&
        memcmp(input + 10, previous + 10, 4) == 0 && memcmp(input + 14, previous + 10, 4) == 0 &&
        input[8] == 99 && input[9] == 99, "shifted in-place copy uses snapshot") && ok;
    fvm_pbj_float_plan_destroy(plan);

    plan = NULL;
    if (!check(make_plan(1, &plan, &info) == FVM_OK, "compile second texture program")) {
        return 1;
    }
    request.plan = plan;
    request.x = 0;
    memcpy(previous, output, sizeof(output));
    ok = check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &destination, sizeof(output), texture, 16, stage, 16) == FVM_INVALID_ARGUMENT &&
        memcmp(output, previous, sizeof(output)) == 0, "require extra bindings") && ok;
    request.extra = sample_extra;
    request.extra_opaque = &remaining;
    remaining = 3;
    ok = check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &destination, sizeof(output), texture, 16, stage, 16) == FVM_NOT_FOUND &&
        memcmp(output, previous, sizeof(output)) == 0, "extra texture failure rollback") && ok;
    remaining = 4;
    ok = check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &destination, sizeof(output), texture, 16, stage, 16) == FVM_OK &&
        output[0] == 255 && output[1] == 0 && output[2] == 255 && output[3] == 128 &&
        output[19] == 255 && output[20] == 0 && output[21] == 255 && output[22] == 128 &&
        output[8] == previous[8] && output[18] == previous[18],
        "extra texture routing and clip") && ok;
    fvm_pbj_float_plan_destroy(plan);

    if (ok) {
        puts("PBJ native filter render: extensions, alias, callback, cancel and atomic clip passed");
    }
    return ok ? 0 : 1;
}
