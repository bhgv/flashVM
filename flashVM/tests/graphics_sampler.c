/* Copyright (c) 2026 bhgv
 * EN: Exact texel centers, wrapping seams, alpha, mip/face and failure tests.
 * RU: Точные центры, швы wrap, alpha, mip/грани и проверки отказов.
 */
#include "flashvm/graphics_sampler.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>


/* EN: Fail a test with its line and condition, let caller clean resources.
 * RU: Сообщить строку и условие отказа, оставить очистку вызывающему. */
#define CHECK(c) do { \
    if (!(c)) { \
        fprintf(stderr, "sampler line %d: %s\n", __LINE__, #c); \
        return 0; \
    } \
} while (0)


/* EN: Read normalized sample and compare four independently chosen byte-scale
 * values, including fractional texels. Device and texture remain borrowed.
 * RU: Считать нормированную пробу и сверить независимые значения в шкале
 * байта, включая дробные тексели. Устройство и текстура заимствованы. */
static int sample(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, unsigned int level, double u, double v,
    FVM_GraphicsTextureWrap wu, FVM_GraphicsTextureWrap wv, FVM_GraphicsTextureFilter filter,
    double r, double g, double b, double a)
{
    double actual[4];
    double expected[4];
    unsigned int i;
    expected[0] = r;
    expected[1] = g;
    expected[2] = b;
    expected[3] = a;
    CHECK(fvm_graphics_texture_sample(device, texture, face, level, u, v,
        wu, wv, filter, actual) == FVM_OK);
    for (i = 0; i < 4U; ++i)
    {
        if (fabs(actual[i] * 255.0 - expected[i]) > 1e-9)
        {
            fprintf(stderr, "sampler lane %u: expected %.12g got %.12g\n", i, expected[i],
                actual[i] * 255.0);
            return 0;
        }
    }
    return 1;
}


/* EN: Test real CPU storage, explicit mip, face, normalized addressing and
 * failure-atomic output. The caller owns both devices and destroys them.
 * RU: Проверить CPU-хранилище, явный mip, грань, адресацию и неизменность
 * выхода при ошибке. Вызывающий владеет обоими устройствами. */
static int run(FVM_GraphicsDevice *device, FVM_GraphicsDevice *other)
{
    FVM_GraphicsHandle texture;
    FVM_GraphicsHandle cube;
    FVM_GraphicsHandle raw;
    const unsigned char pixels[16] = {255,0,0,0, 0,255,0,64, 0,0,255,128, 255,255,255,255};
    const unsigned char mip[4] = {17, 33, 99, 123};
    const FVM_GraphicsTextureWrap c = FVM_GRAPHICS_TEXTURE_CLAMP;
    const FVM_GraphicsTextureWrap w = FVM_GRAPHICS_TEXTURE_REPEAT;
    const FVM_GraphicsTextureFilter n = FVM_GRAPHICS_TEXTURE_NEAREST;
    const FVM_GraphicsTextureFilter l = FVM_GRAPHICS_TEXTURE_LINEAR;
    double output[4] = {-1,-2,-3,-4};
    volatile double zero = 0.0;
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_2D, 0, &texture) == FVM_OK);
    CHECK(sample(device, texture, 0, 0, 0.25, 0.25, c, c, n, 0, 0, 0, 0));
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 0, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 1, mip, sizeof(mip)) == FVM_OK);
    CHECK(sample(device, texture, 0, 0, 0.25, 0.25, c, c, n, 255, 0, 0, 0));
    CHECK(sample(device, texture, 0, 0, 0.75, 0.25, c, c, n, 0, 255, 0, 64));
    CHECK(sample(device, texture, 0, 0, 0.25, 0.75, c, c, n, 0, 0, 255, 128));
    CHECK(sample(device, texture, 0, 0, 0.75, 0.75, c, c, n, 255, 255, 255, 255));
    CHECK(sample(device, texture, 0, 0, 1.0, -DBL_MAX, c, c, n, 0, 255, 0, 64));
    CHECK(sample(device, texture, 0, 0, -DBL_MIN, 0.25, w, c, n, 0, 255, 0, 64));
    CHECK(sample(device, texture, 0, 0, DBL_MAX, -0.75, w, w, n, 255, 0, 0, 0));
    CHECK(sample(device, texture, 0, 0, 0.5, 0.5, c, c, l, 127.5, 127.5, 127.5, 111.75));
    CHECK(sample(device, texture, 0, 0, 0.25, 0.25, w, w, l, 255, 0, 0, 0));
    CHECK(sample(device, texture, 0, 0, 0.0, 0.25, w, c, l, 127.5, 127.5, 0, 32));
    CHECK(sample(device, texture, 0, 0, 0.0, 0.25, c, c, l, 255, 0, 0, 0));
    CHECK(sample(device, texture, 0, 0, 0.25, 1.0, c, w, l, 127.5, 0, 127.5, 64));
    CHECK(sample(device, texture, 0, 0, 0.0, 0.0, w, w, l, 127.5, 127.5, 127.5, 111.75));
    CHECK(sample(device, texture, 0, 1, -999, 44, w, c, l, 17, 33, 99, 123));
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_CUBE, 0, &cube) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, cube, 5, 1, mip, sizeof(mip)) == FVM_OK);
    CHECK(sample(device, cube, 5, 1, 0.25, 0.75, c, c, l, 17, 33, 99, 123));
    CHECK(sample(device, cube, 4, 1, 0.25, 0.75, c, c, n, 0, 0, 0, 0));
    CHECK(fvm_graphics_buffer_create(device, 16, &raw) == FVM_OK);
    CHECK(fvm_graphics_texture_sample(other, texture, 0, 0, 0, 0, c, c, n, output) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample(device, raw, 0, 0, 0, 0, c, c, n, output) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample(device, texture, 1, 0, 0, 0, c, c, n, output) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample(device, texture, 0, 2, 0, 0, c, c, n, output) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample(device, texture, 0, 0, 1/zero, 0, c, c, n, output) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample(device, texture, 0, 0, 0, zero/zero, c, c, n, output) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample(device, texture, 0, 0, 0, 0, (FVM_GraphicsTextureWrap)2, c, n, output) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample(device, texture, 0, 0, 0, 0, c, c, (FVM_GraphicsTextureFilter)2, output) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_dispose(device, texture) == FVM_OK);
    CHECK(fvm_graphics_texture_sample(device, texture, 0, 0, 0, 0, c, c, n, output) == FVM_INVALID_ARGUMENT);
    CHECK(output[0] == -1 && output[1] == -2 && output[2] == -3 && output[3] == -4);
    puts("GraphicsSampler RGBA8 centers, bilinear seams, faces, mip and invalid rollback: PASS");
    return 1;
}


/* EN: Instantiate two owner-thread CPU devices; release on all exit paths.
 * RU: Создать два CPU-устройства потока владельца; освободить при любом исходе. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    int ok = fvm_graphics_device_config_init(&config) == FVM_OK &&
        fvm_graphics_device_create_cpu(&config, &device) == FVM_OK &&
        fvm_graphics_device_create_cpu(&config, &other) == FVM_OK &&
        run(device, other);
    if (device)
    {
        fvm_graphics_device_destroy(device);
    }
    if (other)
    {
        fvm_graphics_device_destroy(other);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
