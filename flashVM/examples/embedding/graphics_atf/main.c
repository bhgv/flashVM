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


/* EN: One original ETC1 RGB level with empty DXT/PVRTC ranges.
 * RU: Один оригинальный ETC1 RGB-уровень, пустые DXT/PVRTC. */
static const unsigned char etc_asset[] = {
    'A','T','F',0,0,21,3,2,2,1, /* Same legacy header / Тот же заголовок. */
    0,0,0,0,0,0,                /* No DXT/PVRTC / Нет DXT/PVRTC. */
    0,0,8,0,0xff,0,0,0,0,0,0   /* Green base, +2 modifier / Зелёная база. */
};


/* EN: One original tag 5 level, green RGB plus independent red-channel alpha.
 * RU: Один оригинальный уровень тега 5, зелёный RGB плюс независимая красная альфа. */
static const unsigned char alpha_asset[] = {
    'A','T','F',0,0,29,5,2,2,1, /* Legacy raw alpha header / Заголовок с альфой. */
    0,0,0,0,0,0,                /* No DXT/PVRTC / Нет DXT/PVRTC. */
    0,0,16,0,0xff,0,0,0,0,0,0, /* Complete RGB plane / Вся плоскость RGB. */
    0x44,0x88,0xff,0,0,0,0,0    /* Red + 2 = 70 / Красный + 2 = 70. */
};


/* EN: Tag 5 PVRTC-only 4x4 level; padded 8x8, four translucent words.
 * RU: Уровень PVRTC тега 5 4x4; дополнение 8x8, четыре прозрачных слова. */
static const unsigned char pvrtc_asset[] = {
    'A','T','F',0,0,45,5,2,2,1, /* Legacy length and shape / Размер и форма. */
    0,0,0,0,0,32, /* DXT absent, PVRTC 32 / Нет DXT, PVRTC 32. */
    0,0,0,0,0xba,0x3f,0x35,0x7a, /* Endpoint A selected / Выбран цвет A. */
    0,0,0,0,0xba,0x3f,0x35,0x7a, /* Second word / Второе слово. */
    0,0,0,0,0xba,0x3f,0x35,0x7a, /* Third word / Третье слово. */
    0,0,0,0,0xba,0x3f,0x35,0x7a, /* Fourth word / Четвёртое слово. */
    0,0,0 /* No ETC / Нет ETC. */
};


/* EN: Probe stable data/size, verify expected r/g/b/a on all pixels.
 * RU: Проверить стабильные data/size и эталонный r/g/b/a всех пикселей. */
static int run(const unsigned char *data, size_t size, unsigned int r,
    unsigned int g, unsigned int b, unsigned int a)
{
    FVM_GraphicsAtfInfo info; /* Framing metadata / Метаданные. */
    FVM_GraphicsAtfImage *image = NULL; /* Owned CPU image / Собственное CPU-изображение. */
    FVM_GraphicsDeviceConfig config; /* Owner resource limits / Лимиты. */
    FVM_GraphicsDevice *device = NULL; /* Destroy on any exit / Удалить в конце. */
    FVM_GraphicsHandle texture; /* Device-owned token / Токен устройства. */
    unsigned char pixels[64]; /* Exact 4x4 RGBA / Точные 4x4 RGBA. */
    int result = 1; /* Nonzero until verified / До проверки ненулевой. */
    info.struct_size = sizeof(info); /* ABI version by size / Версия ABI. */
    if (fvm_graphics_atf_image_decode(data,size,sizeof(pixels),&image) == FVM_OK && /* CPU decode before device / Decode до устройства. */
        fvm_graphics_atf_image_info(image,&info) == FVM_OK && /* Copy metadata / Копия метаданных. */
        fvm_graphics_device_config_init(&config) == FVM_OK && /* Defaults / По умолчанию. */
        fvm_graphics_device_create_cpu(&config,&device) == FVM_OK && /* CPU owner / CPU. */
        fvm_graphics_texture_create(device,info.width,info.height,info.faces,info.levels,&texture) == FVM_OK && /* Exact chain / Цепочка. */
        fvm_graphics_texture_upload_atf_image(device,texture,image,0) == FVM_OK && /* Exact chain, zero scratch / Полная цепочка без scratch. */
        fvm_graphics_texture_read(device,texture,0,0,pixels,sizeof(pixels)) == FVM_OK) /* Read resolved RGBA / Чтение. */
    { /* Success only / Только при успехе. */
        size_t i; /* Packed texel offset / Смещение пикселя. */
        printf("ATF first pixel: %u %u %u %u\n",(unsigned)pixels[0],(unsigned)pixels[1],(unsigned)pixels[2],(unsigned)pixels[3]); /* Report / Вывод. */
        result = 0; /* Assume all pixels match / Ожидаем совпадение. */
        for (i = 0; i < sizeof(pixels); i += 4) /* Read complete level / Проверить уровень. */
        { /* One texel / Один пиксель. */
            if (pixels[i] != r || pixels[i+1] != g || pixels[i+2] != b || pixels[i+3] != a) /* Independent oracle / Эталон. */
            { /* Mismatch / Несовпадение. */
                result = 1; /* Fail / Ошибка. */
                break; /* Stop on first difference / Остановиться. */
            } /* End color check / Конец проверки. */
        } /* End range check / Конец диапазона. */
    } /* End successful chain / Конец цепочки. */
    fvm_graphics_device_destroy(device); /* Includes texture; NULL safe / Включая текстуру. */
    fvm_graphics_atf_image_destroy(image); /* Independent owned image; NULL safe / Собственное изображение. */
    return result; /* Report failure to host / Код результата. */
} /* End of helper / Конец функции. */


/* EN: Version 3 opaque 4x4 red, fourth platform range present and skipped.
 * RU: Версия 3, красный DXT1 4x4, четвёртый вариант присутствует и пропущен. */
static const unsigned char versioned_asset[] = {
    'A','T','F',0,0,0,255,3,0,0,0,36,3,2,2,1, /* BE32 body / Тело BE32. */
    0,0,0,8,0,248,0,0,0,0,0,0, /* BC1 red / Красный BC1. */
    0,0,0,0,0,0,0,0, /* No PVRTC or ETC1 / Нет PVRTC/ETC1. */
    0,0,0,8,0,0,0,0,0,0,0,0 /* ETC2, unused / ETC2, не используется. */
};


/* EN: Version 3 ETC2-only with constant EAC alpha and red RGB.
 * RU: Версия 3 только ETC2 с постоянной EAC-альфой и красным RGB. */
static const unsigned char etc2_asset[] = {
    'A','T','F',0,0,0,255,3,0,0,0,36,5,2,2,1, /* Versioned RGBA / Версионный RGBA. */
    0,0,0,0,0,0,0,0,0,0,0,0, /* No DXT/PVRTC/ETC1 / Нет DXT/PVRTC/ETC1. */
    0,0,0,16,137,0,0,0,0,0,0,0, /* EAC alpha first / Сначала альфа EAC. */
    255,0,0,0,0,0,0,0 /* ETC2 color / Цвет ETC2. */
};


/* EN: Exercise DXT, ETC1 and PVRTC.
 * RU: Проверить DXT, ETC1 и PVRTC. */
int main(void)
{
    if (run(asset,sizeof(asset),255,0,0,255) || run(etc_asset,sizeof(etc_asset),2,255,2,255) || /* Opaque / Непрозрачные. */
        run(alpha_asset,sizeof(alpha_asset),2,255,2,70) || /* Straight alpha / Альфа. */
        run(pvrtc_asset,sizeof(pvrtc_asset),255,189,181,102) ||
        run(versioned_asset,sizeof(versioned_asset),255,0,0,255) || /* v3 DXT priority / Приоритет DXT. */
        run(etc2_asset,sizeof(etc2_asset),255,2,2,137)) /* Straight alpha / Прямая альфа. */
    { /* Any mismatch / Любое несовпадение. */
        return 1; /* Failure / Ошибка. */
    } /* End check / Конец проверки. */
    return 0; /* All passed / Все прошли. */
} /* End tutorial / Конец примера. */
