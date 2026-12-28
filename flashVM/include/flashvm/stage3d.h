/* Copyright (c) 2026 bhgv
 * EN: Owner-thread host snapshots of the current Stage3D software plane.
 * RU: Снимки текущей программной плоскости Stage3D для потока владельца.
 */
#ifndef FLASHVM_STAGE3D_H
#define FLASHVM_STAGE3D_H
#include "graphics_device.h"
#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Copy device info for index (currently only zero), or NOT_FOUND when no
 * live Context3D exists. out has exact struct_size and remains unchanged on error.
 * Call on the VM owner outside execution/rendering and GC callbacks.
 * RU: Скопировать info устройства index (пока только ноль), либо NOT_FOUND
 * без живого Context3D. out точного размера, при ошибке не меняется.
 * Вызов у владельца VM вне исполнения/вывода и callback GC. */
FVM_API FVM_Result fvm_stage3d_info(FVM_Context *context, unsigned int index, FVM_GraphicsDeviceInfo *out);


/* EN: Copy last presented packed top-first RGBA8 to caller storage with
 * sufficient capacity. No device handle leaves VM. Same restrictions as info.
 * RU: Скопировать показанный плотный RGBA8 сверху вниз в достаточную память
 * вызывающего. Дескриптор устройства не покидает VM. Ограничения как у info. */
FVM_API FVM_Result fvm_stage3d_readback(FVM_Context *context, unsigned int index, void *pixels, size_t capacity);



/* EN: Composite the last presented visible Stage3D plane onto an existing
 * straight RGBA8 raster. The caller owns dst and supplies finite invertible
 * stage-to-raster view. Clip using pixel centers, source-over, nearest
 * sampling; never read active back/texture. No device or storage escapes.
 * No plane, hidden, unconfigured, or nonfinite placement is a no-op.
 * Validation/readback failures preserve dst; owner outside VM/GC callbacks.
 * RU: Наложить последний показанный видимый слой Stage3D на straight RGBA8
 * хоста. dst принадлежит вызывающему; view конечное обратимое отображение
 * Stage в растр. Отсечение центрами пикселей, source-over, nearest; не
 * читать активную back/texture. Дескриптор и память не выдаются.
 * Нет слоя, скрыт, не настроен или нечисловое положение — без записи.
 * Ошибка проверки/чтения сохраняет dst; владелец вне VM/GC callback. */
struct FVM_Affine;
FVM_API FVM_Result fvm_stage3d_composite(FVM_Context *context, FVM_RasterSurface *dst,
    const struct FVM_Affine *view);

#ifdef __cplusplus
}
#endif
#endif
