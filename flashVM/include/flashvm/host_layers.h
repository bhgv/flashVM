/* Copyright (c) 2026 bhgv
 * EN: Optional retained MovieClip images for host-side composition.
 * RU: Необязательные сохранённые изображения MovieClip для композиции на стороне хоста.
 */
#ifndef FLASHVM_HOST_LAYERS_H
#define FLASHVM_HOST_LAYERS_H
#include "movieclip.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_HOST_LAYER_LIMIT 32U /* Maximum number of ordered layers in one scene. */

/* EN: Owner-thread scene cache. Holds only native pixels and detached capture keys.
 * RU: Кэш потока-владельца. Хранит только пиксели и независимые ключи растера. */
typedef struct FVM_HostLayers FVM_HostLayers;


/* EN: One layer in ascending painter order. RGBA8 pixels use straight alpha.
 * RU: Слой в порядке рисования. Пиксели RGBA8 с прямой альфой. */
typedef struct FVM_HostLayer
{
    const unsigned char *pixels; /* Borrowed clip-local pixels, origin (0,0). */
    size_t stride;               /* Bytes per row. */
    unsigned width;              /* Texture width in local pixels. */
    unsigned height;             /* Texture height in local pixels. */
    FVM_Affine world;            /* Maps local pixels to FlashVM stage coordinates. */
    unsigned long revision;      /* A different value requires a texture upload. */
    unsigned char opacity;       /* Host composition alpha, from 0 to 255. */
    unsigned char visible;       /* Zero hides this layer while preserving its slot. */
} FVM_HostLayer;


/* EN: Allocate an empty cache in *out, or return INVALID_ARGUMENT for null out
 * or OUT_OF_MEMORY. Pixels are allocated on the first successful update.
 * RU: Создать пустой кэш в *out. Для null вернуть INVALID_ARGUMENT, при нехватке
 * памяти OUT_OF_MEMORY. Пиксели выделяются при первом успешном обновлении. */
FVM_API FVM_Result fvm_host_layers_create(FVM_HostLayers **out);


/* EN: Destroy the caller-owned cache and its pixels. Accepts null. Call only
 * between updates and after the host has finished with the borrowed images.
 * RU: Освободить принадлежащий вызывающему кэш. Допускается null. Вызывать между
 * обновлениями после окончания чтения заимствованных изображений. */
FVM_API void fvm_host_layers_destroy(FVM_HostLayers *layers);


/* [GC:] EN: Snapshot root's direct MovieClips on the context owner thread.
 * The caller keeps root alive for the call. Reuse unchanged local pixels and
 * commit the entire frame on success. UNSUPPORTED requests ordinary full-frame
 * rendering. Errors preserve the previous frame. No timeline tick or GPU calls.
 * RU: Снять снимок прямых MovieClip корня в потоке-владельце контекста. Вызывающий
 * удерживает root на время вызова. Сохранить неизменные пиксели и принять весь
 * кадр при успехе. UNSUPPORTED требует обычной отрисовки кадра. Ошибки сохраняют
 * прошлый кадр. Не продвигает таймлайн и не обращается к GPU. */
FVM_API FVM_Result fvm_host_layers_update(FVM_HostLayers *layers, FVM_Context *context, FVM_Object *root);


/* EN: Copy the descriptor at zero-based index to out. NOT_FOUND ends iteration.
 * The read-only pixels expire at the next successful update or destruction.
 * Errors leave out unchanged. Call on the same thread as update.
 * RU: Скопировать описание с индексом от нуля в out. NOT_FOUND завершает обход.
 * Пиксели действуют до успешного обновления или освобождения. При ошибке out
 * сохраняется. Вызывать в том же потоке, что и обновление. */
FVM_API FVM_Result fvm_host_layers_get(const FVM_HostLayers *layers, unsigned index, FVM_HostLayer *out);

#ifdef __cplusplus
}
#endif
#endif
