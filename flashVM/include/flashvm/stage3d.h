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

#ifdef __cplusplus
}
#endif
#endif
