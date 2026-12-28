/* Copyright (c) 2026 bhgv
 * EN: Bounded legacy Adobe Texture Format raw block admission and upload.
 * RU: Ограниченный импорт старого Adobe Texture Format с raw-блоками.
 */
#ifndef FLASHVM_GRAPHICS_ATF_H
#define FLASHVM_GRAPHICS_ATF_H
#include "graphics_texture.h"
#ifdef __cplusplus
extern "C" {
#endif

#define FVM_GRAPHICS_ATF_MAX_LEVELS 12U /* Baseline mip limit / Предел mip. */


/* EN: Accepted legacy wire formats, decoded to straight RGBA8.
 * RU: Допустимые старые форматы, декодируются в прямой RGBA8. */
typedef enum FVM_GraphicsAtfFormat
{
    FVM_GRAPHICS_ATF_RAW_DXT1 = 3, /* Opaque raw ATF (DXT1/ETC1/PVRTC1) / Непрозрачный raw ATF. */
    FVM_GRAPHICS_ATF_RAW_DXT5 = 5  /* Straight-alpha BC3, dual ETC1 or PVRTC1 / Прямая альфа BC3 или двойной ETC1. */
} FVM_GraphicsAtfFormat;


/* EN: Copy-only description of one validated legacy ATF prefix.
 * RU: Копируемое описание одного проверенного префикса старого ATF. */
typedef struct FVM_GraphicsAtfInfo
{
    size_t struct_size; /* Exact sizeof / Точный размер. */
    size_t encoded_bytes; /* Header plus declared body / Заголовок и тело. */
    FVM_GraphicsAtfFormat format; /* ATF wire tag, not chosen codec / Тег ATF, не кодек. */
    unsigned int width; /* Base pixels / Пиксели базы. */
    unsigned int height; /* Base pixels / Пиксели базы. */
    unsigned int faces; /* 1 or 6 / 1 или 6. */
    unsigned int levels; /* Stored mip prefix / Префикс mip. */
    size_t rgba_bytes; /* Decoded prefix logical size / Объём RGBA префикса. */
} FVM_GraphicsAtfInfo;


/* EN: Validate a stable borrowed span of available bytes, starting at ATF.
 * Consume just its declared legacy prefix; trailing bytes outside it are
 * permitted. Validate all three platform range lengths. Prefer complete DXT;
 * tag 3 admits opaque ETC1, tag 5 admits dual ETC1 planes (RGB then red as
 * alpha). If neither complete, accept full PVRTC1 4bpp. No mixed platform mips. Probe validates framing, not
 * ETC1 endpoint bits.
 * No complete admitted representation or unknown format: UNSUPPORTED;
 * malformed lengths/dimensions: INVALID_ARGUMENT. Out unchanged on failure.
 * No allocation, I/O, device or mutable global state.
 * RU: Проверить стабильный диапазон доступных байтов с начала ATF.
 * Проверяется только объявленный префикс; байты снаружи допустимы.
 * Проверяются длины трёх вариантов. Приоритет полному DXT; непрозрачный
 * формат 3 допускает полный ETC1, тег 5 — две плоскости ETC1 (RGB, затем
 * красный как альфа). При отсутствии обоих полных вариантов — PVRTC1 4bpp. Без смешивания mip. Probe проверяет
 * разметку, а не биты цветов ETC1.
 * Нет полного допустимого представления/неизвестный формат — UNSUPPORTED,
 * неверные длины/размеры — INVALID_ARGUMENT. out неизменен при отказе.
 * Без выделения, I/O и устройства. */
FVM_API FVM_Result fvm_graphics_atf_probe(const void *data, size_t available_bytes,
    FVM_GraphicsAtfInfo *out);


/* EN: Decode legacy ATF prefix into a live same-device RGBA8 texture with
 * identical base dimensions and faces, and at least the encoded mip count.
 * Logical DXT1/5 requires matching ATF tag. ETC1 invalid differential
 * endpoint returns INVALID_ARGUMENT without publishing any pixels.
 * Untouched mip tails are preserved, requiring provider read for partial
 * chains. max_scratch_bytes bounds a single temporary full texture copy
 * (fixed stack, input and retained storage excluded). One failure-atomic
 * provider upload publishes all subresources, marks a live multisample scope
 * dirty only on success. No GPU compression or streaming. Owner-thread only;
 * immutable input valid during call. No ownership transfer.
 * RU: Декодировать старый ATF в живую RGBA8 своего устройства с совпадающими
 * размерами и гранями, не меньшим числом mip. Логический DXT1/5 требует
 * соответствующий тег ATF. Неверный дифференциальный цвет ETC1 —
 * INVALID_ARGUMENT без публикации пикселей. Хвост цепочки сохраняется,
 * для неполной цепочки нужно чтение провайдера. max_scratch_bytes ограничивает
 * одну полную временную копию (без стека, входа и удерживаемого хранилища).
 * Одна атомарная загрузка публикует все подресурсы и помечает активную
 * многовыборочную цель dirty только при успехе. Без GPU-сжатия и стриминга.
 * Только поток владельца; вход неизменен на время вызова, владение прежнее. */
FVM_API FVM_Result fvm_graphics_texture_upload_atf(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, const void *data, size_t available_bytes,
    size_t max_scratch_bytes);

#ifdef __cplusplus
}
#endif
#endif
