/* Copyright (c) 2026 bhgv
 * EN: Independent packing oracle for R14 staging textures with CPU and mock.
 * RU: Независимый эталон упаковки текстур R14 с CPU и mock.
 */


/* EN: Verify exact face/mip bytes, budget, token type isolation and loss.
 * RU: Проверить точные байты граней/уровней, бюджет, типы токенов, потерю. */
static int test_texture_cpu(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDeviceInfo state;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    FVM_GraphicsHandle image;
    FVM_GraphicsHandle cube;
    FVM_GraphicsHandle raw;
    FVM_GraphicsHandle unchanged;
    FVM_GraphicsTextureInfo layout;
    FVM_GraphicsTextureLevel span;
    FVM_GraphicsBufferInfo buffer;
    FVM_GraphicsCommand command;
    size_t completed = 19;
    const unsigned char color[] = {7, 9, 11, 13};
    const DeviceBuffer *entry;
    const unsigned char *data;
    unsigned int face;
    unsigned int i;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    layout.struct_size = sizeof(layout);
    CHECK(fvm_graphics_texture_layout(4, 2, FVM_GRAPHICS_TEXTURE_2D, 0, &layout) == FVM_OK &&
        layout.width == 4 && layout.bytes == 44 && layout.levels == 3);
    CHECK(fvm_graphics_texture_layout(3, 2, FVM_GRAPHICS_TEXTURE_2D, 0, &layout) == FVM_INVALID_ARGUMENT &&
        layout.width == 4 && layout.bytes == 44);
    layout.struct_size = 0;
    CHECK(fvm_graphics_texture_layout(2, 2, FVM_GRAPHICS_TEXTURE_CUBE, 0, &layout) == FVM_INVALID_ARGUMENT &&
        layout.width == 4 && layout.bytes == 44);
    config.byte_limit = 180;
    config.buffer_limit = 3;
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &other) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 4, 2, FVM_GRAPHICS_TEXTURE_2D, 0, &image) == FVM_OK);
    layout.struct_size = sizeof(layout);
    span.struct_size = sizeof(span);
    CHECK(fvm_graphics_texture_info(device, image, &layout) == FVM_OK &&
        layout.width == 4 && layout.height == 2 && layout.faces == 1 &&
        layout.levels == 3 && layout.face_bytes == 44 && layout.bytes == 44);
    CHECK(fvm_graphics_texture_level(device, image, 0, 0, &span) == FVM_OK &&
        span.width == 4 && span.height == 2 && span.offset == 0 && span.bytes == 32);
    CHECK(fvm_graphics_texture_level(device, image, 0, 1, &span) == FVM_OK &&
        span.width == 2 && span.height == 1 && span.offset == 32 && span.bytes == 8);
    CHECK(fvm_graphics_texture_level(device, image, 0, 2, &span) == FVM_OK &&
        span.width == 1 && span.height == 1 && span.offset == 40 && span.bytes == 4);
    CHECK(fvm_graphics_texture_upload(device, image, 0, 2, color, sizeof(color)) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_CUBE, 0, &cube) == FVM_OK);
    CHECK(fvm_graphics_texture_info(device, cube, &layout) == FVM_OK &&
        layout.faces == 6 && layout.levels == 2 && layout.face_bytes == 20 && layout.bytes == 120);
    for (face = 0; face < 6; ++face)
    {
        unsigned char pixel[4] = {0, 0, 0, 255};
        pixel[0] = (unsigned char)(face + 1U);
        CHECK(fvm_graphics_texture_level(device, cube, face, 1, &span) == FVM_OK &&
            span.offset == 20U * face + 16U && span.bytes == 4);
        CHECK(fvm_graphics_texture_upload(device, cube, face, 1, pixel, sizeof(pixel)) == FVM_OK);
    }
    CHECK(fvm_graphics_texture_level(device, cube, 6, 1, &span) == FVM_INVALID_ARGUMENT && span.offset == 116);
    CHECK(fvm_graphics_texture_upload(device, cube, 2, 1, color, 3) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload(device, cube, 5, 2, color, 4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload(device, cube, 5, 1, NULL, 4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload(other, cube, 5, 1, color, 4) == FVM_INVALID_ARGUMENT);
    buffer.struct_size = sizeof(buffer);
    CHECK(fvm_graphics_buffer_info(device, cube, &buffer) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_upload(device, cube, 0, color, 4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_dispose(device, cube) == FVM_INVALID_ARGUMENT);
    memset(&command, 0, sizeof(command));
    command.struct_size = sizeof(command);
    command.kind = FVM_GRAPHICS_COMMAND_UPLOAD;
    command.args.upload.handle = cube;
    command.args.upload.data = color;
    command.args.upload.bytes = 4;
    CHECK(fvm_graphics_device_submit(device, &command, 1, &completed) == FVM_INVALID_ARGUMENT && completed == 19);
    entry = fvm_graphics_device_lookup(device, image);
    CHECK(entry && entry->native);
    data = (const unsigned char *)entry->native;
    for (i = 0; i < 40; ++i)
    {
        CHECK(data[i] == 0);
    }
    CHECK(!memcmp(data + 40, color, 4));
    entry = fvm_graphics_device_lookup(device, cube);
    CHECK(entry && entry->native);
    data = (const unsigned char *)entry->native;
    for (face = 0; face < 6; ++face)
    {
        for (i = 0; i < 16; ++i)
        {
            CHECK(data[face * 20U + i] == 0);
        }
        CHECK(data[face * 20U + 16U] == face + 1U && !data[face * 20U + 17U] &&
            !data[face * 20U + 18U] && data[face * 20U + 19U] == 255);
    }
    CHECK(info(device, &state) && state.buffers == 2 && state.used_bytes == 164);
    unchanged = cube;
    CHECK(fvm_graphics_texture_create(device, 3, 2, 1, 0, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_create(device, 2, 4, 6, 0, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_create(device, 2, 2, 1, 3, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_create(device, 4, 4, 1, 0, &unchanged) == FVM_OUT_OF_MEMORY);
    CHECK(unchanged.owner == cube.owner && unchanged.token == cube.token);
    CHECK(fvm_graphics_buffer_create(device, 16, &raw) == FVM_OK);
    CHECK(fvm_graphics_texture_info(device, raw, &layout) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_dispose(device, raw) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_dispose(device, image) == FVM_OK);
    CHECK(fvm_graphics_texture_dispose(device, image) == FVM_INVALID_ARGUMENT);
    CHECK(info(device, &state) && state.buffers == 2 && state.used_bytes == 136);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK && fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(info(device, &state) && !state.buffers && !state.used_bytes);
    CHECK(fvm_graphics_texture_info(device, cube, &layout) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_create(device, 2, 2, 1, 1, &unchanged) == FVM_OK && unchanged.token != cube.token);
    fvm_graphics_device_destroy(other);
    fvm_graphics_device_destroy(device);
    puts("GraphicsDevice R14 texture staging mip/cube layout, bytes and tokens: PASS");
    return 1;
}


/* EN: Independent mock verifies synchronous copy and rollback on provider failure.
 * RU: Независимый mock проверяет синхронное копирование и откат при отказе. */
static int test_texture_mock(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle texture;
    MockDevice mock;
    const unsigned char bytes[4] = {23, 45, 67, 89};
    memset(&mock, 0, sizeof(mock));
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 1, 1, 0, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 1, bytes, 4) == FVM_OK);
    CHECK(!memcmp(mock.bytes + 8, bytes, 4));
    mock.fail = 1;
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 0, bytes, 4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 1, bytes, 4) == FVM_ERROR);
    CHECK(!memcmp(mock.bytes + 8, bytes, 4));
    mock.fail = 0;
    fvm_graphics_device_destroy(device);
    CHECK(mock.creates == 1 && mock.releases == 1 && mock.disposes == 1 && !mock.order_error);
    puts("GraphicsDevice texture staging independent mock: PASS");
    return 1;
}
