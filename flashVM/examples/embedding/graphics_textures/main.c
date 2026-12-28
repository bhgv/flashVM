/* Copyright (c) 2026 bhgv
 * EN: Allocate RGBA8 cube data and sample an uploaded mip without a GPU.
 * RU: Выделить данные куба RGBA8 и выбрать загруженный mip без GPU.
 */
#include "flashvm/graphics_sampler.h" /* Layout, upload and sampling / Разметка, загрузка, выборка. */
#include <stdio.h> /* Print results / Вывод результатов. */
#include <stdlib.h> /* Process result / Код завершения. */


/* EN: Run a windowless example; release all resources on success and failure.
 * RU: Выполнить пример без окна; освободить ресурсы при успехе и отказе. */
int main(void)
{
    FVM_GraphicsDeviceConfig config; /* Retained budget / Бюджет. */
    FVM_GraphicsDevice *device = NULL; /* Owner device / Устройство владельца. */
    FVM_GraphicsHandle cube; /* Live cube token / Токен куба. */
    FVM_GraphicsTextureInfo info; /* Whole packed layout / Полная разметка. */
    FVM_GraphicsTextureLevel mip; /* One subresource / Один подресурс. */
    FVM_GraphicsSamplerState sampler; /* Reference filter settings / Режимы выборки. */
    const unsigned char rgba[4] = {23, 45, 67, 255}; /* One RGBA8 texel / Один тексель. */
    float sample[FVM_GRAPHICS_SAMPLE_COMPONENTS]; /* Normalized result / Нормированный результат. */
    int ok; /* Chained error check / Цепочка проверки. */
    info.struct_size = sizeof(info); /* Exact public layout / Точный размер. */
    mip.struct_size = sizeof(mip); /* Exact level layout / Точный размер. */
    ok = fvm_graphics_device_config_init(&config) == FVM_OK && /* Default limits / Пределы. */
         fvm_graphics_device_create_cpu(&config, &device) == FVM_OK && /* CPU provider / Провайдер CPU. */
         fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_CUBE, 0, &cube) == FVM_OK && /* Full chain / Цепочка. */
         fvm_graphics_texture_info(device, cube, &info) == FVM_OK && /* Whole size / Размер. */
         fvm_graphics_texture_level(device, cube, FVM_GRAPHICS_CUBE_NEGATIVE_Z, 1, &mip) == FVM_OK && /* Last face / Последняя грань. */
         fvm_graphics_texture_upload(device, cube, FVM_GRAPHICS_CUBE_NEGATIVE_Z, 1, rgba, sizeof(rgba)) == FVM_OK && /* Upload / Загрузить. */
         fvm_graphics_sampler_init(&sampler) == FVM_OK; /* Defaults clamp, nearest / Defaults. */
    if (ok) /* Sample only with a valid device and texture / Только с живой текстурой. */
    {
        sampler.filter = FVM_GRAPHICS_TEXTURE_LINEAR; /* Bilinear within face / Билинейный. */
        sampler.mip = FVM_GRAPHICS_MIP_NEAREST; /* Select explicit LOD / Выбрать LOD. */
        ok = fvm_graphics_texture_sample_cube(device, cube, 0, 0, -1, 1, &sampler, sample) == FVM_OK; /* -Z mip1 / Грань -Z. */
    }
    if (ok) /* Show exact packed and sampled values / Показать значения. */
    {
        printf("%u faces, %u levels, %lu bytes; last mip offset %lu\n",
            info.faces, info.levels, (unsigned long)info.bytes, (unsigned long)mip.offset); /* Layout / Разметка. */
        printf("sample RGBA8: %u %u %u %u\n", (unsigned int)(sample[0]*255.0+0.5),
            (unsigned int)(sample[1]*255.0+0.5), (unsigned int)(sample[2]*255.0+0.5),
            (unsigned int)(sample[3]*255.0+0.5)); /* Convert normalized lanes for display / Байтовый вывод. */
        ok = fvm_graphics_texture_dispose(device, cube) == FVM_OK; /* Expire token / Удалить токен. */
    }
    if (device) /* Cleanup on success and failure / Освободить при любом исходе. */
    {
        fvm_graphics_device_destroy(device); /* Includes all remaining tokens / Все оставшиеся токены. */
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE; /* Report result / Результат. */
}
