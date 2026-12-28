/* Copyright (c) 2026 bhgv
 * EN: Pixel oracles for actual indexed AGAL color drawing, rollback and state.
 * RU: Пиксельные эталоны настоящего индексированного AGAL, отката и состояния.
 */
#include "flashvm/graphics_draw.h"
#include "flashvm/graphics_blend.h"
#include "graphics_program_fixture.h"
#include <stdlib.h>


static const Operand Position = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Clip position / Clip-позиция. */
static const Operand Color = {AGAL_ATTRIBUTE, 1, IDENTITY};    /* Vertex color / Цвет вершины. */
static const Operand Varying = {AGAL_VARYING, 0, IDENTITY};      /* Interpolated color / Цвет varying. */
static const Operand Constant = {AGAL_CONSTANT, 0, IDENTITY};    /* Fragment color / Цвет фрагмента. */
static const Operand Kill = {AGAL_CONSTANT, 1, IDENTITY};        /* Discard input / Условие discard. */
static const Operand Unused = {0, 0, 0};                         /* Zero operand / Пустой операнд. */


/* EN: Encode a host-independent binary32 bit recipe into little-endian bytes.
 * RU: Кодировать независимый от хоста рецепт binary32 в little-endian. */
static void words(unsigned char *dst, const unsigned long *src, size_t count)
{
    size_t i;
    for (i = 0; i < count; ++i)
    {
        unsigned int byte;
        for (byte = 0; byte < 4U; ++byte)
        {
            dst[i * 4U + byte] = (unsigned char)(src[i] >> (byte * 8U));
        }
    }
}


/* EN: Verify every RGBA pixel in a packed surface against one exact color.
 * RU: Проверить каждый RGBA-пиксель плотной поверхности по одному цвету. */
static int solid(const unsigned char *pixels, size_t size, FVM_RasterColor color)
{
    size_t i;
    for (i = 0; i < size; i += 4U)
    {
        if (pixels[i] != color.r || pixels[i + 1U] != color.g ||
            pixels[i + 2U] != color.b || pixels[i + 3U] != color.a)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Build a direct vertex/fragment pair; optional varying and fragment kill.
 * RU: Собрать прямую пару vertex/fragment; необязательные varying и kill. */
static FVM_Result pair(FVM_GraphicsDevice *device, FVM_GraphicsHandle program, int varying, int kill)
{
    Movie vertex;
    Movie fragment;
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Position, Unused);
    if (varying)
    {
        emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, AGAL_ALL, Color, Unused);
    }
    begin(&fragment, 1);
    if (kill)
    {
        emit(&fragment, AGAL_KIL, 0, 0, 0, Kill, Unused);
    }
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, varying ? Varying : Constant, Unused);
    return upload(device, program, &vertex, &fragment);
}


/* EN: Exhaust a caller-owned work budget without mutating the device.
 * RU: Исчерпать бюджет вызывающего без изменения устройства. */
static FVM_Result charge(void *state, size_t units)
{
    size_t *left = (size_t *)state;
    if (units > *left)
    {
        return FVM_ERROR;
    }
    *left -= units;
    return FVM_OK;
}


/* EN: Two clockwise triangles cover a square. Test shared edges, presents,
 * clipping, scissor, cull, mask, discard and an invalid second triangle.
 * RU: Два треугольника по часовой стрелке покрывают квадрат. Проверить
 * общие рёбра, present, отсечение, scissor, cull, маску, discard и отказ второй. */
static int square(void)
{
    const unsigned long clip[] = {
        0xbf800000UL, 0x3f800000UL, 0x3f000000UL, 0x3f800000UL,
        0x3f800000UL, 0x3f800000UL, 0x3f000000UL, 0x3f800000UL,
        0x3f800000UL, 0xbf800000UL, 0x3f000000UL, 0x3f800000UL,
        0xbf800000UL, 0xbf800000UL, 0x3f000000UL, 0x3f800000UL
    };
    const unsigned char indices[] = {0,0, 1,0, 2,0, 0,0, 2,0, 3,0};
    const unsigned char bad[] = {0,0, 1,0, 9,0};
    const float constants[] = {1,0,0,0.5f, -1,0,0,0};
    const FVM_RasterColor blue = {0,0,255,255};
    const FVM_RasterColor blended = {128,0,128,255};
    const FVM_RasterColor red = {255,0,0,128};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vb;
    FVM_GraphicsHandle ib;
    FVM_GraphicsHandle program;
    FVM_GraphicsPipelineState state;
    FVM_GraphicsDeviceInfo info;
    unsigned char wire[64];
    unsigned char pixels[64];
    unsigned long wide;
    size_t budget;
    unsigned int x;
    unsigned int y;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 4, 4, &vb) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 6, 1, &ib) == FVM_OK);
    words(wire, clip, 16);
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 4, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 6, indices, sizeof(indices)) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_ERROR);
    CHECK(fvm_graphics_device_configure(device, 4, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, vb, 0, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 6, 0) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 4, 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK && pair(device, program, 0, 0) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 2, constants, 8) == FVM_OK);
    CHECK(fvm_graphics_pipeline_init(&state, 4, 4) == FVM_OK);
    state.blend = FVM_GRAPHICS_BLEND_SOURCE_OVER;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, blue) == FVM_OK);
    budget = 8U;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 0, 2, charge, &budget) == FVM_ERROR);
    CHECK(budget == 1U && fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), blue));
    /* EN: Two copies, two source triangles, eight rows of four samples.
     * RU: Две копии, два исходных треугольника, восемь строк по четыре пробы. */
    budget = 36U;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 0, 2, charge, &budget) == FVM_OK && !budget);
    CHECK(fvm_graphics_device_clear(device, blue) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.present_id == 1);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), blue));
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), blended));
    CHECK(fvm_graphics_device_clear(device, blue) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 3, 3, bad, sizeof(bad)) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), blue));
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 6, indices, sizeof(indices)) == FVM_OK);
    /* EN: Make both sides cross the clip volume; every pixel still covered.
     * RU: Обе стороны пересекают clip-объём; все пиксели ещё покрыты. */
    for (x = 0; x < 4; ++x)
    {
        wide = clip[x * 4U] == 0xbf800000UL ? 0xc0000000UL : 0x40000000UL;
        words(wire + x * 16U, &wide, 1);
    }
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 4, wire, sizeof(wire)) == FVM_OK);
    state.blend = FVM_GRAPHICS_BLEND_REPLACE;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), red));
    /* EN: A near-plane crossing cuts the wide square at x=0 in clip space.
     * RU: Пересечение ближней плоскости режет широкий квадрат при clip x=0. */
    CHECK(fvm_graphics_device_clear(device, blue) == FVM_OK);
    for (x = 0; x < 4; ++x)
    {
        wide = clip[x * 4U] == 0xbf800000UL ? 0xbf000000UL : 0x3f000000UL;
        words(wire + x * 16U + 8U, &wide, 1);
    }
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 4, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (y = 0; y < 4; ++y)
    {
        for (x = 0; x < 4; ++x)
        {
            const unsigned char *p = pixels + (y * 4U + x) * 4U;
            FVM_RasterColor expected = x < 2 ? blue : red;
            CHECK(p[0] == expected.r && p[1] == expected.g && p[2] == expected.b && p[3] == expected.a);
        }
    }
    /* EN: All vertices beyond far plane produce no samples.
     * RU: Все вершины за дальней плоскостью не дают проб. */
    CHECK(fvm_graphics_device_clear(device, blue) == FVM_OK);
    wide = 0x40000000UL;
    for (x = 0; x < 4; ++x)
    {
        words(wire + x * 16U + 8U, &wide, 1);
    }
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 4, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), blue));
    wide = 0x3f000000UL;
    for (x = 0; x < 4; ++x)
    {
        words(wire + x * 16U + 8U, &wide, 1);
    }
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 4, wire, sizeof(wire)) == FVM_OK);
    state.cull = FVM_GRAPHICS_CULL_FRONT;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), blue));
    /* EN: New single-field edits preserve other state; all-face and empty
     * scissor are genuine no-draw states, not rejected or widened.
     * RU: Новые правки полей сохраняют прочее; все грани и пустой scissor
     * действительно не рисуют, а не отклоняются или расширяются. */
    CHECK(fvm_graphics_device_set_culling(device, FVM_GRAPHICS_CULL_FRONT_AND_BACK) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_set_culling(device, FVM_GRAPHICS_CULL_BACK) == FVM_OK);
    CHECK(fvm_graphics_device_set_scissor_rect(device, 1, 5, 1, 1, 1) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), blue));
    CHECK(fvm_graphics_device_set_scissor_rect(device, 1, 1.2, 1.1, 1.7, 1.8) == FVM_OK);
    CHECK(fvm_graphics_device_set_color_mask(device, FVM_GRAPHICS_WRITE_RED) == FVM_OK);
    CHECK(fvm_graphics_device_set_color_mask(device, 16U) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_set_culling(device, (FVM_GraphicsCull)4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_get_pipeline(device, &state) == FVM_OK &&
        state.cull == FVM_GRAPHICS_CULL_BACK && state.scissor.x == 1 && state.scissor.y == 1 &&
        state.scissor.width == 2 && state.scissor.height == 2 && state.color_mask == FVM_GRAPHICS_WRITE_RED);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (y = 0; y < 4; ++y)
    {
        for (x = 0; x < 4; ++x)
        {
            const unsigned char *p = pixels + (y * 4U + x) * 4U;
            CHECK(p[0] == ((x == 1 || x == 2) && (y == 1 || y == 2) ? 255 : 0) &&
                p[1] == 0 && p[2] == 255 && p[3] == 255);
        }
    }
    CHECK(fvm_graphics_device_clear(device, blue) == FVM_OK);
    CHECK(pair(device, program, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), blue));
    CHECK(fvm_graphics_buffer_dispose(device, vb) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_ERROR);
    fvm_graphics_device_destroy(device);
    puts("GraphicsDraw exact pixels, shared edges, clipping, state, discard, rollback: PASS");
    return 1;
}


/* EN: A 2x2 triangle has differing W. Pixel (0,0) receives red 1/7,
 * not affine 1/4; the diagonal is excluded by the top-left rule.
 * RU: Треугольник 2x2 с разным W. Пиксель (0,0) получает красный 1/7,
 * не аффинный 1/4; диагональ исключена правилом top-left. */
static int perspective(void)
{
    const unsigned long rows[] = {
        0xbf800000UL, 0x3f800000UL, 0x3f000000UL, 0x3f800000UL, 0,
        0x40000000UL, 0x40000000UL, 0x3f800000UL, 0x40000000UL, 0x3f800000UL,
        0xbf800000UL, 0xbf800000UL, 0x3f000000UL, 0x3f800000UL, 0
    };
    const unsigned char order[] = {0,0, 1,0, 2,0};
    const FVM_RasterColor clear = {0,0,0,0};
    const unsigned char expected[] = {36,0,0,255, 0,0,0,0, 0,0,0,0, 0,0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vb;
    FVM_GraphicsHandle ib;
    FVM_GraphicsHandle program;
    unsigned char pixels[16];
    unsigned char wire[60];
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, clear) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 5, &vb) == FVM_OK);
    words(wire, rows, 15);
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 3, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 3, 1, &ib) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 3, order, sizeof(order)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 1, vb, 4, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK && pair(device, program, 1, 0) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(memcmp(pixels, expected, sizeof(pixels)) == 0);
    fvm_graphics_device_destroy(device);
    puts("GraphicsDraw perspective varyings, default viewport and top-left coverage: PASS");
    return 1;
}


/* EN: Independent rational RGBA byte oracles for each multiplier on both
 * operands, including alpha, clamping, masking and whole-state reset.
 * RU: Независимые рациональные эталоны RGBA обоих множителей, включая альфу,
 * насыщение, маску и сброс полным состоянием. */
static int factors(void)
{
    const unsigned long clip[] = {
        0xbf800000UL, 0x3f800000UL, 0x3f000000UL, 0x3f800000UL,
        0x3f800000UL, 0x3f800000UL, 0x3f000000UL, 0x3f800000UL,
        0x3f800000UL, 0xbf800000UL, 0x3f000000UL, 0x3f800000UL,
        0xbf800000UL, 0xbf800000UL, 0x3f000000UL, 0x3f800000UL
    };
    const unsigned char indices[] = {0,0, 1,0, 2,0, 0,0, 2,0, 3,0};
    const unsigned char bad[] = {0,0, 1,0, 9,0};
    const float source[] = {0.25f,0.5f,0.75f,0.5f};
    const FVM_RasterColor destination = {64,128,192,64};
    const FVM_RasterColor sum = {128,255,255,192};
    const FVM_RasterColor mask = {64,255,192,64};
    const FVM_RasterColor source_expected[] = {
        {0,0,0,0}, {64,128,191,128}, {16,64,143,64}, {48,64,48,64}, {32,64,96,64},
        {32,64,96,64}, {16,64,144,32}, {48,64,47,96}, {16,32,48,32}, {48,96,143,96}
    };
    const FVM_RasterColor destination_expected[] = {
        {0,0,0,0}, {64,128,192,64}, {16,64,144,32}, {48,64,48,32}, {32,64,96,32},
        {32,64,96,32}, {16,64,145,16}, {48,64,47,48}, {16,32,48,16}, {48,96,144,48}
    };
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vb, ib, program;
    FVM_GraphicsPipelineState state;
    FVM_GraphicsBlendFactorsState blend;
    unsigned char wire[64];
    unsigned char pixels[16];
    unsigned int i;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    blend.struct_size = sizeof(blend);
    CHECK(fvm_graphics_device_get_blend_factors(device, &blend) == FVM_OK && !blend.enabled &&
        blend.source == FVM_GRAPHICS_FACTOR_ONE && blend.destination == FVM_GRAPHICS_FACTOR_ZERO);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 4, 4, &vb) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 6, 1, &ib) == FVM_OK);
    words(wire, clip, 16);
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 4, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 6, indices, sizeof(indices)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK && pair(device, program, 0, 0) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, source, 4) == FVM_OK);
    for (i = 0; i <= FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_ALPHA; ++i)
    {
        CHECK(fvm_graphics_device_set_blend_factors(device, (FVM_GraphicsBlendFactor)i, FVM_GRAPHICS_FACTOR_ZERO) == FVM_OK);
        CHECK(fvm_graphics_device_clear(device, destination) == FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
        CHECK(fvm_graphics_device_present(device) == FVM_OK);
        CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), source_expected[i]));
        CHECK(fvm_graphics_device_set_blend_factors(device, FVM_GRAPHICS_FACTOR_ZERO, (FVM_GraphicsBlendFactor)i) == FVM_OK);
        CHECK(fvm_graphics_device_clear(device, destination) == FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
        CHECK(fvm_graphics_device_present(device) == FVM_OK);
        CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), destination_expected[i]));
    }
    CHECK(fvm_graphics_device_set_blend_factors(device, FVM_GRAPHICS_FACTOR_ONE, FVM_GRAPHICS_FACTOR_ONE) == FVM_OK);
    CHECK(fvm_graphics_device_set_blend_factors(device, (FVM_GraphicsBlendFactor)99, FVM_GRAPHICS_FACTOR_ZERO) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_get_blend_factors(device, &blend) == FVM_OK && blend.enabled &&
        blend.source == FVM_GRAPHICS_FACTOR_ONE && blend.destination == FVM_GRAPHICS_FACTOR_ONE);
    CHECK(fvm_graphics_device_set_culling(device, FVM_GRAPHICS_CULL_NONE) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, destination) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), sum));
    CHECK(fvm_graphics_device_set_color_mask(device, FVM_GRAPHICS_WRITE_GREEN) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, destination) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), mask));
    CHECK(fvm_graphics_device_clear(device, destination) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 3, 3, bad, sizeof(bad)) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), destination));
    CHECK(fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK);
    state.viewport.width = 3;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_get_blend_factors(device, &blend) == FVM_OK && blend.enabled);
    state.viewport.width = 2;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_get_blend_factors(device, &blend) == FVM_OK && !blend.enabled);
    CHECK(fvm_graphics_device_set_blend_factors(device, FVM_GRAPHICS_FACTOR_ONE, FVM_GRAPHICS_FACTOR_ONE) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_get_blend_factors(device, &blend) == FVM_OK && !blend.enabled);
    fvm_graphics_device_destroy(device);
    puts("GraphicsBlend all source/destination factors, masks, reset and rollback: PASS");
    return 1;
}


/* EN: Both image oracles must pass; nonzero exit on failure.
 * RU: Оба пиксельных эталона обязательны; ненулевой выход при ошибке. */
int main(void)
{
    return square() && perspective() && factors() ? EXIT_SUCCESS : EXIT_FAILURE;
}
