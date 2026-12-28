/* Copyright (c) 2026 bhgv
 * EN: Independent reference 2x/4x/8x coverage, D24S8, resolve and rollback.
 * RU: Независимые проверки покрытия, D24S8, resolve и отката для 2x/4x/8x.
 */
#include "flashvm/graphics_multisample.h"
#include "flashvm/graphics_target.h"
#include "flashvm/graphics_atf.h"
#include "flashvm/graphics_stencil.h"
#include "graphics_program_fixture.h"
#include <stdlib.h>


static const Operand Position = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Vertex / Вершина. */
static const Operand Constant = {AGAL_CONSTANT, 0, IDENTITY}; /* Color / Цвет. */
static const Operand Unused = {0, 0, 0}; /* Unused operand / Пустой операнд. */


/* EN: Check exact D24S8 sample bytes, independently of implementation.
 * RU: Проверить точные байты D24S8 независимо от реализации. */
static int depth_sample(const unsigned char *p, unsigned long depth, unsigned int stencil)
{
    return p[0] == (unsigned char)depth && p[1] == (unsigned char)(depth >> 8U) &&
        p[2] == (unsigned char)(depth >> 16U) && p[3] == stencil;
}


/* EN: Budget, configuration rollback, independent clear and context loss.
 * RU: Бюджет, откат настройки, раздельная очистка и потеря контекста. */
static int storage(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDeviceInfo info;
    const FVM_RasterColor color = {9, 8, 7, 255};
    unsigned char depth[64];
    unsigned char pixels[16];
    size_t i;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    config.byte_limit = 160UL;
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == 0U);
    CHECK(fvm_graphics_device_configure_reference_multisample(device, 2, 2, 4, 1) == FVM_OK);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 160UL);
    CHECK(fvm_graphics_device_reference_samples(device) == 4U);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, color, 0.5, 23) == FVM_OK);
    memset(depth, 0xcd, sizeof(depth));
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth) - 1U) == FVM_INVALID_ARGUMENT && depth[0] == 0xcd);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK);
    for (i = 0; i < sizeof(depth); i += 4U)
    {
        CHECK(depth_sample(depth + i, 0x800000UL, 23));
    }
    CHECK(fvm_graphics_device_configure_reference_multisample(device, 2, 2, 3, 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_configure_reference_multisample(device, 2, 2, 4, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_configure_reference_multisample(device, 3, 2, 4, 1) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.width == 2 && info.used_bytes == 160UL);
    CHECK(fvm_graphics_device_reference_samples(device) == 4U);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (i = 0; i < sizeof(pixels); i += 4U)
    {
        CHECK(pixels[i] == 9 && pixels[i + 1U] == 8 && pixels[i + 2U] == 7 && pixels[i + 3U] == 255);
    }
    CHECK(fvm_graphics_device_configure_reference_multisample(device, 2, 2, 2, 0) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 64UL);
    CHECK(fvm_graphics_device_reference_samples(device) == 2U && !fvm_graphics_device_has_reference_depth(device));
    CHECK(fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == 1U);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 48UL);
    CHECK(fvm_graphics_device_configure_reference_multisample(device, 2, 2, 4, 1) == FVM_OK);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == 0U);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && !info.used_bytes);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == 0U);
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Create two complementary screen-space triangles with unequal depth.
 * RU: Два дополняющих экранных треугольника с разной глубиной. */
static int geometry(FVM_GraphicsDevice *device, FVM_GraphicsHandle *ib, FVM_GraphicsHandle *program)
{
    static const unsigned long words[] = {
        0xbf800000UL, 0x3f800000UL, 0x3e800000UL, 0x3f800000UL,
        0x3f800000UL, 0x3f800000UL, 0x3e800000UL, 0x3f800000UL,
        0xbf800000UL, 0xbf800000UL, 0x3e800000UL, 0x3f800000UL,
        0x3f800000UL, 0x3f800000UL, 0x3f400000UL, 0x3f800000UL,
        0x3f800000UL, 0xbf800000UL, 0x3f400000UL, 0x3f800000UL,
        0xbf800000UL, 0xbf800000UL, 0x3f400000UL, 0x3f800000UL
    }; /* Binary32 wire position / Позиция. */
    static const unsigned char order[] = {0,0,1,0,2,0,3,0,4,0,5,0,0,0,1,0,9,0}; /* Last invalid / Последний неверен. */
    unsigned char wire[sizeof(words) / sizeof(words[0]) * 4U];
    size_t i;
    FVM_GraphicsHandle vertex_buffer;
    Movie vertex;
    Movie fragment;
    for (i = 0; i < sizeof(words) / sizeof(words[0]); ++i)
    {
        unsigned int j;
        for (j = 0; j < 4U; ++j)
        {
            wire[i * 4U + j] = (unsigned char)(words[i] >> (j * 8U));
        }
    }
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 6, 4, &vertex_buffer) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, vertex_buffer, 0, 6, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vertex_buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 9, 1, ib) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, *ib, 0, 9, order, sizeof(order)) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Position, Unused);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Constant, Unused);
    CHECK(fvm_graphics_program_create(device, program) == FVM_OK);
    CHECK(upload(device, *program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, *program) == FVM_OK);
    return 1;
}


/* EN: Fail only at the whole-surface resolve budget, after raster work.
 * RU: Отказать только при бюджете полного resolve после растеризации. */
typedef struct ResolveStop
{
    size_t units; /* Whole sample count / Число проб. */
    int stopped; /* Denial observed / Подтверждение отказа. */
} ResolveStop;


/* EN: A deterministic external denial; no device re-entry.
 * RU: Детерминированный внешний отказ без входа в устройство. */
static FVM_Result stop_resolve(void *state, size_t units)
{
    ResolveStop *stop = (ResolveStop *)state;
    if (units == stop->units)
    {
        stop->stopped = 1;
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN: Independent expected sample coverage for x+y<2 in a 2x2 viewport.
 * RU: Независимое ожидаемое покрытие проб x+y<2 в viewport 2x2. */
static int first_triangle(unsigned int pixel, unsigned int sample, unsigned int samples)
{
    const int covered = samples == 2U ? sample == 0U :
        samples == 4U ? sample == 0U || sample == 2U :
        sample == 0U || sample == 1U || sample == 3U || sample == 5U;
    return pixel == 0U || (pixel != 3U && covered);
}


/* EN: Render both sides in separate transactions. Verify that per-sample
 * depth, stencil and color persist, not a reconstruction from resolved RGBA.
 * RU: Нарисовать две стороны отдельными транзакциями. Проверить сохранение
 * depth, stencil и цвета проб, а не восстановление из разрешённого RGBA. */
static int raster(unsigned int samples)
{
    const FVM_RasterColor blue = {0,0,255,255};
    const FVM_RasterColor white = {255,255,255,255};
    const float red[] = {1,0,0,1};
    const float green[] = {0,1,0,1};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle ib;
    FVM_GraphicsHandle program;
    FVM_GraphicsHandle texture;
    FVM_GraphicsPipelineState state;
    unsigned char front[16];
    unsigned char back[16];
    unsigned char depth_saved[128];
    unsigned char depth[128];
    unsigned int pixel;
    unsigned int s;
    ResolveStop stop;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure_reference_multisample(device, 2, 2, samples, 1) == FVM_OK);
    CHECK(geometry(device, &ib, &program));
    CHECK(fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK);
    state.depth_test = 1;
    state.depth_write = 1;
    state.compare = FVM_GRAPHICS_COMPARE_LESS;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_actions(device, FVM_GRAPHICS_CULL_FRONT_AND_BACK,
        FVM_GRAPHICS_COMPARE_ALWAYS, FVM_GRAPHICS_STENCIL_SET, FVM_GRAPHICS_STENCIL_KEEP,
        FVM_GRAPHICS_STENCIL_KEEP) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_reference(device, 11, 255, 255) == FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, blue, 1.0, 7) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, red, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, front, sizeof(front)) == FVM_OK && front[0] == 0 && front[3] == 0);
    CHECK(fvm_graphics_device_copy_render_target(device, back, 2, 2, 8, sizeof(back), 0) == FVM_OK);
    CHECK(back[0] == 255 && back[2] == 0 && back[4] == 128 && back[6] == 128 &&
        back[8] == 128 && back[10] == 128 && back[12] == 0 && back[14] == 255);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth_saved, sizeof(depth_saved)) == FVM_OK);
    for (pixel = 0; pixel < 4U; ++pixel)
    {
        for (s = 0; s < samples; ++s)
        {
            const int covered = first_triangle(pixel, s, samples);
            CHECK(depth_sample(depth_saved + (pixel * samples + s) * 4U,
                covered ? 0x400000UL : 0xffffffUL, covered ? 11U : 7U));
        }
    }
    CHECK(fvm_graphics_device_set_stencil_reference(device, 19, 255, 255) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, green, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 3, 2) == FVM_INVALID_ARGUMENT);
    stop.units = 4U * samples;
    stop.stopped = 0;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 3, 1, stop_resolve, &stop) == FVM_ERROR && stop.stopped);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
        !memcmp(depth, depth_saved, 4U * samples * 4U));
    CHECK(fvm_graphics_device_copy_render_target(device, front, 2, 2, 8, sizeof(front), 0) == FVM_OK &&
        !memcmp(front, back, sizeof(back)));
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 3, 1) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, front, sizeof(front)) == FVM_OK && !memcmp(front, back, sizeof(back)));
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK);
    for (pixel = 0; pixel < 4U; ++pixel)
    {
        for (s = 0; s < samples; ++s)
        {
            const int covered = first_triangle(pixel, s, samples);
            CHECK(depth_sample(depth + (pixel * samples + s) * 4U,
                covered ? 0x400000UL : 0xbfffffUL, covered ? 11U : 19U));
        }
    }
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, front, sizeof(front)) == FVM_OK);
    CHECK(front[0] == 255 && front[1] == 0 && front[2] == 0 &&
        front[4] == 128 && front[5] == 128 && front[6] == 0 &&
        front[8] == 128 && front[9] == 128 && front[10] == 0 &&
        front[12] == 0 && front[13] == 255 && front[14] == 0);
    CHECK(fvm_graphics_texture_create(device, 2, 2, 1, 1, &texture) == FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture(device, texture, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == 1U);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, white, 0.0, 3) == FVM_OK);
    CHECK(fvm_graphics_device_set_render_back(device) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == samples);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth_saved, sizeof(depth_saved)) == FVM_OK &&
        !memcmp(depth, depth_saved, 4U * samples * 4U));
    CHECK(fvm_graphics_device_copy_render_target(device, back, 2, 2, 8, sizeof(back), 0) == FVM_OK &&
        !memcmp(back, front, sizeof(front)));
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_COLOR, white, 0, 0) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth_saved, sizeof(depth_saved)) == FVM_OK &&
        !memcmp(depth, depth_saved, 4U * samples * 4U));
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, front, sizeof(front)) == FVM_OK);
    for (pixel = 0; pixel < sizeof(front); ++pixel)
    {
        CHECK(front[pixel] == 255U);
    }
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Repeated scoped draws retain depth, stencil and color samples;
 * resolved cube face/level updates are independent from the back and other
 * faces. External upload invalidates only the matching active image.
 * RU: Scoped draw сохраняет depth/stencil/цвет проб; обновление грани/уровня
 * независимо от back и других граней. Upload инвалидирует только свою цель. */
static int raster_texture(unsigned int samples)
{
    const FVM_RasterColor purple = {7,8,9,255};
    const FVM_RasterColor unused = {0,0,0,0};
    const float red[] = {1,0,0,1};
    const float green[] = {0,1,0,1};
    const unsigned char blue[] = {0,0,255,255, 0,0,255,255, 0,0,255,255, 0,0,255,255};
    const unsigned char half[] = {255,0,0,255, 128,0,128,255, 128,0,128,255, 0,0,255,255};
    const unsigned char joined[] = {255,0,0,255, 128,128,0,255, 128,128,0,255, 0,255,0,255};
    const unsigned char replaced[] = {10,20,30,255, 40,50,60,255, 70,80,90,255, 100,110,120,255};
    const unsigned char after_upload[] = {255,0,0,255, 148,25,30,255, 163,40,45,255, 100,110,120,255};
    /* EN: Legacy raw opaque 1x1 cube, six independent green blocks.
     * RU: Старый непрозрачный raw-куб 1x1, шесть зелёных блоков. */
    static const unsigned char atf[] = {
        'A','T','F',0,0,106,0x83,0,0,1,
        0,0,8,224,7,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,8,224,7,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,8,224,7,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,8,224,7,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,8,224,7,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,8,224,7,0,0,0,0,0,0,0,0,0,0,0,0
    };
    const unsigned char green_mip[] = {0,255,0,255};
    FVM_GraphicsAtfImage *mip_image = NULL;
    const unsigned char mip[] = {21,22,23,255};
    const unsigned char zero[16] = {0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDeviceInfo info;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsPipelineState state;
    FVM_GraphicsHandle ib;
    FVM_GraphicsHandle program;
    FVM_GraphicsHandle texture;
    unsigned char actual[16];
    unsigned char depth[128];
    unsigned char saved[128];
    unsigned char back_depth[32];
    unsigned long retained;
    unsigned int p;
    unsigned int s;
    ResolveStop stop;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure_reference_multisample(device, 2, 2, 2, 1) == FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, purple, 0.5, 23) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, back_depth, sizeof(back_depth)) == FVM_OK);
    CHECK(geometry(device, &ib, &program));
    CHECK(fvm_graphics_texture_create(device, 2, 2, 6, 2, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 5, 0, blue, sizeof(blue)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 5, 1, mip, sizeof(mip)) == FVM_OK);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK);
    retained = info.used_bytes;
    CHECK(fvm_graphics_device_set_render_texture_multisample(device, texture, 5, samples, 1) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == samples);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == retained + 32UL * samples);
    CHECK(fvm_graphics_device_set_render_texture_multisample(device, texture, 6, samples, 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_set_render_texture_multisample(device, texture, 5, 3, 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_reference_samples(device) == samples);
    CHECK(fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK);
    state.depth_test = 1;
    state.depth_write = 1;
    state.compare = FVM_GRAPHICS_COMPARE_LESS;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_actions(device, FVM_GRAPHICS_CULL_FRONT_AND_BACK,
        FVM_GRAPHICS_COMPARE_ALWAYS, FVM_GRAPHICS_STENCIL_SET, FVM_GRAPHICS_STENCIL_KEEP,
        FVM_GRAPHICS_STENCIL_KEEP) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_reference(device, 11, 255, 255) == FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_DEPTH |
        FVM_GRAPHICS_REFERENCE_CLEAR_STENCIL, unused, 1.0, 7) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, red, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, texture, 5, 0, actual, sizeof(actual)) == FVM_OK && !memcmp(actual, half, 16));
    CHECK(fvm_graphics_device_copy_render_target(device, actual, 2, 2, 8, 16, 0) == FVM_OK && !memcmp(actual, half, 16));
    CHECK(fvm_graphics_device_read_reference_depth(device, saved, sizeof(saved)) == FVM_OK);
    CHECK(fvm_graphics_atf_image_decode(atf,sizeof(atf),24,&mip_image) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,texture,1,mip_image,120) == FVM_OK);
    fvm_graphics_atf_image_destroy(mip_image);
    CHECK(fvm_graphics_texture_read(device,texture,5,0,actual,16) == FVM_OK && !memcmp(actual,half,16));
    CHECK(fvm_graphics_device_set_stencil_reference(device, 19, 255, 255) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, green, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 3, 2) == FVM_INVALID_ARGUMENT);
    stop.units = 4U * samples;
    stop.stopped = 0;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 3, 1, stop_resolve, &stop) == FVM_ERROR && stop.stopped);
    CHECK(fvm_graphics_texture_read(device, texture, 5, 0, actual, 16) == FVM_OK && !memcmp(actual, half, 16));
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
        !memcmp(depth, saved, 16U * samples));
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 3, 1) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, texture, 5, 0, actual, 16) == FVM_OK && !memcmp(actual, joined, 16));
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK);
    for (p = 0; p < 4U; ++p)
    {
        for (s = 0; s < samples; ++s)
        {
            const int covered = first_triangle(p, s, samples);
            CHECK(depth_sample(depth + (p * samples + s) * 4U,
                covered ? 0x400000UL : 0xbfffffUL, covered ? 11U : 19U));
        }
    }
    CHECK(fvm_graphics_texture_read(device, texture, 4, 0, actual, 16) == FVM_OK && !memcmp(actual, zero, 16));
    CHECK(fvm_graphics_texture_read(device, texture, 5, 1, actual, 4) == FVM_OK && !memcmp(actual, green_mip, 4));
    /* EN: New scope without auxiliary storage; existing color replaced by
     * independent pixel upload. Expand and raster without stale samples.
     * RU: Новая область без D24S8; upload независимых цветов. Развернуть
     * и рисовать без устаревших проб. */
    CHECK(fvm_graphics_device_set_render_texture_multisample(device, texture, 5, samples, 0) == FVM_OK);
    CHECK(!fvm_graphics_device_has_reference_depth(device));
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == retained + 16UL * samples);
    CHECK(fvm_graphics_texture_upload(device, texture, 5, 0, replaced, 16) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, red, 4) == FVM_OK);
    stop.stopped = 0;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 0, 1, stop_resolve, &stop) == FVM_ERROR && stop.stopped);
    CHECK(fvm_graphics_texture_read(device, texture, 5, 0, actual, 16) == FVM_OK && !memcmp(actual, replaced, 16));
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, texture, 5, 0, actual, 16) == FVM_OK && !memcmp(actual, after_upload, 16));
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == 2U);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == retained);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
        !memcmp(depth, back_depth, sizeof(back_depth)));
    CHECK(fvm_graphics_device_readback(device, actual, 16) == FVM_OK && actual[0] == 7 && actual[1] == 8 && actual[2] == 9);
    CHECK(fvm_graphics_device_set_render_texture_multisample(device, texture, 5, samples, 1) == FVM_OK);
    CHECK(fvm_graphics_texture_dispose(device, texture) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == 2U);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == retained - 120UL);
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Scope replacement and resize account for both independent arrays.
 * RU: Замена области и resize учитывают оба независимых массива. */
static int texture_budget(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDeviceInfo info;
    FVM_GraphicsHandle texture;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    config.byte_limit = 176UL;
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, 1, 1, &texture) == FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture_multisample(device, texture, 0, 4, 1) == FVM_OK);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 176UL);
    CHECK(fvm_graphics_device_set_render_texture_multisample(device, texture, 0, 8, 1) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_device_reference_samples(device) == 4U);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 176UL);
    CHECK(fvm_graphics_device_configure_reference_multisample(device, 2, 2, 4, 0) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 112UL);
    CHECK(fvm_graphics_device_set_render_texture_multisample(device, texture, 0, 4, 0) == FVM_OK);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 0);
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Build and verify three supported multi-sample profiles and storage.
 * RU: Проверить три профиля многовыборочности и хранилище. */
int main(void)
{
    if (!storage() || !raster(2U) || !raster(4U) || !raster(8U) ||
        !raster_texture(2U) || !raster_texture(4U) || !raster_texture(8U) || !texture_budget())
    {
        return EXIT_FAILURE;
    }
    puts("GraphicsMultisample 2x/4x/8x: per-sample coverage, D24S8, resolve, rollback, target and loss PASS");
    return EXIT_SUCCESS;
}
