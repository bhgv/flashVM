/* Copyright (c) 2026 bhgv
 * EN: Two-pass render-to-texture pixel oracles and isolation from backbuffer.
 * RU: Пиксельные эталоны двух проходов RTT и изоляция от backbuffer.
 */


/* EN: Draw before backbuffer configure, render into a 2D mip and cube face,
 * verify budget and malformed packet rollback, reject feedback, sample
 * the resulting texture in a second pass onto an independent backbuffer.
 * RU: Рисовать до configure, в mip 2D и грань cube, проверить откат бюджета
 * и неверного пакета, запрет feedback, второй проход в backbuffer. */
static int render_to_texture(void)
{
    const unsigned long vertex_words[] = {
        0xbf800000UL,0x3f800000UL,0x3f000000UL,0x3f800000UL,
        0x3f800000UL,0x3f800000UL,0x3f000000UL,0x3f800000UL,
        0xbf800000UL,0xbf800000UL,0x3f000000UL,0x3f800000UL
    };
    const unsigned char valid_indices[] = {0,0,1,0,2,0,0,0,1,0,2,0};
    const unsigned char bad_indices[] = {0,0,1,0,9,0};
    const unsigned char background[] = {0,0,255,255,0,0,255,255,0,0,255,255,0,0,255,255};
    const unsigned char expected[] = {255,0,0,255,0,0,255,255,0,0,255,255,0,0,255,255};
    const unsigned char masked[] = {255,255,0,255,0,0,255,255,0,0,255,255,0,0,255,255};
    const unsigned char cube_expected[] = {255,0,0,255,0,0,0,0,0,0,0,0,0,0,0,0};
    const unsigned char zero[] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    const float red[] = {1,0,0,1};
    const float green[] = {0,1,0,1};
    const float uv[] = {0.25f,0.25f,0,0};
    const FVM_RasterColor blue = {0,0,255,255};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vb, ib, tex, cube, program;
    FVM_GraphicsDeviceInfo before, after;
    FVM_GraphicsPipelineState state, saved;
    Movie vertex, fragment;
    unsigned char wire[48];
    unsigned char pixels[64];
    unsigned char base[64];
    size_t budget;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 4, &vb) == FVM_OK);
    words(wire, vertex_words, 12);
    CHECK(fvm_graphics_buffer_upload_elements(device, vb, 0, 3, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 6, 1, &ib) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 0, 6, valid_indices, sizeof(valid_indices)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK && pair(device, program, 0, 0) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, red, 4) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 4, 4, 1, 0, &tex) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, 6, 0, &cube) == FVM_OK);
    memset(base, 37, sizeof(base));
    CHECK(fvm_graphics_texture_upload(device, tex, 0, 0, base, sizeof(base)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, tex, 0, 1, background, sizeof(background)) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 0, tex) == FVM_OK); /* Unused slot safe. */
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    CHECK(fvm_graphics_device_info(device, &before) == FVM_OK && !before.width && !before.present_id);
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_ERROR);
    CHECK(fvm_graphics_buffer_upload_elements(device, ib, 3, 3, bad_indices, sizeof(bad_indices)) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, tex, 0, 1, ib, 0, 2, NULL, NULL, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device, tex, 0, 1, pixels, sizeof(background)) == FVM_OK &&
        !memcmp(pixels, background, sizeof(background)));
    budget = 6U;
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, tex, 0, 1, ib, 0, 1, NULL, charge, &budget) == FVM_ERROR);
    CHECK(fvm_graphics_texture_read(device, tex, 0, 1, pixels, sizeof(background)) == FVM_OK &&
        !memcmp(pixels, background, sizeof(background)));
    budget = 7U;
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, tex, 0, 1, ib, 0, 1, NULL, charge, &budget) == FVM_OK && !budget);
    CHECK(fvm_graphics_texture_read(device, tex, 0, 1, pixels, sizeof(expected)) == FVM_OK &&
        !memcmp(pixels, expected, sizeof(expected)));
    CHECK(fvm_graphics_texture_read(device, tex, 0, 1, pixels, sizeof(expected)-1) == FVM_INVALID_ARGUMENT &&
        !memcmp(pixels, expected, sizeof(expected)));
    CHECK(fvm_graphics_texture_read(device, tex, 0, 0, pixels, sizeof(base)) == FVM_OK && !memcmp(pixels, base, sizeof(base)));
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, cube, 5, 0, ib, 0, 1, NULL, NULL, NULL) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, cube, 5, 0, pixels, sizeof(cube_expected)) == FVM_OK &&
        !memcmp(pixels, cube_expected, sizeof(cube_expected)));
    CHECK(fvm_graphics_texture_read(device, cube, 4, 0, pixels, sizeof(zero)) == FVM_OK && !memcmp(pixels, zero, sizeof(zero)));
    CHECK(fvm_graphics_texture_read(device, cube, 5, 1, pixels, 4) == FVM_OK && !memcmp(pixels, zero, 4));
    CHECK(fvm_graphics_device_info(device, &after) == FVM_OK && before.used_bytes == after.used_bytes &&
        before.buffers == after.buffers && after.width == 0 && after.present_id == 0);
    CHECK(fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK);
    state.depth_write = 1;
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, tex, 0, 1, ib, 0, 1, &state, NULL, NULL) == FVM_UNSUPPORTED);
    state.depth_write = 0;
    state.viewport.width = 3;
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, tex, 0, 1, ib, 0, 1, &state, NULL, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK);
    state.color_mask = FVM_GRAPHICS_WRITE_GREEN;
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, green, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, tex, 0, 1, ib, 0, 1, &state, NULL, NULL) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, tex, 0, 1, pixels, sizeof(masked)) == FVM_OK &&
        !memcmp(pixels, masked, sizeof(masked)));
    /* Rebind existing target as input and reject read/write feedback. */
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, 15, Position, Unused);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, 3, Position, Unused);
    begin(&fragment, 1);
    {
        const Operand temp = {AGAL_TEMP, 0, IDENTITY};
        /* Vary UV by 0.25 per pixel: the 4x4 base gives LOD 0 + bias 1.
         * UV меняется на 0.25 за пиксель: база 4x4 даёт LOD 0 + bias 1. */
        emit(&fragment, AGAL_MUL, AGAL_TEMP, 0, 3, Varying, Constant);
        emit(&fragment, AGAL_ADD, AGAL_TEMP, 0, 3, temp, Constant);
        emit_tex(&fragment, AGAL_OUTPUT, 0, 15, temp, 0, 8, 0, 0, 1, 0);
    }
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, uv, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, tex, 0, 0, ib, 0, 1, NULL, NULL, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device, tex, 0, 0, pixels, sizeof(base)) == FVM_OK && !memcmp(pixels, base, sizeof(base)));
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, blue) == FVM_OK);
    CHECK(fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, cube, 0, 0, ib, 0, 1, NULL, NULL, NULL) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &after) == FVM_OK && after.present_id == 0);
    saved.struct_size = sizeof(saved);
    CHECK(fvm_graphics_device_get_pipeline(device, &saved) == FVM_OK && !memcmp(&saved, &state, sizeof(state)));
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(background)) == FVM_OK && !memcmp(pixels, background, sizeof(background)));
    CHECK(fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(masked)) == FVM_OK && !memcmp(pixels, masked, sizeof(masked)));
    CHECK(fvm_graphics_texture_dispose(device, tex) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_to_texture(device, tex, 0, 1, ib, 0, 0, NULL, NULL, NULL) == FVM_INVALID_ARGUMENT);
    fvm_graphics_device_destroy(device);
    puts("GraphicsDraw render-to-texture 2D mip/cube face, no backbuffer, feedback and second pass: PASS");
    return 1;
}
