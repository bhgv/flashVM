/* Copyright (c) 2027 bhgv
 * EN: Compare both CPU paths on an interior and a clipped triangle.
 * RU: Сравнить оба пути CPU на внутреннем и отсечённом треугольнике.
 */


/* EN: Pack xyzwrgbα, measure indexed cost and interrupt the private draw
 * one unit early. Neither a partial frame nor a changed shader may escape.
 * RU: Упаковать позицию и цвет, измерить стоимость индексного пути и
 * прервать просмотр за единицу до конца. Проверить откат и смену шейдера. */
static int packed_preview(void)
{
    const unsigned long one = 0x3f800000UL, neg = 0xbf800000UL, two = 0x40000000UL;
    const unsigned long rows[] = {
        neg,one,0,one, one,0,0,one, one,one,0,one, 0,one,0,one,
        neg,neg,0,one, 0,0,one,one, two,one,0,one, 0,one,one,one,
        one,neg,0,one, one,one,0,one, neg,neg,0,one, one,0,one,one
    };
    const unsigned char order[] = {0,0, 1,0, 2,0, 3,0, 4,0, 5,0};
    const FVM_RasterColor clear = {0,0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vb, ib, program;
    unsigned char pixels[64], expected[64], wire[FVM_PREVIEW_PACKED_BYTES * 6U];
    size_t units = 65536U, cost;
    words(wire, rows, sizeof(rows) / sizeof(rows[0]));
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 4, 4) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, clear) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 6, 8, &vb) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 6, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 6, 1, &ib) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 6, order, sizeof(order)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 1, vb, 4, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK && pair(device, program, 1, 0) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 0, 2, charge, &units) == FVM_OK);
    cost = 65536U - units;
    CHECK(cost > 1 && fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, expected, sizeof(expected)) == FVM_OK);
    CHECK(!solid(expected, sizeof(expected), clear));
    CHECK(fvm_graphics_device_clear(device, clear) == FVM_OK);
    units = cost - 1;
    CHECK(fvm_draw_preview_packed(device, wire, sizeof(wire), 2, charge, &units) == FVM_ERROR);
    CHECK(fvm_draw_preview_packed(device, wire, sizeof(wire)-1, 2, NULL, NULL) == FVM_INVALID_ARGUMENT);
    wire[sizeof(wire)-1] = 0x7f;
    wire[sizeof(wire)-2] = 0xc0;
    CHECK(fvm_draw_preview_packed(device, wire, sizeof(wire), 2, NULL, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(solid(pixels, sizeof(pixels), clear));
    words(wire, rows, sizeof(rows) / sizeof(rows[0]));
    units = cost;
    CHECK(fvm_draw_preview_packed(device, wire, sizeof(wire), 2, charge, &units) == FVM_OK && !units);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(!memcmp(pixels, expected, sizeof(pixels)));
    CHECK(pair(device, program, 0, 0) == FVM_OK);
    CHECK(fvm_draw_preview_packed(device, wire, sizeof(wire), 2, NULL, NULL) == FVM_UNSUPPORTED);
    fvm_graphics_device_destroy(device);
    return 1;
}
