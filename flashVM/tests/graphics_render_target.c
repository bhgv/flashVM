/* Copyright (c) 2026 bhgv
 * EN: Reference 2D/cube face draw, budget, rollback and backbuffer isolation.
 * RU: Эталонный draw в 2D/cube, бюджет, откат и изоляция backbuffer.
 */
#include "flashvm/graphics_target.h"
#include "flashvm/graphics_sampler.h"
#include "flashvm/graphics_stencil.h"
#include "graphics_tex_wire_fixture.h"
#include <math.h>
#include <stdlib.h>


/* EN: Read one texture texel through the public nearest sampler; expected
 * channels are byte values. No retained pointer to provider storage.
 * RU: Прочитать одну пробу текстуры публичным nearest sampler; ожидаемые
 * каналы — байты. Не удерживать указатель на память провайдера. */
static int texel(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, double u, double v, double lod, FVM_RasterColor expected)
{
    FVM_GraphicsSamplerState sampler;
    float rgba[4];
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    sampler.mip = FVM_GRAPHICS_MIP_NEAREST;
    CHECK(fvm_graphics_texture_sample_face(device, texture, face, u, v, lod, &sampler, rgba) == FVM_OK);
    CHECK(fabs(rgba[0] * 255.0 - expected.r) < 0.0001);
    CHECK(fabs(rgba[1] * 255.0 - expected.g) < 0.0001);
    CHECK(fabs(rgba[2] * 255.0 - expected.b) < 0.0001);
    CHECK(fabs(rgba[3] * 255.0 - expected.a) < 0.0001);
    return 1;
}


/* EN: Create one indexed triangle and one intentionally invalid second
 * triangle. Borrow device, which owns all successfully created handles.
 * RU: Создать треугольник и намеренно ошибочный второй. Заимствовать
 * устройство, которому принадлежат все созданные токены. */
static int geometry(FVM_GraphicsDevice *device, FVM_GraphicsHandle *indices,
    FVM_GraphicsHandle *program)
{
    const unsigned long pos[] = {
        0xbf800000UL, 0x3f800000UL, 0x3e800000UL, 0x3f800000UL,
        0x3f800000UL, 0x3f800000UL, 0x3e800000UL, 0x3f800000UL,
        0xbf800000UL, 0xbf800000UL, 0x3e800000UL, 0x3f800000UL
    };
    const unsigned char idx[] = {0,0,1,0,2,0,0,0,1,0,9,0};
    const float color[] = {0,1,0,1};
    const Operand position = {AGAL_ATTRIBUTE, 0, IDENTITY};
    const Operand fc0 = {AGAL_CONSTANT, 0, IDENTITY};
    const Operand unused = {0,0,0};
    unsigned char wire[48];
    unsigned int i;
    FVM_GraphicsHandle vertex_buffer;
    Movie vertex;
    Movie fragment;
    for (i = 0; i < 12U; ++i)
    {
        unsigned int j;
        for (j = 0; j < 4U; ++j)
        {
            wire[i * 4U + j] = (unsigned char)(pos[i] >> (8U * j));
        }
    }
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 4,
        &vertex_buffer) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, vertex_buffer, 0, 3, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vertex_buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 6, 1, indices) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, *indices, 0, 6, idx, sizeof(idx)) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, position, unused);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, fc0, unused);
    CHECK(fvm_graphics_program_create(device, program) == FVM_OK);
    CHECK(upload(device, *program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, *program) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, color, 4) == FVM_OK);
    return 1;
}


/* EN: Put a feedback shader into the selected program and verify the
 * entire draw rejects sampling its own destination. Texture remains live.
 * RU: Загрузить шейдер обратной связи, проверить отказ всей отрисовки
 * при чтении собственной цели. Текстура остаётся живой. */
static int feedback(FVM_GraphicsDevice *device, FVM_GraphicsHandle target,
    FVM_GraphicsHandle indices, FVM_GraphicsHandle program)
{
    const Operand position = {AGAL_ATTRIBUTE, 0, IDENTITY};
    const Operand uv = {AGAL_VARYING, 0, IDENTITY};
    const Operand unused = {0,0,0};
    Movie vertex;
    Movie fragment;
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, position, unused);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, 3U, position, unused);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, AGAL_ALL, uv, 0, 0, 0, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 0, target) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, indices, 0, 1) == FVM_INVALID_ARGUMENT);
    return 1;
}


/* EN: Inspect active color with independent larger-stride and clipped
 * smaller destinations. Invalid capacity preserves every byte.
 * RU: Проверить активный цвет, больший stride и меньший размер назначения.
 * Неверная capacity сохраняет каждый байт. */
static int capture(FVM_GraphicsDevice *device, unsigned int width, unsigned int height,
    FVM_RasterColor color)
{
    unsigned char pixels[120];
    unsigned char old[120];
    unsigned int y;
    unsigned char expected[4];
    const unsigned char untouched[] = {123, 123, 123, 123};
    expected[0] = color.r;
    expected[1] = color.g;
    expected[2] = color.b;
    expected[3] = 255U;
    memset(pixels, 123, sizeof(pixels));
    memcpy(old, pixels, sizeof(old));
    CHECK(fvm_graphics_device_copy_render_target(device, pixels, 5, 5, 24, 115, 0) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(pixels, old, sizeof(pixels)));
    CHECK(fvm_graphics_device_copy_render_target(device, pixels, 5, 5, 24, sizeof(pixels), 1) == FVM_OK);
    for (y = 0; y < 5; ++y)
    {
        unsigned int x;
        for (x = 0; x < 6; ++x)
        {
            CHECK(!memcmp(pixels + y * 24U + x * 4U,
                x < width && y < height ? expected : untouched, 4));
        }
    }
    CHECK(fvm_graphics_device_copy_render_target(device, pixels, 1, 1, 4, 4, 0) == FVM_OK);
    CHECK(pixels[0] == color.r && pixels[1] == color.g && pixels[2] == color.b && pixels[3] == color.a);
    return 1;
}


/* EN: Test independence of rendering scope, color/depth publication and
 * expiration; device is borrowed and destroyed by main even on failure.
 * RU: Проверить изоляцию области, публикацию цвета/глубины и завершение;
 * устройство заимствовано, main удалит его и при ошибке. */
static int run(FVM_GraphicsDevice *device)
{
    const FVM_RasterColor blue = {0,0,255,255};
    const FVM_RasterColor partial = {12,34,56,78};
    const FVM_RasterColor green = {0,255,0,255};
    const FVM_RasterColor red = {255,0,0,255};
    const FVM_RasterColor mip = {23,67,103,255};
    const unsigned char mip_wire[] = {23,67,103,255};
    unsigned char front[16];
    unsigned char depth[64];
    unsigned char old[64];
    FVM_GraphicsHandle texture;
    FVM_GraphicsHandle cube;
    FVM_GraphicsHandle indices;
    FVM_GraphicsHandle program;
    FVM_GraphicsPipelineState state;
    FVM_GraphicsDeviceInfo info;
    unsigned long retained;
    unsigned int width = 0;
    unsigned int height = 0;
    CHECK(fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, blue, 0.5, 23) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, partial) == FVM_OK);
    CHECK(capture(device, 2, 2, partial));
    CHECK(fvm_graphics_device_readback(device, front, sizeof(front)) == FVM_OK && front[2] == 255);
    CHECK(fvm_graphics_device_clear(device, blue) == FVM_OK);
    CHECK(geometry(device, &indices, &program));
    CHECK(fvm_graphics_texture_create(device, 4, 4, FVM_GRAPHICS_TEXTURE_2D, 0, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 2, mip_wire, 4) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_CUBE, 1, &cube) == FVM_OK);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK);
    retained = info.used_bytes;
    CHECK(fvm_graphics_device_set_render_texture(device, texture, 1, 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_set_render_texture(device, texture, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.width == 2 &&
        info.height == 2 && info.present_id == 1 && info.used_bytes == retained + 64);
    state.struct_size = sizeof(state);
    CHECK(fvm_graphics_device_get_pipeline(device, &state) == FVM_OK && state.viewport.width == 4);
    CHECK(fvm_graphics_device_render_size(device, &width, &height) == FVM_OK &&
        width == 4 && height == 4);
    CHECK(fvm_graphics_device_render_size(device, &width, &width) == FVM_INVALID_ARGUMENT && width == 4);
    CHECK(fvm_graphics_device_set_scissor_rect(device, 1, 2, 2, 4, 4) == FVM_OK);
    CHECK(fvm_graphics_device_get_pipeline(device, &state) == FVM_OK &&
        state.scissor.x == 2 && state.scissor.width == 2 && state.scissor.height == 2);
    CHECK(fvm_graphics_device_set_scissor_rect(device, 0, 0, 0, 0, 0) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_reference(device, 7, 255, 255) == FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_actions(device, FVM_GRAPHICS_CULL_FRONT_AND_BACK,
        FVM_GRAPHICS_COMPARE_ALWAYS, FVM_GRAPHICS_STENCIL_SET,
        FVM_GRAPHICS_STENCIL_KEEP, FVM_GRAPHICS_STENCIL_KEEP) == FVM_OK);
    CHECK(fvm_graphics_device_set_depth_state(device, 1, 1, FVM_GRAPHICS_COMPARE_LESS) == FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, red, 1.0, 91) == FVM_OK);
    CHECK(capture(device, 4, 4, red));
    CHECK(fvm_graphics_device_read_reference_depth(device, old, sizeof(old)) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, indices, 0, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
        memcmp(depth, old, sizeof(depth)) == 0);
    CHECK(texel(device, texture, 0, 0.125, 0.125, 0.0, red));
    CHECK(fvm_graphics_device_draw_triangles(device, indices, 0, 1) == FVM_OK);
    CHECK(texel(device, texture, 0, 0.125, 0.125, 0.0, green));
    CHECK(texel(device, texture, 0, 0.875, 0.875, 0.0, red));
    CHECK(texel(device, texture, 0, 0.5, 0.5, 2.0, mip));
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
        depth[0] == 0 && depth[1] == 0 && depth[2] == 64 && depth[3] == 7);
    CHECK(fvm_graphics_device_readback(device, front, sizeof(front)) == FVM_OK && front[2] == 255);
    CHECK(feedback(device, texture, indices, program));
    /* The feedback pair adds exactly one retained vertex instruction.
     * Пара обратной связи добавляет ровно одну команду вершины. */
    retained += sizeof(AgalInstruction);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == retained + 64);
    CHECK(texel(device, texture, 0, 0.125, 0.125, 0.0, green));
    CHECK(fvm_graphics_device_set_render_texture(device, cube, 5, 0) == FVM_OK);
    CHECK(!fvm_graphics_device_has_reference_depth(device));
    CHECK(fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, red, 1.0, 0) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_clear(device, green) == FVM_OK);
    CHECK(texel(device, cube, 5, 0.25, 0.25, 0.0, green));
    CHECK(fvm_graphics_device_set_render_back(device) == FVM_OK);
    CHECK(fvm_graphics_device_render_size(device, &width, &height) == FVM_OK && width == 2 && height == 2);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
        depth[0] == 0 && depth[1] == 0 && depth[2] == 128 && depth[3] == 23);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == retained);
    CHECK(fvm_graphics_device_set_render_texture(device, texture, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_texture_dispose(device, texture) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && depth[3] == 23);
    CHECK(fvm_graphics_device_set_render_texture(device, cube, 5, 1) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && depth[3] == 23);
    CHECK(fvm_graphics_device_readback(device, front, sizeof(front)) == FVM_OK && front[2] == 255);
    CHECK(fvm_graphics_device_set_render_texture(device, cube, 5, 1) == FVM_OK);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 0UL);
    puts("GraphicsRenderTarget active color snapshot, clipping, alpha and front isolation: PASS");
    puts("GraphicsRenderTarget 2D/cube pixels, D24S8, feedback, rollback and scope lifetime: PASS");
    return 1;
}


/* EN: A failed depth attachment or back resize must preserve the active
 * texture and budget. Caller owns the small-budget device.
 * RU: Отказ при выделении depth или изменении back сохраняет активную
 * текстуру и бюджет. Устройством малого бюджета владеет вызывающий. */
static int budget(FVM_GraphicsDevice *device)
{
    FVM_GraphicsHandle texture;
    FVM_GraphicsDeviceInfo info;
    FVM_GraphicsPipelineState state;
    const FVM_RasterColor color = {12, 34, 56, 78};
    CHECK(fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 4, 4, FVM_GRAPHICS_TEXTURE_2D, 1, &texture) == FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture(device, texture, 0, 0) == FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture(device, texture, 0, 1) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_device_configure_reference_depth(device, 4, 4) == FVM_OUT_OF_MEMORY);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 112UL);
    state.struct_size = sizeof(state);
    CHECK(fvm_graphics_device_get_pipeline(device, &state) == FVM_OK && state.viewport.width == 4);
    CHECK(fvm_graphics_device_clear(device, color) == FVM_OK);
    CHECK(texel(device, texture, 0, 0.125, 0.125, 0.0, color));
    CHECK(fvm_graphics_device_configure_reference_depth(device, 1, 1) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.used_bytes == 76UL);
    CHECK(fvm_graphics_device_get_pipeline(device, &state) == FVM_NOT_FOUND);
    puts("GraphicsRenderTarget failed budget/resize preserves selected face: PASS");
    return 1;
}


/* EN: Run and clean the owner device; report failure through exit status.
 * RU: Выполнить тест и удалить устройство; ошибка через код возврата. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    int ok = fvm_graphics_device_config_init(&config) == FVM_OK &&
        fvm_graphics_device_create_cpu(&config, &device) == FVM_OK && run(device);
    if (device)
    {
        fvm_graphics_device_destroy(device);
    }
    device = NULL;
    config.byte_limit = 128UL;
    if (ok)
    {
        ok = fvm_graphics_device_create_cpu(&config, &device) == FVM_OK && budget(device);
    }
    if (device)
    {
        fvm_graphics_device_destroy(device);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
