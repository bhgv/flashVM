/* Copyright (c) 2026 bhgv
 * EN: Cube face orientation, nearest/bilinear sampling and error atomicity.
 * RU: Ориентация граней cube, nearest/bilinear и атомарность отказов.
 */
#include "flashvm/graphics_sampler.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>


#define CHECK(exp) do { \
    if (!(exp)) { \
        fprintf(stderr, "CubeSampler line %d: %s\n", __LINE__, #exp); \
        return 0; \
    } \
} while (0) /* Report failure / Сообщить отказ. */


/* EN: Reference directions for the top-left texel of each face and the
 * horizontal/vertical step toward the other texel centers. Independent
 * face layout oracle; no calls to the helper's major-axis mapper.
 * RU: Эталонные направления к левому верхнему текселю каждой грани и шаги
 * по горизонтали/вертикали к другим центрам. Независимый оракул ориентации. */
static const double directions[6][3][3] =
{
    {{1, .5, .5}, {0, 0, -1}, {0, -1, 0}},
    {{-1, .5, -.5}, {0, 0, 1}, {0, -1, 0}},
    {{-.5, 1, -.5}, {1, 0, 0}, {0, 0, 1}},
    {{-.5, -1, .5}, {1, 0, 0}, {0, 0, -1}},
    {{-.5, .5, 1}, {1, 0, 0}, {0, -1, 0}},
    {{.5, .5, -1}, {-1, 0, 0}, {0, -1, 0}}
};


/* EN: Populate each face/mip with a unique color and sample all 24 centers.
 * The caller owns and destroys the device. Also check ties, high magnitude,
 * tiny direction, explicit mip, linear center, type and failure rollback.
 * RU: Заполнить грани/mip уникальными цветами и проверить 24 центра.
 * Устройством владеет вызывающий. Проверить равные оси, большую/малую
 * величину, явный mip, билинейный центр, тип и откат при отказе. */
static int run(FVM_GraphicsDevice *device)
{
    FVM_GraphicsHandle cube;
    FVM_GraphicsHandle flat;
    unsigned char pixels[16];
    unsigned char mip[4];
    unsigned int face;
    unsigned int col;
    unsigned int row;
    unsigned int i;
    double d[3];
    float out[4];
    FVM_GraphicsSamplerState sampler;
    volatile double zero = 0.0;
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_CUBE, 0, &cube) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_2D, 0, &flat) == FVM_OK);
    for (face = 0; face < 6U; ++face)
    {
        for (i = 0; i < 4U; ++i)
        {
            pixels[4U*i] = (unsigned char)(face*32U+i*4U);
            pixels[4U*i+1U] = (unsigned char)(3U+i*8U);
            pixels[4U*i+2U] = 128U;
            pixels[4U*i+3U] = 255U;
        }
        mip[0] = (unsigned char)(220U+face);
        mip[1] = 11;
        mip[2] = 7;
        mip[3] = 15;
        CHECK(fvm_graphics_texture_upload(device, cube, face, 0, pixels, sizeof(pixels)) == FVM_OK);
        CHECK(fvm_graphics_texture_upload(device, cube, face, 1, mip, sizeof(mip)) == FVM_OK);
    }
    for (face = 0; face < 6U; ++face)
    {
        for (row = 0; row < 2U; ++row)
        {
            for (col = 0; col < 2U; ++col)
            {
                for (i = 0; i < 3U; ++i)
                {
                    d[i] = directions[face][0][i] + col*directions[face][1][i] +
                        row*directions[face][2][i];
                }
                CHECK(fvm_graphics_texture_sample_cube(device, cube, d[0], d[1], d[2], 0.0, &sampler, out) == FVM_OK);
                CHECK(fabs(out[0]*255.0 - (face*32U+(row*2U+col)*4U)) < 0.0001);
                CHECK(fabs(out[1]*255.0 - (3U+(row*2U+col)*8U)) < 0.0001);
                CHECK(fabs(out[2]*255.0 - 128.0) < 0.0001 && out[3] == 1.0);
            }
        }
        for (i = 0; i < 3U; ++i)
        {
            d[i] = directions[face][0][i] + .5*directions[face][1][i] +
                .5*directions[face][2][i];
        }
        sampler.filter = FVM_GRAPHICS_TEXTURE_LINEAR;
        CHECK(fvm_graphics_texture_sample_cube(device, cube, d[0], d[1], d[2], 0.0, &sampler, out) == FVM_OK);
        CHECK(fabs(out[0]*255.0 - (face*32U+6U)) < 0.0001);
        sampler.filter = FVM_GRAPHICS_TEXTURE_NEAREST;
        sampler.mip = FVM_GRAPHICS_MIP_NEAREST;
        CHECK(fvm_graphics_texture_sample_cube(device, cube, d[0], d[1], d[2], 1.0, &sampler, out) == FVM_OK);
        CHECK(fabs(out[0]*255.0 - (220U+face)) < 0.0001);
        sampler.mip = FVM_GRAPHICS_MIP_NONE;
    }
    CHECK(fvm_graphics_texture_sample_cube(device, cube, DBL_MAX, DBL_MAX, DBL_MAX, 0.0, &sampler, out) == FVM_OK);
    CHECK(out[0] == 0.0);
    CHECK(fvm_graphics_texture_sample_cube(device, cube, 0, DBL_MIN, DBL_MIN, 0.0, &sampler, out) == FVM_OK);
    CHECK(fabs(out[0]*255.0 - 76.0) < 0.0001);
    out[0] = -1;
    out[1] = -2;
    out[2] = -3;
    out[3] = -4;
    CHECK(fvm_graphics_texture_sample_cube(device, cube, 0, 0, 0, 0.0, &sampler, out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample_cube(device, cube, 1/zero, 0, 1, 0.0, &sampler, out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample_cube(device, cube, zero/zero, 0, 1, 0.0, &sampler, out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample_cube(device, flat, 1, 0, 0, 0.0, &sampler, out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample_cube(device, cube, 1, 0, 0, 1/zero, &sampler, out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_dispose(device, cube) == FVM_OK);
    CHECK(fvm_graphics_texture_sample_cube(device, cube, 1, 0, 0, 0.0, &sampler, out) == FVM_INVALID_ARGUMENT);
    CHECK(out[0] == -1 && out[1] == -2 && out[2] == -3 && out[3] == -4);
    puts("GraphicsCubeSampler all face orientations, explicit mip, ties and rollback: PASS");
    return 1;
}


/* EN: Run a CPU fixture; release all resources on success and failure.
 * RU: Запустить тест CPU; освободить всё при успехе и отказе. */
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
