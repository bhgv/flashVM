/* Copyright (c) 2026 bhgv
 * EN: Texture topology, packed subresources, row snapshots and loss.
 * RU: Топология текстур, плотные подресурсы, снимки строк и потеря.
 */


/* EN: Exercise 2D and cube storage with a byte-level independent mock.
 * RU: Испытать хранилища 2D и куба независимым побайтовым mock. */
static int test_textures(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsTextureInfo texture;
    FVM_GraphicsTextureLevel level;
    FVM_GraphicsBufferInfo buffer;
    FVM_GraphicsDeviceInfo state;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    FVM_GraphicsHandle image;
    FVM_GraphicsHandle cube;
    FVM_GraphicsHandle raw;
    FVM_GraphicsHandle unchanged;
    MockDevice mock;
    unsigned char padded[28];
    unsigned char pixel[4] = {23, 45, 67, 89};
    unsigned int i;
    const unsigned char expected[24] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
        17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28};
    memset(&mock, 0, sizeof(mock));
    for (i = 0; i < sizeof(padded); ++i)
    {
        padded[i] = (unsigned char)(i + 1U);
    }
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    config.byte_limit = 128UL;
    config.buffer_limit = 3;
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &other) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, FVM_GRAPHICS_TEXTURE_2D, 3, 2, 2, &image) == FVM_OK);
    texture.struct_size = sizeof(texture);
    CHECK(fvm_graphics_texture_info(device, image, &texture) == FVM_OK &&
        texture.kind == FVM_GRAPHICS_TEXTURE_2D && texture.width == 3 && texture.height == 2 &&
        texture.faces == 1 && texture.levels == 2 && texture.bytes == 28);
    level.struct_size = sizeof(level);
    CHECK(fvm_graphics_texture_level(device, image, 0, 0, &level) == FVM_OK &&
        level.width == 3 && level.height == 2 && !level.offset && level.row_bytes == 12 && level.bytes == 24);
    buffer.struct_size = sizeof(buffer);
    CHECK(fvm_graphics_buffer_info(device, image, &buffer) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_upload_elements(device, image, 0, 1, pixel, 4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_level(device, image, 0, 0, padded, 16, sizeof(padded)) == FVM_OK);
    memset(padded, 0x55, sizeof(padded));
    CHECK(!memcmp(mock.bytes, expected, sizeof(expected)) && mock.bytes[24] == 0 && mock.uploads == 1);
    CHECK(fvm_graphics_texture_level(device, image, 0, 1, &level) == FVM_OK &&
        level.width == 1 && level.height == 1 && level.offset == 24 && level.bytes == 4);
    CHECK(fvm_graphics_texture_upload_level(device, image, 0, 1, pixel, 4, 4) == FVM_OK &&
        !memcmp(mock.bytes + 24, pixel, 4) && !memcmp(mock.bytes, expected, sizeof(expected)));
    CHECK(fvm_graphics_texture_upload_level(device, image, 0, 0, padded, 11, sizeof(padded)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_level(device, image, 0, 0, padded, 16, sizeof(padded) - 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_level(device, image, 0, 0, padded, (size_t)-1, sizeof(padded)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_level(device, image, 1, 0, padded, 16, sizeof(padded)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_level(other, image, 0, 0, padded, 16, sizeof(padded)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_level(device, image, 0, 2, &level) == FVM_INVALID_ARGUMENT && level.offset == 24);
    CHECK(mock.uploads == 2);
    mock.fail = 1;
    CHECK(fvm_graphics_texture_upload_level(device, image, 0, 0, padded, 16, sizeof(padded)) == FVM_ERROR &&
        mock.uploads == 3 && !memcmp(mock.bytes, expected, sizeof(expected)));
    mock.fail = 0;
    unchanged = image;
    CHECK(fvm_graphics_texture_create(device, FVM_GRAPHICS_TEXTURE_2D, 3, 2, 3, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_create(device, FVM_GRAPHICS_TEXTURE_CUBE, 2, 3, 1, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_create(device, FVM_GRAPHICS_TEXTURE_CUBE, 4096, 4096, 1, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(unchanged.token == image.token && unchanged.owner == image.owner && mock.creates == 1);
    CHECK(fvm_graphics_texture_dispose(device, image) == FVM_OK);
    CHECK(fvm_graphics_texture_info(device, image, &texture) == FVM_INVALID_ARGUMENT && texture.bytes == 28);
    CHECK(fvm_graphics_texture_create(device, FVM_GRAPHICS_TEXTURE_CUBE, 2, 2, 2, &cube) == FVM_OK);
    CHECK(cube.token != image.token);
    CHECK(fvm_graphics_texture_info(device, cube, &texture) == FVM_OK && texture.faces == 6 && texture.bytes == 120);
    CHECK(fvm_graphics_texture_level(device, cube, 5, 1, &level) == FVM_OK && level.offset == 116 && level.bytes == 4);
    CHECK(fvm_graphics_texture_upload_level(device, cube, 5, 1, pixel, 4, 4) == FVM_OK);
    CHECK(!memcmp(mock.bytes + 116, pixel, 4));
    for (i = 0; i < 116U; ++i)
    {
        CHECK(mock.bytes[i] == 0);
    }
    CHECK(fvm_graphics_device_lose(device) == FVM_OK &&
        fvm_graphics_texture_dispose(device, cube) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 8, &raw) == FVM_OK);
    CHECK(fvm_graphics_texture_info(device, raw, &texture) == FVM_INVALID_ARGUMENT &&
        fvm_graphics_texture_dispose(device, raw) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_dispose(device, raw) == FVM_OK);
    fvm_graphics_device_destroy(device);
    CHECK(mock.releases == 3 && mock.disposes == 1 && !mock.order_error);
    CHECK(fvm_graphics_texture_create(other, FVM_GRAPHICS_TEXTURE_CUBE, 2, 2, 2, &cube) == FVM_OK);
    CHECK(info(other, &state) && state.used_bytes == 120 && state.buffers == 1);
    unchanged = cube;
    CHECK(fvm_graphics_texture_create(other, FVM_GRAPHICS_TEXTURE_2D, 2, 2, 1, &unchanged) == FVM_OUT_OF_MEMORY &&
        unchanged.token == cube.token && unchanged.owner == other);
    CHECK(fvm_graphics_texture_dispose(other, cube) == FVM_OK && info(other, &state) && !state.used_bytes);
    fvm_graphics_device_destroy(other);
    puts("GraphicsDevice R14 texture chains, padded snapshots and cube faces: PASS");
    return 1;
}
