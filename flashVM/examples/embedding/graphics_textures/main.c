/* Copyright (c) 2026 bhgv
 * EN: Allocate and upload a real RGBA8 mip face into bounded CPU staging.
 * RU: Выделить и загрузить RGBA8-уровень грани в ограниченный CPU staging.
 */
#include "flashvm/graphics_sampler.h"
#include <stdio.h>
#include <stdlib.h>


/* EN: Run a windowless example; release all resources on success and failure.
 * RU: Выполнить пример без окна; освободить ресурсы при успехе и отказе. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle cube;
    FVM_GraphicsTextureInfo info;
    FVM_GraphicsTextureLevel mip;
    const unsigned char rgba[4] = {23, 45, 67, 255};
    double sample[4];
    int ok;
    info.struct_size = sizeof(info);
    mip.struct_size = sizeof(mip);
    ok = fvm_graphics_device_config_init(&config) == FVM_OK &&
         fvm_graphics_device_create_cpu(&config, &device) == FVM_OK &&
         fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_CUBE, 0, &cube) == FVM_OK &&
         fvm_graphics_texture_info(device, cube, &info) == FVM_OK &&
         fvm_graphics_texture_level(device, cube, 5, 1, &mip) == FVM_OK &&
         fvm_graphics_texture_upload(device, cube, 5, 1, rgba, sizeof(rgba)) == FVM_OK &&
         fvm_graphics_texture_sample(device, cube, 5, 1, 0.5, 0.5,
             FVM_GRAPHICS_TEXTURE_CLAMP, FVM_GRAPHICS_TEXTURE_CLAMP,
             FVM_GRAPHICS_TEXTURE_LINEAR, sample) == FVM_OK;
    if (ok)
    {
        printf("%u faces, %u levels, %lu bytes; last mip offset %lu\n",
            info.faces, info.levels, (unsigned long)info.bytes, (unsigned long)mip.offset);
        printf("sample RGBA: %.0f %.0f %.0f %.0f\n", sample[0] * 255.0,
            sample[1] * 255.0, sample[2] * 255.0, sample[3] * 255.0);
        ok = fvm_graphics_texture_dispose(device, cube) == FVM_OK;
    }
    if (device)
    {
        fvm_graphics_device_destroy(device);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
