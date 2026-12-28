/* Copyright (c) 2026 bhgv
 * EN: Explicit reference blend factors, independent of provider ABI v1.
 * RU: Явные факторы эталонного смешивания независимо от ABI v1.
 */
#ifndef FLASHVM_GRAPHICS_BLEND_H
#define FLASHVM_GRAPHICS_BLEND_H
#include "graphics_device.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum FVM_GraphicsBlendFactor
{
    FVM_GRAPHICS_FACTOR_ZERO = 0,
    FVM_GRAPHICS_FACTOR_ONE,
    FVM_GRAPHICS_FACTOR_SOURCE_COLOR,
    FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_COLOR,
    FVM_GRAPHICS_FACTOR_SOURCE_ALPHA,
    FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_ALPHA,
    FVM_GRAPHICS_FACTOR_DESTINATION_COLOR,
    FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_COLOR,
    FVM_GRAPHICS_FACTOR_DESTINATION_ALPHA,
    FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_ALPHA
} FVM_GraphicsBlendFactor;

typedef struct FVM_GraphicsBlendFactorsState
{
    size_t struct_size;                    /* Exact size / Точный размер. */
    int enabled;                           /* Explicit factors / Явные факторы. */
    FVM_GraphicsBlendFactor source;        /* Source multiplier / Множитель источника. */
    FVM_GraphicsBlendFactor destination;   /* Destination multiplier / Множитель назначения. */
} FVM_GraphicsBlendFactorsState;


/* EN: Enable explicit additive factors for a configured reference draw
 * device: clamp(src*Fs + dst*Fd) per RGBA lane. Factors use normalized,
 * straight RGBA; this is not the legacy normalized source-over operation.
 * Independent color masks apply after blending. No provider ABI mutation;
 * failure preserves all state. Configure, loss, or a successful explicit
 * set_pipeline resets to the legacy blend mode; other field edits preserve.
 * RU: Включить аддитивные факторы для настроенного эталонного draw:
 * clamp(src*Fs + dst*Fd) на компоненту RGBA. Нормированный прямой RGBA,
 * не старый нормализованный source-over. Маски цвета применяются после.
 * ABI провайдера не меняется; отказ сохраняет состояние. Configure, loss
 * и успешный явный set_pipeline сбрасывают факторы, изменения полей сохраняют.
 */
FVM_API FVM_Result fvm_graphics_device_set_blend_factors(FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactor source, FVM_GraphicsBlendFactor destination);


/* EN: Copy explicit factor state, including disabled default ONE/ZERO.
 * Caller initializes struct_size. No output change on failure.
 * RU: Копировать состояние, включая отключённые ONE/ZERO по умолчанию.
 * Вызывающий задаёт struct_size. При отказе результат не меняется.
 */
FVM_API FVM_Result fvm_graphics_device_get_blend_factors(const FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactorsState *out);

#ifdef __cplusplus
}
#endif
#endif
