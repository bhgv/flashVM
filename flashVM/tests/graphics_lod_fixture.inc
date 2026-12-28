/* Copyright (c) 2026 bhgv
 * EN: Independent color-coded mip oracles for raster texture derivatives.
 * RU: Независимые цветовые эталоны mip для производных растеризации.
 */


/* EN: Fill each mip/face with its own constant RGBA, so the chosen level
 * is observable without relying on the production sampler's arithmetic.
 * RU: Заполнить уровни и грани разными RGBA, чтобы выбор mip наблюдался
 * независимо от арифметики рабочего сэмплера. */
static int lod_texture(FVM_GraphicsDevice *device, FVM_GraphicsHandle *tex, unsigned int faces)
{
    const unsigned char colors[4][4] = {
        {255,0,0,255}, {0,255,0,255}, {0,0,255,255}, {255,255,255,255}
    };
    unsigned char data[8U * 8U * 4U];
    unsigned int face;
    unsigned int level;
    CHECK(fvm_graphics_texture_create(device, 8, 8, faces, 0, tex) == FVM_OK);
    for (face = 0; face < faces; ++face)
    {
        for (level = 0; level < 4U; ++level)
        {
            unsigned int i;
            unsigned int bytes = (8U >> level) * (8U >> level) * 4U;
            for (i = 0; i < bytes; i += 4U)
            {
                memcpy(data + i, colors[level], 4);
            }
            CHECK(fvm_graphics_texture_upload(device, *tex, face, level, data, bytes) == FVM_OK);
        }
    }
    return 1;
}


/* EN: A 4x4 viewport with UV varying 0..1 samples an 8x8 base with LOD 1.
 * Multiplying UV, mip bias, and a dependent TEX alter the expected mip;
 * one-shot RTT has the same footprint and cancellation is transactional.
 * RU: Viewport 4x4 и UV 0..1 дают LOD 1 для базы 8x8. Масштаб, bias,
 * зависимый TEX меняют mip. RTT имеет тот же footprint; отмена атомарна. */
static int implicit_lod(void)
{
    const unsigned long vertices[] = {
        0xbf800000UL,0x3f800000UL,0x3f000000UL,0x3f800000UL,0,0,
        0x3f800000UL,0x3f800000UL,0x3f000000UL,0x3f800000UL,0x3f800000UL,0,
        0x3f800000UL,0xbf800000UL,0x3f000000UL,0x3f800000UL,0x3f800000UL,0x3f800000UL,
        0xbf800000UL,0xbf800000UL,0x3f000000UL,0x3f800000UL,0,0x3f800000UL
    };
    const unsigned long perspective_vertices[] = {
        0xbf800000UL,0x3f800000UL,0x3f000000UL,0x3f800000UL,0,0,
        0x40000000UL,0x40000000UL,0x3f000000UL,0x40000000UL,0x3f800000UL,0,
        0xbf800000UL,0xbf800000UL,0x3f000000UL,0x3f800000UL,0,0
    };
    const unsigned char order[] = {0,0,1,0,2,0,0,0,2,0,3,0};
    const FVM_RasterColor red = {255,0,0,255};
    const FVM_RasterColor green = {0,255,0,255};
    const FVM_RasterColor blue = {0,0,255,255};
    const FVM_RasterColor mixed = {0,128,128,255};
    const FVM_RasterColor white = {255,255,255,255};
    const Operand temp = {AGAL_TEMP, 0, IDENTITY};
    const Operand one = {AGAL_CONSTANT, 1, IDENTITY};
    const Operand test_x = {AGAL_TEMP, 1, 0};
    const float double_uv[] = {2,2,1,1};
    const float small_uv[] = {0.125f,0.125f,0,0};
    const float one_uv[] = {1,1,0,0};
    const float singular_x[] = {1.125f,0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vb, ib, tex, cube, target, dependent, program;
    Movie vertex, fragment;
    unsigned char wire[96];
    unsigned char data[64];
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
    CHECK(lod_texture(device, &tex, 1));
    CHECK(lod_texture(device, &cube, 6));
    CHECK(fvm_graphics_texture_create(device, 4, 4, 1, 1, &target) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 4, 4, 1, 1, &dependent) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 2, tex) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, 15, Position, Unused);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, 3, Color, Unused);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, Varying, 2, 0, 0, 1, 1, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, red) == FVM_OK);
    /* 36 prior draw work + 16 * (3 reads + 2 helper instructions) = 116.
     * 36 прежних единиц + 16 * (3 чтения + 2 команды соседей) = 116. */
    budget = 115U;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 0, 2, charge, &budget) == FVM_ERROR);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), red));
    budget = 116U;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, ib, 0, 2, charge, &budget) == FVM_OK && !budget);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), green));
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, target, 0, 0, ib, 0, 2, NULL, NULL, NULL) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, target, 0, 0, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), green));

    /* Repeat addresses must not wrap coordinates before the derivative.
     * Repeat не должен переносить координаты до вычисления производной. */
    begin(&fragment, 1);
    emit(&fragment, AGAL_MUL, AGAL_TEMP, 0, 3, Varying, Constant);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, temp, 2, 0, 0, 1, 1, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, double_uv, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), blue));
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, small_uv, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), red));

    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, Varying, 2, 4, 0, 0, 2, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), mixed));
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, Varying, 2, -8, 0, 0, 1, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), red));

    /* The helper outside the right edge can be killed or divide by zero.
     * The center remains valid, and the y neighbor still defines LOD 1.
     * Сосед за правым краем может получить KIL или деление на ноль.
     * Центр допустим, а сосед y всё ещё задаёт LOD 1. */
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, one_uv, 4) == FVM_OK);
    begin(&fragment, 1);
    emit(&fragment, AGAL_SUB, AGAL_TEMP, 1, 1, Constant, Varying);
    emit(&fragment, AGAL_KIL, 0, 0, 0, test_x, Unused);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, Varying, 2, 0, 0, 0, 1, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), green));
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, singular_x, 4) == FVM_OK);
    begin(&fragment, 1);
    emit(&fragment, AGAL_SUB, AGAL_TEMP, 1, 1, Constant, Varying);
    emit(&fragment, AGAL_RCP, AGAL_TEMP, 1, 1, test_x, Unused);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, Varying, 2, 0, 0, 0, 1, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), green));

    /* Dependent texture stores UV steps of 64/255; a repeat seam has a
     * larger discontinuity and selects white (coarsest mip).
     * Зависимая текстура хранит шаг UV 64/255; шов repeat даёт белый mip. */
    for (y = 0; y < 4U; ++y)
    {
        for (x = 0; x < 4U; ++x)
        {
            unsigned char *p = data + (y * 4U + x) * 4U;
            p[0] = (unsigned char)(x * 64U);
            p[1] = (unsigned char)(y * 64U);
            p[2] = 0;
            p[3] = 255;
        }
    }
    CHECK(fvm_graphics_texture_upload(device, dependent, 0, 0, data, sizeof(data)) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 1, dependent) == FVM_OK);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_TEMP, 0, 15, Varying, 1, 0, 0, 1, 0, 0);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, temp, 2, 0, 0, 0, 1, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (y = 0; y < 4U; ++y)
    {
        for (x = 0; x < 4U; ++x)
        {
            const FVM_RasterColor expected = x == 3U || y == 3U ? white : green;
            CHECK(solid(pixels + (y * 4U + x) * 4U, 4, expected));
        }
    }

    /* Cube projection onto the center's positive-Z face: direction xy
     * spans [-1,1], so each pixel changes projected UV by 0.25.
     * Проекция куба на +Z: xy в [-1,1], изменение UV 0.25 за пиксель. */
    CHECK(fvm_graphics_texture_bind(device, 2, cube) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, double_uv, 4) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 1, 1, one_uv, 4) == FVM_OK);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MUL, AGAL_TEMP, 0, 3, Varying, Constant);
    emit(&fragment, AGAL_SUB, AGAL_TEMP, 0, 3, temp, one);
    emit(&fragment, AGAL_MOV, AGAL_TEMP, 0, 4, Constant, Unused);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, temp, 2, 0, 1, 0, 1, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 2) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && solid(pixels, sizeof(pixels), green));
    /* Perspective oracle: u(x)=x/(8-x), so texel footprints at x=0.5,
     * 1.5 and 2.5 are 1.313, 1.790 and 2.585. Nearest mip is 0,1,1.
     * Перспективный эталон: u(x)=x/(8-x); ближайшие mip 0,1,1. */
    words(wire, perspective_vertices, sizeof(perspective_vertices)/sizeof(perspective_vertices[0]));
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 3, wire, 72) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 2, tex) == FVM_OK);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, Varying, 2, 0, 0, 0, 1, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, white) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (y = 0; y < 4U; ++y)
    {
        for (x = 0; x < 4U; ++x)
        {
            FVM_RasterColor expected = x + y < 3U ? (x == 0 ? red : green) : white;
            CHECK(solid(pixels + (y * 4U + x) * 4U, 4, expected));
        }
    }
    fvm_graphics_device_destroy(device);
    puts("GraphicsDraw implicit mip LOD, bias, dependent TEX, cube, RTT and budget: PASS");
    return 1;
}
