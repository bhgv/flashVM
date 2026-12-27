/* Copyright (c) 2026 bhgv
 * EN: Context-owned custom cursor snapshots, independent of the window SDK.
 * RU: Снимки пользовательских курсоров контекста, независимые от оконного SDK.
 */
#ifndef FLASHVM_CURSOR_IMAGE_H
#define FLASHVM_CURSOR_IMAGE_H
#include "mouse.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_CURSOR_IMAGE_MAX_EXTENT 32U
#define FVM_CURSOR_IMAGE_MAX_FRAMES 64U
#define FVM_CURSOR_IMAGE_MAX_NAMES 64U
#define FVM_CURSOR_IMAGE_NAME_BYTES 255U
#define FVM_CURSOR_IMAGE_BUDGET (8UL * 1024UL * 1024UL)

/* EN: One or more tightly packed straight RGBA8 frames, row-major, top-left.
 * The input buffer is borrowed only during registration and is always copied.
 * A zero frame rate requests a static first frame. Hotspot uses image pixels.
 * RU: Плотные кадры прямого RGBA8, по строкам сверху слева. Буфер заимствуется
 * лишь на время регистрации и копируется. Нулевая частота — первый кадр.
 * Горячая точка задаётся в пикселях изображения. */
typedef struct FVM_CursorImage
{
    size_t struct_size;
    unsigned int width, height;
    unsigned int frame_count;
    unsigned int hotspot_x, hotspot_y;
    double frame_rate;
    const unsigned char *rgba;
    size_t rgba_size;
} FVM_CursorImage;


/* EN: Active image metadata; revision identifies its immutable pixel snapshot.
 * RU: Метаданные активного изображения; revision обозначает его неизменяемый снимок. */
typedef struct FVM_CursorImageInfo
{
    size_t struct_size;
    unsigned int width, height;
    unsigned int frame_count;
    unsigned int hotspot_x, hotspot_y;
    double frame_rate;
    size_t frame_bytes;
    unsigned long revision;
} FVM_CursorImageInfo;


/* EN: Owner-thread calls. A counted nonempty UTF-8/WTF-8 name must not be a
 * standard shape. UTF-16-equivalent names match. Replace atomically, retaining
 * selection; every successful registration gets a new owner-local revision.
 * Invalid data or allocation failure preserves the previous registry and image.
 * RU: Вызовы потока владельца. Непустое счётное имя UTF-8/WTF-8 не должно быть
 * стандартной формой. Эквивалентные UTF-16 имена совпадают. Атомарная замена
 * сохраняет выбор; каждой успешной регистрации соответствует новый revision.
 * Некорректные данные или нехватка памяти сохраняют прежний реестр и снимок. */
FVM_API FVM_Result fvm_input_register_cursor(FVM_Context *, const char *name, size_t name_bytes,
                                             const FVM_CursorImage *);


/* EN: Remove a registered name, selecting AUTO if it was active.
 * RU: Удалить имя; если оно было активным, выбрать AUTO. */
FVM_API FVM_Result fvm_input_unregister_cursor(FVM_Context *, const char *name, size_t name_bytes);


/* EN: Select a registered name, without changing visibility or host capability.
 * Use fvm_input_set_cursor_kind for standard shapes. Missing names return NOT_FOUND.
 * RU: Выбрать зарегистрированное имя без изменения видимости или capability.
 * Стандартные формы — через fvm_input_set_cursor_kind. Нет имени — NOT_FOUND. */
FVM_API FVM_Result fvm_input_select_cursor(FVM_Context *, const char *name, size_t name_bytes);


/* EN: Read the active standard or custom name. Query with NULL,0; count excludes
 * the trailing zero, and capacity must include it. Errors preserve output.
 * RU: Прочитать активное стандартное или собственное имя. Запрос NULL,0;
 * count без завершающего нуля, capacity с ним. Ошибка сохраняет выход. */
FVM_API FVM_Result fvm_input_get_cursor_name(FVM_Context *, char *out, size_t capacity, size_t *count);


/* EN: Query the active custom image, or NOT_FOUND for a standard shape.
 * A frame copy requires the current revision; a stale selection returns NOT_FOUND.
 * No pointer into VM storage is returned. Errors leave the output untouched.
 * RU: Запросить активный собственный растр, либо NOT_FOUND для стандартной формы.
 * Копия кадра требует текущего revision; устаревший выбор — NOT_FOUND.
 * Указатели внутрь VM не возвращаются. Ошибки сохраняют выход. */
FVM_API FVM_Result fvm_input_get_cursor_image(FVM_Context *, FVM_CursorImageInfo *);
FVM_API FVM_Result fvm_input_copy_cursor_frame(FVM_Context *, unsigned long revision,
                                               unsigned int frame, unsigned char *out, size_t capacity);


/* EN: Independent host declaration of custom native cursor presentation, initially false.
 * RU: Независимая декларация хостом показа нативных собственных курсоров; начально false. */
FVM_API FVM_Result fvm_input_set_cursor_native(FVM_Context *, int supported);
FVM_API FVM_Result fvm_input_get_cursor_native(FVM_Context *, int *supported);
#ifdef __cplusplus
}
#endif
#endif
