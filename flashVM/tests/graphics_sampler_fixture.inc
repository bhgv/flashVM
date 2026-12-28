/* Copyright (c) 2026 bhgv
 * EN: Sampler provider read capability and late failure regression.
 * RU: Возможность чтения провайдера и регрессия позднего отказа выборки.
 */


/* EN: Reuse the independent fixed-buffer provider; prove the missing extension
 * and failure after two successful reads leave caller output untouched.
 * RU: Использовать независимый провайдер с фиксированным буфером; доказать,
 * что отсутствие расширения и отказ после двух чтений сохраняют выход. */
static int test_sampler_provider(void)
{
    const FVM_GraphicsGeometryBackend geometry = {
        sizeof(FVM_GraphicsGeometryBackend), FVM_GRAPHICS_GEOMETRY_ABI, mock_vertex_read
    };
    const unsigned char pixels[16] = {255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,255,255};
    FVM_GraphicsDeviceConfig config;
    MockDevice mock;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle texture;
    double rgba[4] = {-1,-2,-3,-4};
    const FVM_GraphicsTextureWrap clamp = FVM_GRAPHICS_TEXTURE_CLAMP;
    memset(&mock, 0, sizeof(mock));
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_2D, 1, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_sample(device, texture, 0, 0, 0.5, 0.5,
        clamp, clamp, FVM_GRAPHICS_TEXTURE_LINEAR, rgba) == FVM_UNSUPPORTED);
    CHECK(!mock.read_calls && rgba[0] == -1 && rgba[3] == -4);
    fvm_graphics_device_destroy(device);
    memset(&mock, 0, sizeof(mock));
    CHECK(fvm_graphics_device_create_with_geometry(&config, &MockBackend, NULL, &geometry, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_2D, 1, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 0, pixels, sizeof(pixels)) == FVM_OK);
    mock.fail_read_at = 3;
    CHECK(fvm_graphics_texture_sample(device, texture, 0, 0, 0.5, 0.5,
        clamp, clamp, FVM_GRAPHICS_TEXTURE_LINEAR, rgba) == FVM_ERROR && mock.read_calls == 3);
    CHECK(rgba[0] == -1 && rgba[1] == -2 && rgba[2] == -3 && rgba[3] == -4);
    CHECK(fvm_graphics_texture_sample(device, texture, 0, 0, 0.5, 0.5,
        clamp, clamp, FVM_GRAPHICS_TEXTURE_LINEAR, rgba) == FVM_OK && mock.read_calls == 7);
    CHECK(rgba[0] == 0.5 && rgba[1] == 0.5 && rgba[2] == 0.5 && rgba[3] == 1.0);
    CHECK(!memcmp(mock.bytes, pixels, sizeof(pixels)));
    fvm_graphics_device_destroy(device);
    CHECK(mock.disposes == 1 && !mock.order_error);
    puts("GraphicsSampler independent provider capability and late read rollback: PASS");
    return 1;
}
