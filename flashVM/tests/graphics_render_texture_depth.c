/* Copyright (c) 2026 bhgv
 * EN: Caller-owned D24S8 one-shot texture test, no backbuffer.
 * RU: Разовая текстура с D24S8 вызывающего, без backbuffer.
 */
#include "flashvm/graphics_render_texture_depth.h"
#include "graphics_program_fixture.h"
#include <stdlib.h>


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


/* EN: Render into a 2D mip and independently initialized D24S8, verify
 * correct depth/stencil bytes, atomic errors and no device backbuffer state.
 * RU: Рисовать в mip 2D с отдельно инициализированной D24S8, проверить
 * байты depth/stencil, атомарность ошибок и отсутствие backbuffer. */
static int run(FVM_GraphicsDevice *device)
{
    const unsigned char color[] = {255,0,0,255,255,0,0,255,255,0,0,255,255,0,0,255};
    const unsigned char initial[] = {255,255,255,9,255,255,255,9,255,255,255,9,255,255,255,9};
    const unsigned char wanted_color[] = {0,255,0,255,255,0,0,255,255,0,0,255,255,0,0,255};
    const unsigned char wanted_depth[] = {0,0,64,169,255,255,255,9,255,255,255,9,255,255,255,9};
    FVM_GraphicsPipelineState state;
    FVM_GraphicsStencilState stencil;
    FVM_GraphicsDeviceInfo before;
    FVM_GraphicsDeviceInfo after;
    FVM_GraphicsHandle texture;
    FVM_GraphicsHandle indices;
    FVM_GraphicsHandle program;
    unsigned char depth[16];
    unsigned char pixels[16];
    CHECK(geometry(device, &indices, &program));
    CHECK(fvm_graphics_texture_create(device, 4, 4, FVM_GRAPHICS_TEXTURE_2D, 0, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 1, color, sizeof(color)) == FVM_OK);
    memcpy(depth, initial, sizeof(depth));
    CHECK(fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK);
    state.depth_test = 1;
    state.depth_write = 1;
    state.compare = FVM_GRAPHICS_COMPARE_LESS;
    memset(&stencil, 0, sizeof(stencil));
    stencil.struct_size = sizeof(stencil);
    stencil.reference = 0xa0U;
    stencil.read_mask = 255U;
    stencil.write_mask = 0xf0U;
    stencil.front.compare = FVM_GRAPHICS_COMPARE_ALWAYS;
    stencil.front.both_pass = FVM_GRAPHICS_STENCIL_SET;
    stencil.back = stencil.front;
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    CHECK(fvm_graphics_device_info(device, &before) == FVM_OK && !before.width);
    CHECK(fvm_graphics_device_draw_triangles_to_texture_depth(device, texture, 0, 1,
        indices, 0, 1, &state, &stencil, depth, sizeof(depth)-1, NULL, NULL) == FVM_INVALID_ARGUMENT);
    stencil.front.both_pass = (FVM_GraphicsStencilAction)8;
    CHECK(fvm_graphics_device_draw_triangles_to_texture_depth(device, texture, 0, 1,
        indices, 0, 0, &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_INVALID_ARGUMENT);
    stencil.front.both_pass = FVM_GRAPHICS_STENCIL_SET;
    CHECK(fvm_graphics_device_draw_triangles_to_texture_depth(device, texture, 0, 1,
        indices, 0, 2, &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(depth, initial, sizeof(depth)));
    CHECK(fvm_graphics_texture_read(device, texture, 0, 1, pixels, sizeof(pixels)) == FVM_OK &&
        !memcmp(pixels, color, sizeof(pixels)));
    CHECK(fvm_graphics_device_draw_triangles_to_texture_depth(device, texture, 0, 1,
        indices, 0, 1, &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    CHECK(!memcmp(depth, wanted_depth, sizeof(depth)));
    CHECK(fvm_graphics_texture_read(device, texture, 0, 1, pixels, sizeof(pixels)) == FVM_OK &&
        !memcmp(pixels, wanted_color, sizeof(pixels)));
    /* EN: Equal depth now fails LESS; caller storage survives the call.
     * RU: Равная глубина не проходит LESS; хранилище вызывающего живёт. */
    stencil.front.depth_fail = FVM_GRAPHICS_STENCIL_INVERT;
    stencil.back = stencil.front;
    CHECK(fvm_graphics_device_draw_triangles_to_texture_depth(device, texture, 0, 1,
        indices, 0, 1, &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    CHECK(depth[0] == 0 && depth[1] == 0 && depth[2] == 64 && depth[3] == 89);
    CHECK(fvm_graphics_texture_read(device, texture, 0, 1, pixels, sizeof(pixels)) == FVM_OK &&
        !memcmp(pixels, wanted_color, sizeof(pixels)));
    CHECK(fvm_graphics_device_info(device, &after) == FVM_OK && !after.width &&
        before.used_bytes == after.used_bytes && before.present_id == after.present_id);
    CHECK(fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(device, pixels, sizeof(pixels)) == FVM_OK &&
        pixels[0] == 255 && pixels[1] == 255 && pixels[2] == 255 && pixels[3] == 0);
    puts("GraphicsRenderTextureDepth exact mip color, S8, D24, rollback and isolation: PASS");
    return 1;
}


/* EN: Run fixture, clean the device even if a check fails.
 * RU: Выполнить тест, удалить устройство даже при отказе проверки. */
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
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
