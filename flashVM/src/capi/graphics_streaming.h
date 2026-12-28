/* Copyright (c) 2026 bhgv
 * EN: Private CPU texture residency policy shared by guest, upload and sampler paths.
 * RU: Закрытая политика загруженных уровней CPU-текстуры для гостя, загрузки и выборки.
 */
#ifndef FLASHVM_GRAPHICS_STREAMING_H
#define FLASHVM_GRAPHICS_STREAMING_H
#include "graphics_device_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Set the positive streaming threshold on a newly allocated texture before
 * exposing it or uploading. The shorter side bounds the requested mip index.
 * Only owner thread; invalid selection does not modify the token.
 * RU: Установить положительный порог новой текстуры до публикации/загрузки.
 * Индекс ограничен короткой стороной. Поток владельца, при ошибке без изменений. */
FVM_Result fvm_graphics_texture_enable_streaming(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int level);

/* EN: Record a successfully published contiguous range for one face only.
 * Inputs already validated against the texture layout. No allocation/callback.
 * RU: Отметить успешно опубликованный диапазон одной грани после проверки
 * разметки. Без выделения и callback. */
void fvm_graphics_streaming_uploaded(DeviceBuffer *entry, unsigned int face,
    unsigned int first, unsigned int count);

/* EN: True for ordinary textures or a streamed texture whose common face mask
 * contains a level at or finer than the threshold. No provider callback.
 * RU: True для обычной текстуры или общей маски граней с уровнем не хуже
 * порога. Без callback провайдера. */
int fvm_graphics_streaming_ready(const DeviceBuffer *entry);

/* EN: Select two resident levels and interpolation fraction at finite lod.
 * Streamed ready entry only. Same level for nearest/no-mip or unavailable
 * neighbor. Returns no borrowed bytes and never invokes the provider.
 * RU: Выбрать два загруженных уровня и коэффициент при конечном lod.
 * Только готовая streaming-текстура. Один уровень для nearest/no-mip
 * или отсутствующего соседа. Без указателя на байты и callback. */
void fvm_graphics_streaming_levels(const DeviceBuffer *entry, FVM_GraphicsMipFilter mip,
    double lod, unsigned int *first, unsigned int *second, double *fraction);

#ifdef __cplusplus
}
#endif
#endif
