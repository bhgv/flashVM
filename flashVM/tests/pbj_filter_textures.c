/* Copyright (c) 2026 bhgv
 * EN: Detached multi-texture PBJ binding admission and callback regression.
 * RU: Регрессия допуска и выборки независимых нескольких текстур PBJ.
 */
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_filter_textures.h"


/* EN: Return the condition and report failure text.
 * RU: Вернуть условие и сообщить текст отказа. */
static int check(int ok, const char *description)
{
    if (!ok) {
        fprintf(stderr, "Filter texture set: %s\n", description);
    }
    return ok;
}


/* EN: Compile a source-generated plan with RGBA main at 7, RGBA extra at 2,
 * and a declared scalar at 250. The program samples extra index 2.
 * RU: Скомпилировать план: основной RGBA 7, дополнительный RGBA 2 и
 * объявленный скаляр 250. Программа выбирает дополнительный индекс 2. */
static FVM_Result plan_create(FVM_PbjFloatPlan **plan)
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, '_', 'O', 'u', 't', 'C', 'o', 'o', 'r', 'd', 0,
        FVM_PBJ_OP_PARAMETER, 2, 4, 1, 0, 15, 'o', 'u', 't', 0,
        FVM_PBJ_OP_TEXTURE, 7, 4, 's', 'r', 'c', 0,
        FVM_PBJ_OP_TEXTURE, 2, 4, 't', 'e', 'x', 0,
        FVM_PBJ_OP_TEXTURE, 250, 1, 's', 'c', 'a', 'l', 'a', 'r', 0,
        FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0, 0xf0, 0, 0, 0x10, 2
    };
    FVM_Pbj *decoded;
    FVM_PbjFloatInfo info;
    FVM_Result status;

    decoded = NULL;
    status = fvm_pbj_open(code, sizeof(code), &decoded, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_number_plan_create_profile(decoded,
            FVM_PBJ_NUMBER_SAMPLED | FVM_PBJ_NUMBER_ZERO_OUTPUT, plan, &info);
    }
    fvm_pbj_close(decoded);
    return status;
}


/* EN: Check complete indexed binding, callback borders and raster output.
 * RU: Проверить точную привязку по индексу, границы выборки и результат растра. */
int main(void)
{
    const float color[] = {1, 0, 0, 1, 0, 0, 1, 1};
    const float scalar[] = {0.25f};
    const double input[] = {0, 0};
    unsigned char source_pixels[] = {0, 255, 0, 255, 0, 255, 0, 255};
    unsigned char target_pixels[12];
    const unsigned char expected[] = {255, 0, 0, 255, 0, 0, 255, 255, 0, 0, 0, 0};
    FVM_RasterSurface source;
    FVM_RasterSurface target;
    FVM_PbjFloatPlan *plan;
    FVM_PbjFilterTextureSet set;
    FVM_PbjFilterTextureBinding entries[2];
    FVM_PbjFilterRender request = {0};
    float sampled[4];
    float primary[8];
    float output[12];
    int ok;

    plan = NULL;
    if (!check(plan_create(&plan) == FVM_OK, "compile original plan")) {
        return 1;
    }
    /* EN: Bind in reverse declaration order, leaving primary to the renderer.
     * RU: Привязать в обратном порядке, оставив основной рендереру. */
    entries[0].index = 250;
    entries[0].view.cells = scalar;
    entries[0].view.cell_count = 1;
    entries[0].view.width = entries[0].view.height = entries[0].view.channels = 1;
    entries[1].index = 2;
    entries[1].view.cells = color;
    entries[1].view.cell_count = 8;
    entries[1].view.width = 2;
    entries[1].view.height = 1;
    entries[1].view.channels = 4;
    ok = check(fvm_pbj_filter_texture_set_init(plan, 7, entries, 2, &set) == FVM_OK,
        "unordered exact bindings");
    ok &= check(fvm_pbj_filter_texture_set_sample(&set, 2, FVM_PBJ_TEXTURE_LINEAR,
        1, 0.5f, sampled, 4) == FVM_OK && sampled[0] == 0.5f && sampled[2] == 0.5f &&
        sampled[3] == 1, "linear sample by wire index");
    sampled[0] = 9;
    ok &= check(fvm_pbj_filter_texture_set_sample(&set, 7, FVM_PBJ_TEXTURE_NEAREST,
        0.5f, 0.5f, sampled, 4) == FVM_NOT_FOUND && sampled[0] == 9, "primary absent");
    ok &= check(fvm_pbj_filter_texture_set_sample(&set, 2, FVM_PBJ_TEXTURE_NEAREST,
        -0.5f, 0.5f, sampled, 4) == FVM_OK && sampled[0] == 0 && sampled[3] == 0,
        "secondary has zero border");
    ok &= check(fvm_pbj_filter_texture_set_init(plan, 7, entries, 1, &set) == FVM_INVALID_ARGUMENT &&
        set.views[2] == &entries[1].view && set.views[250] == &entries[0].view,
        "missing binding leaves old table intact");
    entries[1].index = 250;
    ok &= check(fvm_pbj_filter_texture_set_init(plan, 7, entries, 2, &set) == FVM_INVALID_ARGUMENT,
        "duplicate binding rejected");
    entries[1].index = 7;
    ok &= check(fvm_pbj_filter_texture_set_init(plan, 7, entries, 2, &set) == FVM_INVALID_ARGUMENT,
        "primary replacement rejected");
    entries[1].index = 2;
    entries[1].view.cell_count = 7;
    ok &= check(fvm_pbj_filter_texture_set_init(plan, 7, entries, 2, &set) == FVM_INVALID_ARGUMENT,
        "malformed cell count rejected");
    entries[1].view.cell_count = 8;
    ok &= check(fvm_pbj_filter_texture_set_init(plan, 250, entries, 2, &set) == FVM_UNSUPPORTED,
        "primary requires RGBA");
    ok &= check(fvm_pbj_filter_texture_set_init(plan, 7, entries, 2, &set) == FVM_OK,
        "restore correct table");
    source.pixels = source_pixels;
    source.width = 2;
    source.height = 1;
    source.stride = 8;
    target.pixels = target_pixels;
    target.width = 3;
    target.height = 1;
    target.stride = 12;
    memset(target_pixels, 42, sizeof(target_pixels));
    request.plan = plan;
    request.input = input;
    request.input_count = 2;
    request.coordinate = 0;
    request.source_index = 7;
    request.extensions.right = 1;
    request.transparent = 1;
    request.extra = fvm_pbj_filter_texture_set_sample;
    request.extra_opaque = &set;
    ok &= check(fvm_pbj_filter_render_rgba8(&request, &source, sizeof(source_pixels),
        &target, sizeof(target_pixels), primary, 8, output, 12) == FVM_OK &&
        memcmp(target_pixels, expected, sizeof(expected)) == 0,
        "additional texture drives complete extended raster");
    fvm_pbj_float_plan_destroy(plan);
    return ok ? 0 : 1;
}
