/* Copyright (c) 2026 bhgv
 * EN: Import an original one-block ATF asset without a GPU.
 * RU: Импорт оригинального одноблочного ATF без GPU.
 */
#include "flashvm/graphics_atf.h" /* Probe and upload / Проверка и загрузка. */
#include <stdio.h> /* Report decoded color / Печать цвета. */


/* EN: One legacy 4x4 opaque red DXT1 level, empty alternative ranges.
 * RU: Один старый уровень 4x4 красного DXT1, пустые альтернативы. */
static const unsigned char asset[] = {
    'A','T','F',0,0,21,3,2,2,1, /* Legacy length and shape / Длина и форма. */
    0,0,8,0,0xf8,0,0,0,0,0,0, /* BC1 red endpoint and selectors / Цвет. */
    0,0,0,0,0,0                 /* No PVRTC or ETC / Нет PVRTC/ETC. */
};


/* EN: Create, decode, check and release a CPU texture.
 * RU: Создать, декодировать, проверить и освободить CPU-текстуру. */
int main(void)
{
    FVM_GraphicsAtfInfo info; /* Validated metadata / Метаданные. */
    FVM_GraphicsDeviceConfig config; /* Owner resource limits / Лимиты. */
    FVM_GraphicsDevice *device = NULL; /* Destroy on any exit / Удалить в конце. */
    FVM_GraphicsHandle texture; /* Device-owned token / Токен устройства. */
    unsigned char pixels[64]; /* Exact 4x4 RGBA / Точные 4x4 RGBA. */
    int result = 1; /* Nonzero until verified / До проверки ненулевой. */
    info.struct_size = sizeof(info); /* ABI version by size / Версия ABI. */
    if (fvm_graphics_atf_probe(asset,sizeof(asset),&info) == FVM_OK && /* Validate / Проверка. */
        fvm_graphics_device_config_init(&config) == FVM_OK && /* Defaults / По умолчанию. */
        fvm_graphics_device_create_cpu(&config,&device) == FVM_OK && /* CPU owner / CPU. */
        fvm_graphics_texture_create(device,info.width,info.height,info.faces,info.levels,&texture) == FVM_OK && /* Exact chain / Цепочка. */
        fvm_graphics_texture_upload_atf(device,texture,asset,sizeof(asset),sizeof(pixels)) == FVM_OK && /* Atomic decode / Атомарно. */
        fvm_graphics_texture_read(device,texture,0,0,pixels,sizeof(pixels)) == FVM_OK) /* Read resolved RGBA / Чтение. */
    { /* Success only / Только при успехе. */
        printf("ATF first pixel: %u %u %u %u\n",(unsigned)pixels[0],(unsigned)pixels[1],(unsigned)pixels[2],(unsigned)pixels[3]); /* Report / Вывод. */
        if (pixels[0] == 255 && !pixels[1] && !pixels[2] && pixels[3] == 255) /* Independent red check / Проверка красного. */
        { /* Match / Совпадает. */
            result = 0; /* Success / Успех. */
        } /* End check / Конец проверки. */
    } /* End successful chain / Конец цепочки. */
    fvm_graphics_device_destroy(device); /* Includes texture; NULL safe / Включая текстуру. */
    return result; /* Report failure to host / Код результата. */
} /* End of example / Конец примера. */
