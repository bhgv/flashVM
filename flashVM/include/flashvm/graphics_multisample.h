/* Copyright (c) 2026 bhgv
 * EN: Reference CPU backbuffer multisample attachment and active sample query.
 * RU: Эталонная многовыборочная поверхность CPU и запрос числа проб.
 */
#ifndef FLASHVM_GRAPHICS_MULTISAMPLE_H
#define FLASHVM_GRAPHICS_MULTISAMPLE_H

#include "graphics_target.h"


#define FVM_GRAPHICS_REFERENCE_SAMPLE_1 1U /* Pixel center / Центр пикселя. */
#define FVM_GRAPHICS_REFERENCE_SAMPLE_2 2U /* Two diagonal samples / Две диагональные пробы. */
#define FVM_GRAPHICS_REFERENCE_SAMPLE_4 4U /* Four rotated-grid samples / Четыре пробы. */
#define FVM_GRAPHICS_REFERENCE_SAMPLE_8 8U /* Eight stratified samples / Восемь проб. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Configure the CPU reference backbuffer with 1, 2, 4 or 8 samples per
 * pixel and optional per-sample D24S8 (with_depth is 0 or 1). The resolved
 * front/back color pair remains ordinary RGBA8. All retained storage is
 * budgeted; failure preserves the previous configuration and active target.
 * Owner thread, synchronous; other providers may support only one sample.
 * RU: Настроить backbuffer эталона CPU с 1, 2, 4 или 8 пробами на пиксель
 * и необязательной D24S8 на пробу (with_depth — 0 или 1).
 * Разрешённая пара front/back остаётся обычной RGBA8. Всё постоянное
 * хранилище в бюджете; отказ сохраняет прежнюю конфигурацию и цель.
 * Поток владельца, синхронно; прочие провайдеры могут иметь лишь одну пробу. */
FVM_API FVM_Result fvm_graphics_device_configure_reference_multisample(
    FVM_GraphicsDevice *device, unsigned int width, unsigned int height,
    unsigned int samples, int with_depth);


/* EN: Select base texture face with 1, 2, 4 or 8 samples and optional D24S8.
 * Multisampling requires the built-in CPU device. The texture's resolved
 * RGBA8 or RGBA16F storage keeps its format; each new scope begins from that image,
 * with independent temporary samples and fresh depth/stencil. Successful
 * draws resolve immediately; uploads to that face invalidate its sample
 * colors, which the next draw expands from the resolved image. No implicit
 * mip generation. Failure preserves the previous scope. Owner thread only.
 * RU: Выбрать базовую грань текстуры с 1, 2, 4 или 8 пробами и D24S8.
 * Multisampling требует встроенный CPU. Формат RGBA8 или RGBA16F сохраняется;
 * новая область начинается из этого изображения, с независимыми временными
 * пробами и новой глубиной/stencil. Успешный draw сразу делает resolve;
 * upload в эту грань инвалидирует цвет проб, следующий draw разворачивает
 * разрешённое изображение. Без неявных mip. Отказ сохраняет прежнюю
 * область. Только поток владельца. */
FVM_API FVM_Result fvm_graphics_device_set_render_texture_multisample(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle texture, unsigned int face,
    unsigned int samples, int with_depth);


/* EN: Return active target sample count (backbuffer or texture scope),
 * zero for a null, lost, or unconfigured device. Owner thread; no callback.
 * RU: Вернуть число проб активной цели (backbuffer или текстуры);
 * ноль для null, потерянного или ненастроенного устройства. Без callback. */
FVM_API unsigned int fvm_graphics_device_reference_samples(const FVM_GraphicsDevice *device);

#ifdef __cplusplus
}
#endif
#endif
