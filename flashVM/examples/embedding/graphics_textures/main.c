/* Copyright (c) 2026 bhgv
 * EN: Allocate RGBA8 mip chains and upload one padded image and cube face.
 * RU: Выделить цепочки RGBA8 и загрузить изображение с padding и грань куба.
 */
#include "flashvm/graphics_texture.h"
#include <stdio.h>
#include <stdlib.h>


/* EN: Return nonzero after storage, upload and lifetime checks.
 * Device is borrowed by this helper; main retains ownership.
 * RU: Вернуть ненулевое значение после проверки хранилища и жизни.
 * Устройство заимствовано, владеет им main. */
static int demonstrate(FVM_GraphicsDevice *device)
{
    FVM_GraphicsHandle image;          /* Texture token / Токен текстуры. */
    FVM_GraphicsHandle cube;           /* Cube token / Токен куба. */
    FVM_GraphicsTextureInfo texture;   /* Copied metadata / Снимок метаданных. */
    FVM_GraphicsTextureLevel level;   /* Copied subresource / Снимок уровня. */
    FVM_GraphicsDeviceInfo state;      /* Common resource budget / Общий бюджет. */
    const unsigned char pixels[28] = {255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255,
        99, 99, 99, 99, 255, 255, 255, 255, 0, 0, 0, 255, 64, 128, 192, 255};
    /* EN: Two rows with four bytes of inter-row padding. RU: Между строками 4 байта padding. */
    const unsigned char face[4] = {32, 96, 160, 255}; /* One RGBA pixel / Один пиксель. */

    /* EN: Create one 3x2 texture and a 2x2 cube, two levels each.
     * RU: Создать текстуру 3x2 и куб 2x2, по два уровня. */
    texture.struct_size = sizeof(texture);
    level.struct_size = sizeof(level);
    state.struct_size = sizeof(state);
    if (fvm_graphics_texture_create(device, FVM_GRAPHICS_TEXTURE_2D, 3, 2, 2, &image) != FVM_OK ||
        fvm_graphics_texture_create(device, FVM_GRAPHICS_TEXTURE_CUBE, 2, 2, 2, &cube) != FVM_OK ||
        fvm_graphics_texture_upload_level(device, image, 0, 0, pixels, 16, sizeof(pixels)) != FVM_OK ||
        fvm_graphics_texture_upload_level(device, cube, 5, 1, face, 4, sizeof(face)) != FVM_OK ||
        fvm_graphics_texture_info(device, image, &texture) != FVM_OK ||
        fvm_graphics_texture_level(device, cube, 5, 1, &level) != FVM_OK ||
        fvm_graphics_device_info(device, &state) != FVM_OK)
    {
        return 0; /* Main destroys all outstanding tokens / Main удалит остаток. */
    }
    printf("2D %ux%u levels=%u bytes=%lu\n", texture.width, texture.height, texture.levels,
        (unsigned long)texture.bytes); /* Metadata / Метаданные. */
    printf("cube face=5 mip=1 offset=%lu bytes=%lu\n", (unsigned long)level.offset,
        (unsigned long)level.bytes); /* Packed face layout / Разметка грани. */
    printf("owned %lu bytes\n", state.used_bytes); /* Logical total / Логический объём. */
    if (fvm_graphics_texture_dispose(device, image) != FVM_OK ||
        fvm_graphics_texture_dispose(device, cube) != FVM_OK ||
        fvm_graphics_device_info(device, &state) != FVM_OK)
    {
        return 0; /* Leave cleanup to main / Оставить очистку main. */
    }
    printf("disposed: %lu bytes\n", state.used_bytes); /* Zero expected / Ожидается ноль. */
    return state.used_bytes == 0; /* Verify accounting / Проверить учёт. */
}


/* EN: Own the portable CPU device for the entire tutorial.
 * RU: Владеть переносимым CPU-устройством на время примера. */
int main(void)
{
    FVM_GraphicsDeviceConfig config; /* Retained resource budget / Бюджет ресурсов. */
    FVM_GraphicsDevice *device = NULL; /* Owner-local device / Устройство владельца. */
    int ok; /* Result of the tutorial / Результат примера. */

    if (fvm_graphics_device_config_init(&config) != FVM_OK ||
        fvm_graphics_device_create_cpu(&config, &device) != FVM_OK)
    {
        fprintf(stderr, "cannot create graphics device\n");
        return EXIT_FAILURE; /* No transferred resource / Нет переданного ресурса. */
    }
    ok = demonstrate(device); /* Borrow device / Заимствовать устройство. */
    fvm_graphics_device_destroy(device); /* Always release all resources / Всегда удалить ресурсы. */
    return ok ? EXIT_SUCCESS : EXIT_FAILURE; /* Propagate error / Сообщить результат. */
}
