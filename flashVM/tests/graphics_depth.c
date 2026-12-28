/* Copyright (c) 2026 bhgv
 * EN: D24S8 allocation, comparisons, exact pixels and color/depth rollback.
 * RU: Выделение D24S8, сравнения, точные пиксели и откат color/depth.
 */
#include "flashvm/graphics_depth.h"
#include "flashvm/graphics_stencil.h"
#include "graphics_program_fixture.h"
#include <stdlib.h>


static const Operand Position = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Vertex / Вершина. */
static const Operand Constant = {AGAL_CONSTANT, 0, IDENTITY}; /* Color / Цвет. */
static const Operand Unused = {0, 0, 0}; /* Unused operand / Пустой операнд. */


/* EN: One exact little-endian 24-bit normalized depth plus stencil sample.
 * RU: Одна точная проба uint24 LE глубины и stencil. */
static int sample(const unsigned char *p, unsigned long depth, unsigned int stencil)
{
    return p[0] == (unsigned char)depth && p[1] == (unsigned char)(depth >> 8U) &&
        p[2] == (unsigned char)(depth >> 16U) && p[3] == stencil;
}


/* EN: Color/depth share the existing retained budget and transactional resize.
 * RU: Цвет/глубина используют общий постоянный бюджет и транзакционный resize. */
static int attachment(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDeviceInfo info;
    const FVM_RasterColor color = {9, 8, 7, 255};
    unsigned char pixels[16];
    size_t i;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    config.byte_limit = 63UL;
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 48UL);
    CHECK(fvm_graphics_device_read_reference_depth(device, pixels, sizeof(pixels)) == FVM_OK);
    for (i = 0; i < sizeof(pixels); i += 4U)
    {
        CHECK(sample(pixels + i, 0xffffffUL, 0));
    }
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, color, 0.5, 23) == FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_STENCIL, color, -1, 41) == FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, color, 2, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_configure_reference_depth(device, 3, 2) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.width == 2 && info.used_bytes == 48UL);
    memset(pixels, 123, sizeof(pixels));
    CHECK(fvm_graphics_device_read_reference_depth(device, pixels, 15) == FVM_INVALID_ARGUMENT && pixels[0] == 123);
    CHECK(fvm_graphics_device_read_reference_depth(device, pixels, sizeof(pixels)) == FVM_OK);
    for (i = 0; i < sizeof(pixels); i += 4U)
    {
        CHECK(sample(pixels + i, 0x800000UL, 41));
    }
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 32UL);
    CHECK(fvm_graphics_device_read_reference_depth(device, pixels, sizeof(pixels)) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 0UL);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, pixels, sizeof(pixels)) == FVM_ERROR);
    fvm_graphics_device_destroy(device);
    puts("GraphicsDepth D24S8 budget, masks, resize and loss: PASS");
    return 1;
}


/* EN: Explicit binary32 position wire recipe, no native endian dependency.
 * RU: Явный рецепт binary32 позиции, без зависимости от порядка байтов. */
static FVM_Result positions(FVM_GraphicsDevice *device, FVM_GraphicsHandle vb,
    unsigned long z0, unsigned long z1, unsigned long z2, int perspective)
{
    unsigned long words[] = {
        0xbf800000UL, 0x3f800000UL, 0, 0x3f800000UL,
        0x3f800000UL, 0x3f800000UL, 0, 0x3f800000UL,
        0xbf800000UL, 0xbf800000UL, 0, 0x3f800000UL
    };
    unsigned char wire[48];
    size_t i;
    words[2] = z0;
    words[6] = z1;
    words[10] = z2;
    if (perspective)
    {
        words[4] = words[5] = words[7] = 0x40000000UL;
    }
    for (i = 0; i < 12; ++i)
    {
        unsigned int j;
        for (j = 0; j < 4U; ++j)
        {
            wire[i * 4U + j] = (unsigned char)(words[i] >> (j * 8U));
        }
    }
    return fvm_graphics_buffer_upload_elements(device, vb, 0, 3, wire, sizeof(wire));
}


/* EN: Evaluate overlapping fragments, compare all eight depth modes,
 * preserve stencil, and roll back a bad second triangle's color and depth.
 * RU: Перекрывающиеся фрагменты, восемь сравнений глубины, сохранение
 * stencil и откат цвета/глубины при ошибочном втором треугольнике. */
static int raster(void)
{
    const unsigned char order[] = {0,0, 1,0, 2,0, 0,0, 1,0, 9,0};
    const FVM_RasterColor blue = {0,0,255,255};
    const float red[] = {1,0,0,1};
    const float green[] = {0,1,0,1};
    const unsigned long quarter = 0x3e800000UL; /* 0.25f / Четверть. */
    const unsigned long half = 0x3f000000UL; /* 0.5f / Половина. */
    const unsigned long three_quarters = 0x3f400000UL; /* 0.75f / Три четверти. */
    const int passes[] = {0,1,0,1,0,1,0,1}; /* 0.25 incoming vs 0.5 stored / Новое против старого. */
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vb, ib, program;
    FVM_GraphicsPipelineState state;
    Movie vertex, fragment;
    unsigned char pixels[16];
    unsigned char depth[16];
    int mode;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 4, &vb) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 6, 1, &ib) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 6, order, sizeof(order)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Position, Unused);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Constant, Unused);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, red, 4) == FVM_OK);
    CHECK(fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK);
    state.depth_test = 1;
    state.depth_write = 1;
    CHECK(positions(device, vb, quarter, quarter, quarter, 0) == FVM_OK);
    for (mode = FVM_GRAPHICS_COMPARE_NEVER; mode <= FVM_GRAPHICS_COMPARE_ALWAYS; ++mode)
    {
        state.compare = (FVM_GraphicsCompare)mode;
        CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
        CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, blue, 0.5, 37) == FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
        CHECK(fvm_graphics_device_present(device) == FVM_OK);
        CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK &&
            pixels[0] == (passes[mode] ? 255 : 0) && pixels[2] == (passes[mode] ? 0 : 255));
        CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
            sample(depth, passes[mode] ? 0x400000UL : 0x800000UL, 37) && sample(depth + 4, 0x800000UL, 37));
    }
    state.compare = FVM_GRAPHICS_COMPARE_LESS;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, blue, 1, 17) == FVM_OK);
    CHECK(positions(device, vb, three_quarters, three_quarters, three_quarters, 0) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, green, 4) == FVM_OK);
    CHECK(positions(device, vb, quarter, quarter, quarter, 0) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
        sample(depth, 0xbfffffUL, 17));
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && pixels[0] == 255 && !pixels[1]);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(positions(device, vb, half, half, half, 0) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && sample(depth, 0x400000UL, 17));
    /* EN: Disable write, still run depth comparison and fragment color.
     * RU: Отключить запись, но оставить сравнение глубины и цвет. */
    state.depth_write = 0;
    state.compare = FVM_GRAPHICS_COMPARE_ALWAYS;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && sample(depth, 0x400000UL, 17));
    /* EN: Discard writes neither color nor depth even with depth write on.
     * RU: Discard не пишет цвет/глубину даже с включённой записью. */
    state.depth_write = 1;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    begin(&fragment, 1);
    emit(&fragment, AGAL_KIL, 0, 0, 0, Constant, Unused);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Constant, Unused);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    {
        const float kill[] = {-1,0,0,1};
        CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, kill, 4) == FVM_OK);
    }
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && sample(depth, 0x400000UL, 17));
    /* EN: Varying W: z/w = 0, 1, 0.5; screen weights 1/2,1/4,1/4.
     * Correct depth 3/8, not perspective-varying interpolation.
     * RU: Разные W: z/w = 0, 1, 0.5; веса 1/2,1/4,1/4.
     * Глубина 3/8, не перспективная интерполяция varying. */
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Constant, Unused);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, green, 4) == FVM_OK);
    CHECK(positions(device, vb, 0UL, 0x40000000UL, half, 1) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && sample(depth, 0x600000UL, 17));
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && !pixels[0] && pixels[1] == 255);
    fvm_graphics_device_destroy(device);
    puts("GraphicsDepth exact comparisons, depth mask, discard, perspective and rollback: PASS");
    return 1;
}


/* EN: Exact stencil action bytes, independent face rules, masked compare/write,
 * tests on both failure paths, discard and whole-submission rollback.
 * RU: Точные байты действий stencil, правила разных граней, маски сравнения/
 * записи, оба отказа, discard и откат всего пакета. */
static int stencil(void)
{
    const unsigned char order[] = {0,0, 1,0, 2,0, 0,0, 2,0, 1,0, 0,0, 1,0, 9,0};
    const FVM_RasterColor blue = {0,0,255,255};
    const float red[] = {1,0,0,1};
    const float kill[] = {-1,0,0,1};
    const unsigned int initial[] = {37,37,37,37,255,0,255,0};
    const unsigned int expected[] = {37,0,66,218,255,0,0,255};
    const int passes[] = {0,1,0,1,0,1,0,1};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vb, ib, program;
    Movie vertex, fragment;
    unsigned char depth[16];
    unsigned char pixels[16];
    int i;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_reference(device, 0, 255, 255) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 4, &vb) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 9, 1, &ib) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 9, order, sizeof(order)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(positions(device, vb, 0x3f000000UL, 0x3f000000UL, 0x3f000000UL, 0) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Position, Unused);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Constant, Unused);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, red, 4) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_reference(device, 66, 255, 255) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_reference(device, 256, 255, 255) == FVM_INVALID_ARGUMENT);
    for (i = FVM_GRAPHICS_STENCIL_KEEP; i <= FVM_GRAPHICS_STENCIL_DECREMENT_WRAP; ++i)
    {
        CHECK(fvm_graphics_device_set_stencil_actions(device, FVM_GRAPHICS_CULL_FRONT_AND_BACK,
            FVM_GRAPHICS_COMPARE_ALWAYS, (FVM_GraphicsStencilAction)i,
            FVM_GRAPHICS_STENCIL_KEEP, FVM_GRAPHICS_STENCIL_KEEP) == FVM_OK);
        CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, blue, 1, initial[i]) == FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
        CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
            sample(depth, 0xffffffUL, expected[i]) && sample(depth + 4, 0xffffffUL, initial[i]));
    }
    CHECK(fvm_graphics_device_set_stencil_reference(device, 0xa2, 0x0f, 0xf0) == FVM_OK);
    for (i = FVM_GRAPHICS_COMPARE_NEVER; i <= FVM_GRAPHICS_COMPARE_ALWAYS; ++i)
    {
        CHECK(fvm_graphics_device_set_stencil_actions(device, FVM_GRAPHICS_CULL_FRONT_AND_BACK,
            (FVM_GraphicsCompare)i, FVM_GRAPHICS_STENCIL_SET,
            FVM_GRAPHICS_STENCIL_KEEP, FVM_GRAPHICS_STENCIL_ZERO) == FVM_OK);
        CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, blue, 1, 0x75) == FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
        CHECK(fvm_graphics_device_present(device) == FVM_OK);
        CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
            sample(depth, 0xffffffUL, passes[i] ? 0xa5U : 5U));
        CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK &&
            pixels[0] == (passes[i] ? 255 : 0) && pixels[2] == (passes[i] ? 0 : 255));
    }
    CHECK(fvm_graphics_device_set_stencil_reference(device, 11, 255, 255) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_actions(device, FVM_GRAPHICS_CULL_FRONT,
        FVM_GRAPHICS_COMPARE_ALWAYS, FVM_GRAPHICS_STENCIL_SET, FVM_GRAPHICS_STENCIL_INVERT,
        FVM_GRAPHICS_STENCIL_ZERO) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_actions(device, FVM_GRAPHICS_CULL_BACK,
        FVM_GRAPHICS_COMPARE_NEVER, FVM_GRAPHICS_STENCIL_KEEP, FVM_GRAPHICS_STENCIL_KEEP,
        FVM_GRAPHICS_STENCIL_INCREMENT_WRAP) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_actions(device, FVM_GRAPHICS_CULL_NONE,
        FVM_GRAPHICS_COMPARE_ALWAYS, FVM_GRAPHICS_STENCIL_SET, FVM_GRAPHICS_STENCIL_INVERT,
        FVM_GRAPHICS_STENCIL_ZERO) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, blue, 0.25, 7) == FVM_OK);
    CHECK(fvm_graphics_device_set_depth_state(device, 1, 1, FVM_GRAPHICS_COMPARE_LESS) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && sample(depth, 0x400000UL, 248));
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 3, 1) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && sample(depth, 0x400000UL, 249));
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && !pixels[0] && pixels[2] == 255);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 3, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && sample(depth, 0x400000UL, 249));
    begin(&fragment, 1);
    emit(&fragment, AGAL_KIL, 0, 0, 0, Constant, Unused);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Constant, Unused);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, kill, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && sample(depth, 0x400000UL, 249));
    CHECK(fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_STENCIL, blue, 1, 87) == FVM_OK);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Constant, Unused);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, red, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && sample(depth, 0xffffffUL, 87));
    fvm_graphics_device_destroy(device);
    puts("GraphicsStencil all actions, comparisons, face rules, masks, discard and rollback: PASS");
    return 1;
}


/* EN/RU: All oracles mandatory / Все эталоны обязательны. */
int main(void)
{
    return attachment() && raster() && stencil() ? EXIT_SUCCESS : EXIT_FAILURE;
}
