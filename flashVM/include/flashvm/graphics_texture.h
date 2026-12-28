/* Copyright (c) 2026 bhgv
 * EN: Bounded packed RGBA8 texture staging storage; not a GPU texture ABI.
 * RU: Ограниченное RGBA8-хранилище текстур; не ABI GPU-текстур.
 */
#ifndef FLASHVM_GRAPHICS_TEXTURE_H
#define FLASHVM_GRAPHICS_TEXTURE_H
#include "graphics_device.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_GRAPHICS_AGAL_SAMPLERS 8U /* AGAL1 fragment slots / Слоты фрагмента AGAL1. */
#define FVM_GRAPHICS_TEXTURE_MAX_DIM 2048U /* Base profile side limit / Предел стороны. */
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


/* EN: One packed RGBA8 subresource; offset is relative to the whole payload.
 * RU: Плотный подресурс RGBA8; смещение от начала всех данных. */
typedef struct FVM_GraphicsTextureLevel
{
    size_t struct_size;      /* Exact sizeof / Точный размер. */
    unsigned int width;     /* Mip width in pixels / Ширина уровня. */
    unsigned int height;    /* Mip height in pixels / Высота уровня. */
    size_t offset;          /* Byte offset / Байтовое смещение. */
    size_t bytes;           /* Packed RGBA8 byte count / Число байтов RGBA8. */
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
 * Invalid input never reaches provider. Not a shader-sampleable GPU texture.
 * RU: Скопировать полный уровень грани из плотных RGBA-байтов, ровно
 * width*height*4; face/level от нуля. Без padding, изменения endian или
 * частичного обновления. Источник заимствован на синхронный вызов.
 * Некорректный вход не достигает провайдера. Не GPU-текстура для шейдера. */
FVM_API FVM_Result fvm_graphics_texture_upload(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int level, const void *rgba, size_t bytes);


/* EN: Release live texture staging storage and expire its token; wrong type,
 * foreign, lost or expired token is invalid. Owner only, synchronous.
 * RU: Освободить живое хранилище текстуры и погасить токен; чужой,
 * потерянный, просроченный или неверного типа токен недопустим. */
FVM_API FVM_Result fvm_graphics_texture_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);

/* EN: Bind a same-device live Texture/CubeTexture token to fs[0..7].
 * A zero owner and token unbinds. Slots are weak, cleared by disposal/loss.
 * Invalid or lost-device input leaves the previous slot intact. Owner thread
 * only; no allocation or provider calls, no implicit sampling.
 * RU: Привязать живую Texture/CubeTexture своего устройства к fs[0..7].
 * Нулевые owner и token отвязывают. Слабые слоты очищаются при dispose/loss.
 * Ошибка входа или потеря устройства не меняют прежний слот. Только поток
 * владельца; без выделения, callback и неявной выборки. */
FVM_API FVM_Result fvm_graphics_texture_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture);


/* EN: Copy the borrowed live token in fs[0..7] to caller-owned out. Return
 * FVM_NOT_FOUND for an empty slot; no output change on error. Owner only.
 * RU: Скопировать заимствованный живой токен fs[0..7] в out вызывающего.
 * Пустой слот: FVM_NOT_FOUND; при отказе out неизменен. Только владелец. */
FVM_API FVM_Result fvm_graphics_texture_get_binding(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle *out);


/* EN: Compute the exact storage layout without a device or allocation.
 * Dimension/face/level rules match create; caller supplies exact struct_size.
 * On error out remains unchanged. Safe independent of device/thread.
 * RU: Вычислить точную разметку без устройства и выделений.
 * Правила размеров, граней и уровней совпадают с create; точный struct_size.
 * При ошибке out неизменен. Не зависит от устройства и потока. */
FVM_API FVM_Result fvm_graphics_texture_layout(unsigned int width, unsigned int height,
    unsigned int faces, unsigned int levels, FVM_GraphicsTextureInfo *out);


#ifdef __cplusplus
}
#endif
#endif
