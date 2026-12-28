/* Copyright (c) 2026 bhgv
 * EN: Configure 4x reference samples and inspect clear/resolve and D24S8.
 * RU: Настроить 4x эталонные пробы, проверить очистку, resolve и D24S8.
 */
#include "flashvm/graphics_multisample.h" /* Common API / Общий API. */
#include <stdio.h> /* Print results / Вывести результаты. */
#include <stdlib.h> /* Exit status / Код завершения. */


/* EN: Create, clear and present a single 4x pixel, then release the device.
 * RU: Создать, очистить и показать один пиксель 4x, затем удалить устройство. */
int main(void)
{ /* All device access stays on this owner thread / Один поток владельца. */
    FVM_GraphicsDeviceConfig config; /* Caller-owned device limits / Пределы. */
    FVM_GraphicsDevice *device = NULL; /* Owned after successful create / Владелец. */
    const FVM_RasterColor color = {32, 64, 96, 255}; /* Identical color per sample / Цвет каждой пробы. */
    unsigned char rgba[4]; /* One resolved output pixel / Разрешённый пиксель. */
    unsigned char depth[16]; /* Four packed D24S8 samples / Четыре D24S8. */
    FVM_GraphicsHandle texture; /* Optional 8x texture target / Цель текстуры 8x. */
    unsigned int s; /* Sample iterator / Номер пробы. */
    int result = EXIT_FAILURE; /* Failure until all checks pass / Пока отказ. */
    if (fvm_graphics_device_config_init(&config) != FVM_OK || /* Initialize limits / Пределы. */
        fvm_graphics_device_create_cpu(&config, &device) != FVM_OK) /* Create CPU device / CPU. */
    { /* No device ownership on failed creation / Нет владения при ошибке создания. */
        return result; /* Propagate failure / Передать отказ. */
    } /* Device is now owned / Устройство принадлежит вызывающему. */
    if (fvm_graphics_device_configure_reference_multisample(device, 1, 1, /* One pixel / Один пиксель. */
            FVM_GRAPHICS_REFERENCE_SAMPLE_4, 1) == FVM_OK && /* Four samples plus D24S8 / Четыре D24S8. */
        fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, color, 0.5, 23) == FVM_OK && /* Clear all / Очистка. */
        fvm_graphics_device_reference_samples(device) == FVM_GRAPHICS_REFERENCE_SAMPLE_4 && /* Query active target / Запрос. */
        fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK && /* Raw sample order / Порядок. */
        fvm_graphics_device_present(device) == FVM_OK && /* Publish resolved back / Показ. */
        fvm_graphics_device_readback(device, rgba, sizeof(rgba)) == FVM_OK) /* Copy resolved front / Копия. */
    { /* Outputs valid only after all success checks / Выходы действительны. */
        printf("4x resolved RGBA: %u %u %u %u\n", (unsigned)rgba[0], (unsigned)rgba[1], /* Red and green / R и G. */
            (unsigned)rgba[2], (unsigned)rgba[3]); /* Blue and alpha / B и A. */
        for (s = 0; s < FVM_GRAPHICS_REFERENCE_SAMPLE_4; ++s) /* Print all samples / Все пробы. */
        { /* D24S8 record is 4 bytes / Четыре байта. */
            printf("sample %u: %u %u %u %u\n", s, (unsigned)depth[s * 4U], /* Index and D24 low / Номер и младший байт. */
                (unsigned)depth[s * 4U + 1U], (unsigned)depth[s * 4U + 2U], (unsigned)depth[s * 4U + 3U]); /* Other bytes / Остальные. */
        } /* End sample iteration / Конец обхода. */
        /* Demonstrate an independent multisample texture scope / Независимая область текстуры. */
        if (fvm_graphics_texture_create(device, 1, 1, 1, 1, &texture) == FVM_OK && /* Base texture / Текстура. */
            fvm_graphics_device_set_render_texture_multisample(device, texture, 0, /* 2D face / Грань. */
                FVM_GRAPHICS_REFERENCE_SAMPLE_8, 0) == FVM_OK && /* Eight color samples / Восемь проб. */
            fvm_graphics_device_clear(device, color) == FVM_OK && /* Clear texture / Очистка текстуры. */
            fvm_graphics_device_reference_samples(device) == FVM_GRAPHICS_REFERENCE_SAMPLE_8 && /* Active count / Число проб цели. */
            fvm_graphics_texture_read(device, texture, 0, 0, rgba, sizeof(rgba)) == FVM_OK && /* Resolved color / Разрешённый цвет. */
            fvm_graphics_device_set_render_back(device) == FVM_OK && /* Restore back / Вернуть back. */
            fvm_graphics_device_reference_samples(device) == FVM_GRAPHICS_REFERENCE_SAMPLE_4) /* Original samples / Прежние пробы. */
        { /* Only success reaches this block / Только при успехе. */
            printf("8x texture RGBA: %u %u %u %u\n", (unsigned)rgba[0], (unsigned)rgba[1], /* Resolved R/G / R/G. */
                (unsigned)rgba[2], (unsigned)rgba[3]); /* Resolved B/A / B/A. */
            result = EXIT_SUCCESS; /* Device destruction also releases texture / Удаление освобождает текстуру. */
        } /* Any failed API leaves failure status / При отказе код ошибки. */
    } /* Original device is valid even after configuration failure / Владение сохраняется. */
    fvm_graphics_device_destroy(device); /* Release surface and CPU state / Освободить ресурсы. */
    return result; /* Return observed status / Наблюдаемый статус. */
} /* End of example / Конец примера. */
