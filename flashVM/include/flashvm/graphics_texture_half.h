/* Copyright (c) 2026 bhgv
 * EN: Native finite little-endian RGBA16F texture staging.
 * RU: Нативное хранилище конечных RGBA16F little-endian.
 */
#ifndef FLASHVM_GRAPHICS_TEXTURE_HALF_H
#define FLASHVM_GRAPHICS_TEXTURE_HALF_H
#include "graphics_texture.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_GRAPHICS_RGBA16F_BYTES 8U /* Four binary16 channels / Четыре binary16. */

/* EN: Compute the packed RGBA16F layout without allocation. Same POT/face/
 * level limits and exact-size output as fvm_graphics_texture_layout, but
 * eight bytes per texel and existing global byte cap. No device needed.
 * RU: Вычислить плотную разметку RGBA16F без выделения. Те же POT/грани/
 * mip и точный размер out, восемь байт на тексель и прежний общий лимит.
 * Без устройства. */
FVM_API FVM_Result fvm_graphics_texture_layout_half(unsigned int width,
    unsigned int height, unsigned int faces, unsigned int levels, FVM_GraphicsTextureInfo *out);


/* EN: Replace one complete RGBA16F mip face with tightly packed little-endian
 * binary16 components (R,G,B,A), exactly width*height*8 bytes. All components
 * must be finite; signed zero and subnormal values are admitted. A live
 * RGBA16F token on the built-in CPU device is required. No partial upload,
 * row padding, transfer function or normalization. All errors leave storage
 * and residency unchanged. Owner thread; source borrowed until return.
 * RU: Заменить целую грань mip RGBA16F плотными little-endian компонентами
 * binary16 (R,G,B,A), ровно width*height*8 байт. Все компоненты конечны;
 * нули обоих знаков и субнормальные значения допустимы. Нужен живой RGBA16F
 * встроенного CPU-устройства. Без частичной загрузки, padding, преобразования
 * цвета или нормировки. При отказе данные и резидентность неизменны.
 * Поток владельца; источник заимствован до возврата. */
FVM_API FVM_Result fvm_graphics_texture_upload_half(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    const void *rgba16f, size_t bytes);


/* EN: Copy the exact packed RGBA16F face/mip (including signed zero) into
 * caller memory. Same token/range/size rules, no conversion or allocation.
 * Only built-in CPU resources. On failure caller storage unchanged.
 * RU: Скопировать точный RGBA16F mip/грань (включая знаковые нули) в память
 * вызывающего. Те же правила токена/диапазона/размера, без преобразования
 * или выделения. Только встроенный CPU. При отказе выход неизменен. */
FVM_API FVM_Result fvm_graphics_texture_read_half(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    void *rgba16f, size_t bytes);

#ifdef __cplusplus
}
#endif
#endif
