/* Copyright (c) 2026 bhgv
 * EN: Bounded packed texture staging storage; not a GPU texture ABI.
 * RU: Ограниченное плотное хранилище текстур; не ABI GPU-текстур.
 */
#ifndef FLASHVM_GRAPHICS_TEXTURE_H
#define FLASHVM_GRAPHICS_TEXTURE_H
#include "graphics_device.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_GRAPHICS_TEXTURE_MAX_DIM 2048U /* Base profile side limit / Предел стороны. */
#define FVM_GRAPHICS_TEXTURE_EXTENDED_MAX_DIM 4096U /* Explicit extended / Расширенный предел. */
#define FVM_GRAPHICS_TEXTURE_2D 1U /* One face / Одна грань. */
#define FVM_GRAPHICS_TEXTURE_CUBE 6U /* Six faces / Шесть граней. */


/* EN: Immutable packed layout: face-major then mip-major, no padding.
 * RU: Неизменяемая плотная разметка: по граням, затем mip, без padding. */
typedef struct FVM_GraphicsTextureInfo
{
    size_t struct_size;       /* Exact sizeof / Точный размер. */
    unsigned int width;      /* Base width in pixels / Ширина. */
    unsigned int height;     /* Base height in pixels / Высота. */
    unsigned int faces;      /* One or six / 1 или 6. */
    unsigned int levels;     /* Actual level count including base / Число уровней. */
    size_t face_bytes;       /* All levels of one face / Все уровни грани. */
    size_t bytes;            /* All faces / Все грани. */
} FVM_GraphicsTextureInfo;


/* EN: One packed subresource; offset is relative to the whole payload.
 * RU: Плотный подресурс; смещение от начала всех данных. */
typedef struct FVM_GraphicsTextureLevel
{
    size_t struct_size;      /* Exact sizeof / Точный размер. */
    unsigned int width;     /* Mip width in pixels / Ширина уровня. */
    unsigned int height;    /* Mip height in pixels / Высота уровня. */
    size_t offset;          /* Byte offset / Байтовое смещение. */
    size_t bytes;           /* Packed format byte count / Число байтов формата. */
} FVM_GraphicsTextureLevel;


/* EN: Allocate one zero-filled staging resource in the existing device budget.
 * width/height positive powers of two <=2048; faces=1 or 6 (cube square);
 * levels=0 requests a full chain, otherwise 1..full-chain. out unchanged on
 * failure; owner only, no guest handle/pointer, synchronous provider call.
 * RU: Выделить обнулённый staging-ресурс в существующем бюджете устройства.
 * width/height: степени двойки 1..2048; faces=1 или 6 (квадратные грани);
 * levels=0 — полная цепочка, иначе 1..её длина. out неизменен при отказе;
 * только владелец, без гостевого указателя, синхронный callback. */
FVM_API FVM_Result fvm_graphics_texture_create(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int faces, unsigned int levels,
    FVM_GraphicsHandle *out);


/* EN: Logical texture encoding; DXT stores expanded RGBA8, RGBA16F stays half.
 * RU: Логическая кодировка; DXT развёрнут в RGBA8, RGBA16F хранит half. */
typedef enum FVM_GraphicsTextureEncoding
{
    FVM_GRAPHICS_TEXTURE_RGBA = 0, /* Ordinary writable RGBA8 / Обычная RGBA8. */
    FVM_GRAPHICS_TEXTURE_DXT1 = 1, /* ATF BC1 RGB semantic / Семантика BC1 RGB. */
    FVM_GRAPHICS_TEXTURE_DXT5 = 2, /* ATF BC3 RGBA semantic / Семантика BC3 RGBA. */
    FVM_GRAPHICS_TEXTURE_RGBA16F = 3 /* Native storage only, not AGAL wire code / Хранилище, не код AGAL. */
} FVM_GraphicsTextureEncoding;


/* EN: Same layout/ownership as create; encoding immutable per token.
 * DXT1/5 storage is expanded RGBA8, upload via matching ATF only, not a
 * render target. RGBA16F requires the built-in nonconstrained CPU device;
 * use graphics_texture_half.h for exact uploads/reads. Owner thread; unchanged out on failure.
 * RU: Разметка/владение как create; кодировка неизменна на токене.
 * DXT1/5 хранится развёрнутым RGBA8, загружается совпадающим ATF, не цель
 * отрисовки. RGBA16F — только встроенный CPU без constrained; загрузка/чтение
 * через graphics_texture_half.h. Поток владельца; out неизменен при отказе. */
FVM_API FVM_Result fvm_graphics_texture_create_encoded(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int faces, unsigned int levels,
    FVM_GraphicsTextureEncoding encoding, FVM_GraphicsHandle *out);


/* EN: Explicit extended RGBA8 2D layout, up to 4096 per side. POT texture
 * supports full mip chain (levels=0); rectangle requires levels=1 and may
 * be NPOT. Does not extend cube or compressed ATF limits. Unchanged out on error.
 * RU: Явная расширенная разметка RGBA8 до 4096 на сторону; POT с mip-цепочкой
 * (levels=0), прямоугольная NPOT при levels=1. Не расширяет cube/ATF.
 * При ошибке out неизменен. */
FVM_API FVM_Result fvm_graphics_texture_layout_extended(unsigned int width,
    unsigned int height, unsigned int levels, int rectangle, FVM_GraphicsTextureInfo *out);


/* EN: Allocate the explicit extended layout within the existing device budget.
 * Not available on constrained devices. Same ownership as texture_create.
 * RU: Выделить расширенную разметку в бюджете устройства. Не поддерживается
 * для constrained. Владение как у texture_create. */
FVM_API FVM_Result fvm_graphics_texture_create_extended(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int levels, int rectangle,
    FVM_GraphicsHandle *out);


/* EN: Query immutable logical encoding of a live texture; no callbacks.
 * RU: Узнать неизменную кодировку живой текстуры без callback. */
FVM_API FVM_Result fvm_graphics_texture_encoding(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsTextureEncoding *out);


/* EN: Copy immutable texture layout for a live same-device texture token.
 * Caller initializes exact struct_size. No allocation, out unchanged on error.
 * RU: Скопировать разметку живой текстуры своего устройства. Точный
 * struct_size; без выделения, out неизменен при ошибке. */
FVM_API FVM_Result fvm_graphics_texture_info(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsTextureInfo *out);


/* EN: Copy one subresource layout, face and level zero-based. Output must
 * have exact struct_size; unchanged on failure. No provider callback.
 * RU: Скопировать разметку подресурса, face и level от нуля. Точный
 * struct_size, out неизменен при отказе. Без callback провайдера. */
FVM_API FVM_Result fvm_graphics_texture_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int level, FVM_GraphicsTextureLevel *out);


/* EN: Copy an entire mip face from tightly packed RGBA bytes, with exactly
 * width*height*4 bytes; face/level are zero-based. No row padding, endian
 * conversion or partial updates. Source borrowed only during synchronous call.
 * Logical DXT1/5 requires ATF; RGBA16F uses its dedicated upload.
 * Invalid input never reaches provider. Not a shader-sampleable GPU texture.
 * RU: Скопировать полный уровень грани из плотных RGBA-байтов, ровно
 * width*height*4; face/level от нуля. Без padding, изменения endian или
 * частичного обновления. Источник заимствован на синхронный вызов.
 * DXT1/5 требует ATF; RGBA16F — отдельная загрузка.
 * Некорректный вход не достигает провайдера. Не GPU-текстура для шейдера. */
FVM_API FVM_Result fvm_graphics_texture_upload(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int level, const void *rgba, size_t bytes);


/* EN: Copy one exact packed RGBA8 face/mip to caller storage. No allocation.
 * RGBA16F requires its dedicated read. Requires optional provider read; wrong range/length/token invalid, absent
 * callback unsupported. On any failure output remains unchanged.
 * RU: Копировать точную грань/mip RGBA8 в память вызывающего. Без выделения.
 * RGBA16F требует отдельное чтение. Нужно чтение провайдера; неверный диапазон/объём/токен — отказ, без чтения
 * unsupported. При отказе выход неизменен. */
FVM_API FVM_Result fvm_graphics_texture_read(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int level, void *rgba, size_t bytes);


/* EN: Release live texture staging storage and expire its token; wrong type,
 * foreign, lost or expired token is invalid. Owner only, synchronous.
 * RU: Освободить живое хранилище текстуры и погасить токен; чужой,
 * потерянный, просроченный или неверного типа токен недопустим. */
FVM_API FVM_Result fvm_graphics_texture_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);

/* EN: Compute the exact storage layout without a device or allocation.
 * Dimension/face/level rules match create; caller supplies exact struct_size.
 * On error out remains unchanged. Safe independent of device/thread.
 * RU: Вычислить точную разметку без устройства и выделений.
 * Правила размеров, граней и уровней совпадают с create; точный struct_size.
 * При ошибке out неизменен. Не зависит от устройства и потока. */
FVM_API FVM_Result fvm_graphics_texture_layout(unsigned int width, unsigned int height,
    unsigned int faces, unsigned int levels, FVM_GraphicsTextureInfo *out);


/* EN: Rectangle: one uncompressed NPOT level, both sides 1..2048.
 * Layout validates offline; allocation is owner-only and not constrained.
 * Out stays unchanged on any failure. No streaming, repeat or mip filter.
 * RU: Прямоугольник: один несжатый NPOT-уровень, стороны 1..2048.
 * Разметка автономна; выделяет владелец, не constrained.
 * Out неизменен при отказе. Без streaming, repeat и mip-фильтра. */
FVM_API FVM_Result fvm_graphics_texture_layout_rectangle(unsigned int width,
    unsigned int height, FVM_GraphicsTextureInfo *out);
FVM_API FVM_Result fvm_graphics_texture_create_rectangle(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, FVM_GraphicsHandle *out);

/* EN: Query rectangle identity, including power-of-two rectangles.
 * RU: Узнать признак прямоугольной текстуры, в том числе степени двойки. */
FVM_API FVM_Result fvm_graphics_texture_is_rectangle(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, int *out);

#ifdef __cplusplus
}
#endif
#endif
