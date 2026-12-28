/* Copyright (c) 2026 bhgv
 * EN: Actual tex shader through indexed coverage and perspective varyings.
 * RU: Настоящий шейдер tex через индексное покрытие и перспективные varying.
 */
#include "graphics_tex_wire_fixture.h"
#include "flashvm/graphics_atf.h"
#include "flashvm/graphics_target.h"


/* EN: Paint a 2x2 mip face across 4x4 target and check each pixel. Reject
 * a missing texture before drawing and invalid second index after first
 * triangle; neither error publishes partial pixels.
 * RU: Нарисовать уровень 2x2 на 4x4, проверить каждый пиксель. Отклонить
 * отсутствующую текстуру и неверный второй индекс; без частичного вывода. */
static int textured_square(void)
{
    const unsigned long vertices[] = {
        0xbf800000UL,0x3f800000UL,0x3f000000UL,0x3f800000UL,0,0,
        0x3f800000UL,0x3f800000UL,0x3f000000UL,0x3f800000UL,0x3f800000UL,0,
        0x3f800000UL,0xbf800000UL,0x3f000000UL,0x3f800000UL,0x3f800000UL,0x3f800000UL,
        0xbf800000UL,0xbf800000UL,0x3f000000UL,0x3f800000UL,0,0x3f800000UL
    };
    const unsigned char order[] = {0,0,1,0,2,0,0,0,2,0,3,0};
    const unsigned char bad_order[] = {0,0,2,0,9,0};
    const unsigned char quad[] = {255,0,0,255,0,255,0,255,0,0,255,255,255,255,0,255};
    const unsigned char atf[] = {'A','T','F',0,0,21,3,0,0,1,0,0,8,0xe0,0x07,0,0,0,0,0,0,0,0,0,0,0,0};
    const unsigned char etc[] = {'A','T','F',0,0,21,3,0,0,1,0,0,0,0,0,0,0,0,8,0,0xff,0,0,0,0,0,0};
    const FVM_RasterColor etc_green = {2,255,2,255};
    const FVM_RasterColor green = {0,255,0,255};
    const FVM_RasterColor background = {17,19,23,255};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vb, ib, tex, program;
    Movie vertex, fragment;
    unsigned char wire[sizeof(vertices)/sizeof(vertices[0])*4U];
    unsigned char pixels[64];
    unsigned int x,y;
    size_t budget;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 4, 4) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 4, 6, &vb) == FVM_OK);
    words(wire, vertices, sizeof(vertices)/sizeof(vertices[0]));
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 4, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 6, 1, &ib) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 6, order, sizeof(order)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 1, vb, 4, FVM_GRAPHICS_VERTEX_FLOAT_2) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, 15, Position, Unused);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, 3, Color, Unused);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, Varying, 2, 0, 0, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, background) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK &&
        solid(pixels, sizeof(pixels), background));
    CHECK(fvm_graphics_texture_create(device, 2, 2, 1, 1, &tex) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, tex, 0, 0, quad, sizeof(quad)) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 2, tex) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 3, 3, bad_order, sizeof(bad_order)) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK &&
        solid(pixels, sizeof(pixels), background));
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 6, order, sizeof(order)) == FVM_OK);
    budget = 51U;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 0, 2, charge, &budget) == FVM_ERROR);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK &&
        solid(pixels, sizeof(pixels), background));
    budget = 52U;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 0, 2, charge, &budget) == FVM_OK && !budget);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (y = 0; y < 4U; ++y)
    {
        for (x = 0; x < 4U; ++x)
        {
            CHECK(!memcmp(pixels + (y*4U+x)*4U, quad + ((y/2U)*2U+x/2U)*4U, 4));
        }
    }
    CHECK(fvm_graphics_texture_dispose(device, tex) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_NOT_FOUND);
    /* EN: Exercise decoded compressed tex through indexed raster, not just
     * standalone evaluator. RGBA vs DXT mismatch cannot modify the frame.
     * RU: Проверить распакованный compressed tex в индексном растре,
     * а не только evaluator. Несовпадение RGBA/DXT не меняет кадр. */
    CHECK(fvm_graphics_texture_create_encoded(device,1,1,1,1,FVM_GRAPHICS_TEXTURE_DXT1,&tex) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,tex,atf,sizeof(atf),4) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device,2,tex) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device,background) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device,ib,0,2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device,pixels,sizeof(pixels)) == FVM_OK &&
        solid(pixels,sizeof(pixels),background));
    CHECK(fvm_graphics_device_set_render_texture(device,tex,0,0) == FVM_UNSUPPORTED);
    fragment.data[7U+16U+5U] = 1;
    CHECK(upload(device,program,&vertex,&fragment) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device,ib,0,2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device,pixels,sizeof(pixels)) == FVM_OK &&
        solid(pixels,sizeof(pixels),green));
    CHECK(fvm_graphics_texture_upload_atf(device,tex,etc,sizeof(etc),4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device,ib,0,2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device,pixels,sizeof(pixels)) == FVM_OK &&
        solid(pixels,sizeof(pixels),etc_green));
    fvm_graphics_device_destroy(device);
    puts("GraphicsDraw actual textured square, ATF DXT/ETC1, orientation and atomic reject: PASS");
    return 1;
}
