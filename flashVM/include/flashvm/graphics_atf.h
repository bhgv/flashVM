/* Copyright (c) 2026 bhgv
 * EN: Bounded raw Adobe Texture Format raw block admission and upload.
 * RU: Ограниченный импорт Adobe Texture Format с raw-блоками.
 */
#ifndef FLASHVM_GRAPHICS_ATF_H
#define FLASHVM_GRAPHICS_ATF_H
#include "graphics_texture.h"
#ifdef __cplusplus
extern "C" {
#endif

#define FVM_GRAPHICS_ATF_VERSION_MARKER 255U /* ATF byte 6, extended header / Маркер нового ATF. */
#define FVM_GRAPHICS_ATF_MAX_LEVELS 12U /* Baseline mip limit / Предел mip. */


/* EN: Accepted raw wire formats, decoded to straight RGBA8.
 * RU: Допустимые raw-форматы, декодируются в прямой RGBA8. */
typedef enum FVM_GraphicsAtfFormat
{
    FVM_GRAPHICS_ATF_RAW_DXT1 = 3, /* Opaque raw ATF (DXT1/ETC1/PVRTC1/ETC2) / Непрозрачный raw ATF. */
    FVM_GRAPHICS_ATF_RAW_DXT5 = 5  /* Straight-alpha BC3, dual ETC1, PVRTC1 or ETC2/EAC / Прямая альфа BC3 или двойной ETC1. */
} FVM_GraphicsAtfFormat;


/* EN: Copy-only description of one validated ATF prefix.
 * RU: Копируемое описание одного проверенного префикса ATF. */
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
 * Consume just its declared prefix; trailing bytes outside it are
 * permitted. Legacy and v2/v3 2D with validated empty mip tails. Validate
 * all platform lengths, including v3 ETC2. Extended cubes excluded. Prefer complete DXT;
 * tag 3 admits opaque ETC1, tag 5 admits dual ETC1 planes (RGB then red as
 * alpha). If neither complete, accept full PVRTC1 4bpp, otherwise full v3 ETC2/EAC. No mixed platform mips. Probe validates framing, not
 * ETC1 endpoint bits.
 * No complete admitted representation or unknown format: UNSUPPORTED;
 * malformed lengths/dimensions: INVALID_ARGUMENT. Out unchanged on failure.
 * No allocation, I/O, device or mutable global state.
 * RU: Проверить стабильный диапазон доступных байтов с начала ATF.
 * Проверяется только объявленный префикс; байты снаружи допустимы.
 * Старый ATF и v2/v3 2D с проверенным пустым хвостом mip. Проверяются
 * длины всех вариантов, включая ETC2 v3. Новые кубы исключены. Приоритет полному DXT; непрозрачный
 * формат 3 допускает полный ETC1, тег 5 — две плоскости ETC1 (RGB, затем
 * красный как альфа). При отсутствии обоих полных вариантов — PVRTC1 4bpp, затем ETC2/EAC v3. Без смешивания mip. Probe проверяет
 * разметку, а не биты цветов ETC1.
 * Нет полного допустимого представления/неизвестный формат — UNSUPPORTED,
 * неверные длины/размеры — INVALID_ARGUMENT. out неизменен при отказе.
 * Без выделения, I/O и устройства. */
FVM_API FVM_Result fvm_graphics_atf_probe(const void *data, size_t available_bytes,
    FVM_GraphicsAtfInfo *out);


/* EN: Decode raw ATF prefix into a live same-device RGBA8 texture with
 * identical base dimensions and faces, and at least the encoded mip count.
 * Logical DXT1/5 requires matching ATF tag. ETC1 invalid differential
 * endpoint returns INVALID_ARGUMENT without publishing any pixels.
 * Untouched mip tails are preserved, requiring provider read for partial
 * chains. max_scratch_bytes bounds a single temporary full texture copy
 * (fixed stack, input and retained storage excluded). One failure-atomic
 * provider upload publishes all subresources, marks a live multisample scope
 * dirty only on success. No GPU compression or streaming. Owner-thread only;
 * immutable input valid during call. No ownership transfer.
 * RU: Декодировать raw ATF в живую RGBA8 своего устройства с совпадающими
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


/* EN: Immutable owned decoded ATF image, independent of any VM or device.
 * RU: Неизменяемое собственное изображение ATF без связи с VM/устройством. */
typedef struct FVM_GraphicsAtfImage FVM_GraphicsAtfImage;


/* EN: Decode the validated ATF prefix into a new owned image. data is
 * stable for available_bytes during this call only; max_rgba_bytes limits
 * the exact decoded prefix (fixed descriptor, stack and allocator excluded).
 * On any failure *out is unchanged. No I/O/provider/guest reference; may run
 * on a worker thread. Release with fvm_graphics_atf_image_destroy.
 * RU: Декодировать проверенный ATF-префикс в собственное изображение.
 * data стабилен на available_bytes только до возврата; max_rgba_bytes
 * ограничивает точные байты RGBA (без дескриптора, стека и аллокатора).
 * При отказе *out неизменен. Без I/O/провайдера/ссылки гостя; допускается
 * рабочий поток. Освободить через fvm_graphics_atf_image_destroy. */
FVM_API FVM_Result fvm_graphics_atf_image_decode(const void *data, size_t available_bytes,
    size_t max_rgba_bytes, FVM_GraphicsAtfImage **out);


/* EN: Copy metadata from a live immutable image into out (exact struct_size).
 * Does not expose pixels or transfer ownership. Safe concurrent reads if
 * destruction is excluded by caller synchronization.
 * RU: Скопировать метаданные живого изображения в out (точный struct_size).
 * Пиксели не выдаются, владение не передаётся. Параллельное чтение допустимо
 * при исключении удаления синхронизацией вызывающего. */
FVM_API FVM_Result fvm_graphics_atf_image_info(const FVM_GraphicsAtfImage *image,
    FVM_GraphicsAtfInfo *out);


/* EN: Release owned image or NULL; no device needed. Caller excludes readers.
 * RU: Освободить собственное изображение или NULL без устройства.
 * Вызывающий исключает параллельных читателей. */
FVM_API void fvm_graphics_atf_image_destroy(FVM_GraphicsAtfImage *image);


/* EN: Publish a borrowed immutable decoded image to a live matching texture.
 * Owner thread only. When all mips match, upload directly with zero scratch;
 * otherwise max_scratch_bytes bounds one full destination copy, preserving
 * the current tail (not the tail at decode time). One atomic provider write.
 * Does not consume image, retain a device pointer or create a token.
 * RU: Опубликовать заимствованное неизменяемое изображение в живую
 * совпадающую текстуру. Только поток владельца; при полном совпадении mip
 * нет scratch, иначе max_scratch_bytes ограничивает полную копию цели,
 * с текущим хвостом (не на момент декодирования). Одна атомарная запись.
 * Изображение не потребляется, указатель устройства не удерживается,
 * новый токен не создаётся. */
FVM_API FVM_Result fvm_graphics_texture_upload_atf_image(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, const FVM_GraphicsAtfImage *image, size_t max_scratch_bytes);


/* EN: Publish an independently decoded image at the zero-based destination
 * first_level. Image dimensions must equal that mip; all faces, encoding
 * and remaining level count must match. Untouched head/tail mips of every
 * face keep their bytes at publication time. A partial range requires
 * provider read and one full destination scratch copy; full coverage
 * requires no read or scratch. One atomic write, owner thread only; no
 * image ownership transfer. Invalid range/token: INVALID_ARGUMENT.
 * RU: Опубликовать независимо декодированное изображение с уровня
 * first_level (с нуля). Размеры изображения равны этому mip; совпадают
 * грани, кодировка, достаточно оставшихся уровней. Начало/хвост каждой
 * грани сохраняются на момент публикации. Частичный диапазон требует
 * чтения провайдера и полной scratch-копии, полный — без чтения/scratch.
 * Одна атомарная запись, только владелец, без передачи владения.
 * Неверный диапазон/токен: INVALID_ARGUMENT. */
FVM_API FVM_Result fvm_graphics_texture_upload_atf_image_at(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int first_level,
    const FVM_GraphicsAtfImage *image, size_t max_scratch_bytes);

#ifdef __cplusplus
}
#endif
#endif
