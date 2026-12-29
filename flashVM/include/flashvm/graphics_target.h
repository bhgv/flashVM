/* Copyright (c) 2026 bhgv
 * EN: Scoped reference rendering to the base face of RGBA8 or CPU RGBA16F.
 * RU: Эталонное рисование в базовую грань RGBA8 или CPU RGBA16F.
 */
#ifndef FLASHVM_GRAPHICS_TARGET_H
#define FLASHVM_GRAPHICS_TARGET_H
#include "graphics_depth.h"
#include "graphics_texture.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Select face (0 for 2D; 0..5 for cube), mip zero, on the configured
 * reference device. with_depth is 0 or 1. An optional temporary D24S8
 * attachment starts at depth 1, stencil zero, and counts in used_bytes.
 * The target begins with a full viewport, no scissor, and independent
 * pipeline/stencil state copied from the preceding scope where applicable.
 * Clear and indexed draw address the selected face; readback still reads
 * the presented backbuffer. Single sample; see graphics_multisample.h for the scoped MSAA variant. No implicit mip generation or GPU ABI.
 * On failure previous selection and attachments remain unchanged.
 * The token is weak; disposal, successful configure/present or loss ends
 * the scope. Owner thread only; no callback may re-enter the device.
 * RU: Выбрать face (0 для 2D; 0..5 для cube), mip 0 настроенного
 * эталонного устройства. with_depth строго 0/1. Временная D24S8
 * создаётся с глубиной 1 и stencil 0, входит в used_bytes.
 * Полный viewport, scissor выключен; отдельное состояние pipeline/stencil
 * наследуется из предыдущей области, где применимо.
 * Clear и draw работают с выбранной гранью; readback читает прежний front.
 * Одна проба; вариант MSAA в graphics_multisample.h. Без неявных mip и GPU ABI. При отказе прежний выбор и данные целы.
 * Токен слабый; dispose, успешные configure/present или loss завершают
 * область. Только поток владельца; callback не входит повторно. */
FVM_API FVM_Result fvm_graphics_device_set_render_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, int with_depth);


/* EN: End the texture scope, release temporary samples and return to the unchanged backbuffer pipeline
 * and depth/stencil. Texture color is already committed by each successful
 * clear/draw. On inactive device return error; otherwise idempotent.
 * RU: Завершить область текстуры, освободить временные пробы, вернуть прежние pipeline и D24S8 back.
 * Цвет текстуры уже опубликован успешными clear/draw. Ошибка на неактивном
 * устройстве, иначе повторный вызов допустим. */
FVM_API FVM_Result fvm_graphics_device_set_render_back(FVM_GraphicsDevice *device);


/* EN: Copy active target extent in pixels (not viewport); width and height
 * must be distinct writable pointers. No callback or mutation; outputs remain
 * unchanged for null arguments, aliasing or a lost/unconfigured device.
 * RU: Скопировать размеры активной цели в пикселях (не viewport); width и
 * height — разные записываемые указатели. Без callback и изменений; при null,
 * совпадении указателей или потере/отсутствии настройки результаты неизменны. */
FVM_API FVM_Result fvm_graphics_device_render_size(const FVM_GraphicsDevice *device,
    unsigned int *width, unsigned int *height);


/* EN: Copy the active target into caller RGBA8 rows, saturating half to [0,1].
 * Width/height are positive destination pixels; stride/capacity in bytes.
 * Clip to overlapping extent without scaling; preserve other bytes/padding.
 * opaque=1 sets copied alpha to 255, 0 retains straight RGBA. Synchronous
 * owner thread; no reentry, no pointer retained, no present or state change.
 * A bounded private snapshot ensures destination is unchanged on failure.
 * RU: Копировать цель в строки RGBA8, ограничив half до [0,1].
 * Width/height — положительные размеры назначения, stride/capacity в байтах.
 * Ограничить общей областью без масштаба, сохранить прочие байты и padding.
 * opaque=1 задаёт alpha 255 в копии, 0 сохраняет straight RGBA. Синхронно
 * в потоке владельца; без повторного входа, сохранения указателя и вывода.
 * Ограниченный закрытый снимок сохраняет назначение при отказе. */
FVM_API FVM_Result fvm_graphics_device_copy_render_target(FVM_GraphicsDevice *device,
    void *rgba, unsigned int width, unsigned int height, size_t stride,
    size_t capacity, int opaque);

#ifdef __cplusplus
}
#endif
#endif
