/* Copyright (c) 2026 bhgv
 * EN: Filter a native source with a borrowed additional PBJ texture.
 * RU: Фильтровать нативный источник с заимствованной дополнительной текстурой PBJ.
 */
#include <stdio.h>
#include "flashvm/pbj_filter_textures.h"


/* EN: Source-built PBJ and caller-owned native texture/grid buffers.
 * Return failure on any rejected stage; release the plan before leaving.
 * RU: PBJ из исходника и буферы текстур/сетки у вызывающего.
 * При отказе вернуть ошибку; перед выходом освободить план. */
int main(void)
{
    /* EN: A nearest RGBA sample from secondary index 2; primary is 7.
     * RU: Ближайшая RGBA-выборка из вторичного индекса 2; основной 7. */
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, '_', 'O', 'u', 't', 'C', 'o', 'o', 'r', 'd', 0,
        FVM_PBJ_OP_PARAMETER, 2, 4, 1, 0, 15, 'o', 'u', 't', 0,
        FVM_PBJ_OP_TEXTURE, 7, 4, 's', 'r', 'c', 0,
        FVM_PBJ_OP_TEXTURE, 2, 4, 't', 'e', 'x', 0,
        FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0, 0xf0, 0, 0, 0x10, 2
    };
    const float color[] = {1, 0, 0, 1, 0, 0, 1, 1}; /* EN: Red/blue. / RU: Красный/синий. */
    const double uniforms[] = {0, 0};             /* EN: Replaced XY. / RU: Подставляемые XY. */
    unsigned char green[] = {0, 255, 0, 255};     /* EN: Primary pixel. / RU: Основной пиксель. */
    unsigned char output[12];                    /* EN: Three RGBA cells. / RU: Три RGBA-пикселя. */
    float primary[4];                            /* EN: Source snapshot. / RU: Снимок источника. */
    float staged[12];                            /* EN: Complete output grid. / RU: Целая сетка. */
    FVM_Pbj *decoded;                             /* EN: Decode owner. / RU: Владелец декодера. */
    FVM_PbjFloatPlan *plan;                       /* EN: Compiled owner. / RU: Владелец плана. */
    FVM_PbjFloatInfo info;                        /* EN: Plan arity. / RU: Арность. */
    FVM_PbjFilterTextureBinding binding;          /* EN: Borrow color. / RU: Заимствовать color. */
    FVM_PbjFilterTextureSet set;                  /* EN: Borrow binding. / RU: Заимствовать binding. */
    FVM_PbjFilterRender request = {0};            /* EN: One application. / RU: Одно применение. */
    FVM_RasterSurface source;                    /* EN: One input. / RU: Один вход. */
    FVM_RasterSurface target;                    /* EN: Expanded output. / RU: Расширенный выход. */
    FVM_Result status;
    size_t i;

    source.pixels = green;
    source.width = source.height = 1;
    source.stride = 4;
    target.pixels = output;
    target.width = 3;
    target.height = 1;
    target.stride = 12;
    decoded = NULL;
    plan = NULL;
    status = fvm_pbj_open(code, sizeof(code), &decoded, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_create_profile(decoded,
            FVM_PBJ_NUMBER_SAMPLED | FVM_PBJ_NUMBER_ZERO_OUTPUT, &plan, &info);
    }
    fvm_pbj_close(decoded);
    if (status != FVM_OK) {
        return 1;
    }

    /* EN: Index 2 has two packed RGBA float pixels; index 7 is supplied
     * from the source raster by the render service, not by this set.
     * RU: Индекс 2 имеет два float RGBA-пикселя; индекс 7 предоставляет
     * сервис из входного растра, а не эта таблица. */
    binding.index = 2;
    binding.view.cells = color;
    binding.view.cell_count = 8;
    binding.view.width = 2;
    binding.view.height = 1;
    binding.view.channels = 4;
    status = fvm_pbj_filter_texture_set_init(plan, 7, &binding, 1, &set);
    if (status == FVM_OK) {
        request.plan = plan;
        request.input = uniforms;
        request.input_count = info.input_count;
        request.coordinate = 0;
        request.source_index = 7;
        request.extensions.right = 2;
        request.transparent = 1;
        request.extra = fvm_pbj_filter_texture_set_sample;
        request.extra_opaque = &set;
        status = fvm_pbj_filter_render_rgba8(&request, &source, sizeof(green), &target, sizeof(output),
            primary, 4, staged, 12);
    }
    fvm_pbj_float_plan_destroy(plan);
    if (status != FVM_OK) {
        fprintf(stderr, "Filter failed: %d\n", status);
        return 1;
    }
    /* EN: The second texture paints red and blue, then an outside center
     * returns transparent. The green primary is not the sampled texture.
     * RU: Вторая текстура даёт красный и синий, затем внешний центр даёт
     * прозрачность. Основной зелёный не выбирается программой. */
    for (i = 0; i < 3; ++i) {
        printf("%u,%u,%u,%u\n", (unsigned)output[i * 4], (unsigned)output[i * 4 + 1],
            (unsigned)output[i * 4 + 2], (unsigned)output[i * 4 + 3]);
    }
    return 0;
}
