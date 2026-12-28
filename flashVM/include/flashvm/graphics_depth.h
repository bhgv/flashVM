/* Copyright (c) 2026 bhgv
 * EN: Common optional reference D24S8 attachment, no provider ABI change.
 * RU: Общее необязательное D24S8 эталона без изменения ABI провайдера.
 */
#ifndef FLASHVM_GRAPHICS_DEPTH_H
#define FLASHVM_GRAPHICS_DEPTH_H
#include "graphics_draw.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_REFERENCE_CLEAR_COLOR 1U /* Target RGBA8 / Цвет цели. */
#define FVM_GRAPHICS_REFERENCE_CLEAR_DEPTH 2U /* Target D24 / Глубина цели. */
#define FVM_GRAPHICS_REFERENCE_CLEAR_STENCIL 4U /* Target S8 / Stencil цели. */
#define FVM_GRAPHICS_REFERENCE_CLEAR_ALL 7U /* All attachments / Все поверхности. */

/* EN: Configure RGBA8 front/back plus one common D24S8 back attachment.
 * Depth starts at 1, stencil at zero. Retain four more bytes per pixel
 * in used_bytes; budget/allocation/provider failure preserves old state.
 * Require reference surface callbacks; old configure disables D24S8.
 * RU: Настроить RGBA8 front/back и общую D24S8 back. Глубина изначально 1,
 * stencil 0. Ещё четыре байта на пиксель входят в used_bytes.
 * Ошибка бюджета/памяти/провайдера сохраняет прежнее. Нужен эталонный ABI;
 * обычный configure отключает D24S8. */
FVM_API FVM_Result fvm_graphics_device_configure_reference_depth(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height);


/* EN: Nonzero for a live active common D24S8 attachment, else zero.
 * RU: Неноль для живой активной общей D24S8, иначе ноль. */
FVM_API int fvm_graphics_device_has_reference_depth(const FVM_GraphicsDevice *device);


/* EN: Clear selected attachments. Depth finite in [0,1], stencil 0..255
 * when selected. Masks independent of pipeline; zero validates surface only.
 * Missing D24S8 for selected depth/stencil rejects. Validate all before color
 * callback, then update infallible common attachment. No present.
 * RU: Очистить выбранные поверхности. При выборе глубина конечна в [0,1],
 * stencil 0..255. Маски независимы от pipeline; ноль проверяет поверхность.
 * Нет D24S8 при выборе depth/stencil — отказ. Всё проверить до color callback,
 * затем безошибочно обновить общую поверхность. Без present. */
FVM_API FVM_Result fvm_graphics_device_clear_reference(FVM_GraphicsDevice *device,
    unsigned int mask, FVM_RasterColor color, double depth, unsigned int stencil);


/* EN: Copy active target D24S8, four bytes per sample, pixel-major, top row first:
 * little-endian unsigned 24-bit normalized depth, then stencil byte.
 * No pointer escapes, no present. Capacity >= exact bytes; errors preserve out.
 * RU: Копировать D24S8 активной цели по четыре байта на пробу, по пикселям сверху:
 * little-endian uint24 нормализованной глубины, затем байт stencil.
 * Без выдачи указателя и present; capacity >= размер; отказ сохраняет out. */
FVM_API FVM_Result fvm_graphics_device_read_reference_depth(const FVM_GraphicsDevice *device,
    void *out, size_t capacity);

/* EN: Edit only depth state, keeping other canonical pipeline fields.
 * test/write are exact 0/1; compare selects a closed comparison.
 * RU: Изменить только depth, сохранив прочие поля канонического pipeline.
 * test/write строго 0/1, compare — закрытый селектор. */
FVM_API FVM_Result fvm_graphics_device_set_depth_state(FVM_GraphicsDevice *device,
    int test, int write, FVM_GraphicsCompare compare);

#ifdef __cplusplus
}
#endif
#endif
