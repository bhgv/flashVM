/* Copyright (c) 2026 bhgv
 * EN: Apply an original nearest-sampling PBJ shader to pitched native RGBA.
 * RU: Применить оригинальный PBJ-шейдер ближайшей выборки к нативному RGBA.
 */
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_filter_render.h"


/* EN: Decode the source-authored wire instructions and compile the CPU plan.
 * RU: Декодировать команды формата из исходника и создать CPU-план.
 */
static FVM_Result create_plan(FVM_PbjFloatPlan **plan, FVM_PbjFloatInfo *info)
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, '_', 'O', 'u', 't', 'C', 'o', 'o', 'r', 'd', 0,
        FVM_PBJ_OP_PARAMETER, 2, 4, 1, 0, 15, 'o', 'u', 't', 0,
        FVM_PBJ_OP_TEXTURE, 7, 4, 's', 'r', 'c', 0,
        FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0, 0xf0, 0, 0, 0x10, 7
    };
    FVM_Pbj *program = NULL;
    FVM_Result status;

    status = fvm_pbj_open(code, sizeof(code), &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_create(program, 1, plan, info);
    }
    fvm_pbj_close(program);
    return status;
}


/* EN: Run a one-pixel image with left/right expansion and print three pixels.
 * RU: Исполнить фильтр пикселя с расширением слева/справа и вывести три пикселя.
 */
int main(void)
{
    unsigned char input[4] = {23, 45, 67, 255};
    unsigned char output[14];
    float texture[4];
    float result[12];
    double uniform[2] = {0, 0};
    FVM_RasterSurface source;
    FVM_RasterSurface target;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_PbjFilterRender request = {0};
    FVM_Result status;
    size_t i;

    if (create_plan(&plan, &info) != FVM_OK) {
        return 1;
    }
    /* EN: Prepare named source binding and independent output storage.
     * RU: Подготовить привязку источника и независимый выходной буфер. */
    source.pixels = input;
    source.width = source.height = 1;
    source.stride = 4;
    memset(output, 42, sizeof(output));
    target.pixels = output;
    target.width = 3;
    target.height = 1;
    target.stride = 14;
    request.plan = plan;
    request.input = uniform;
    request.input_count = info.input_count;
    request.coordinate = 0;
    request.source_index = 7;
    request.x = 1;
    request.extensions.left = request.extensions.right = 1;
    request.transparent = 1;

    /* EN: Run the full native filter; the target changes only after success.
     * RU: Исполнить весь нативный фильтр; цель меняется лишь после успеха. */
    status = fvm_pbj_filter_render_rgba8(&request, &source, sizeof(input),
        &target, sizeof(output), texture, 4, result, 12);
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_OK) {
        return 2;
    }
    for (i = 0; i < 12; i += 4) {
        printf("%u %u %u %u\n", (unsigned int)output[i], (unsigned int)output[i + 1],
            (unsigned int)output[i + 2], (unsigned int)output[i + 3]);
    }
    printf("padding: %u %u\n", (unsigned int)output[12], (unsigned int)output[13]);
    return 0;
}
