/* Copyright (c) 2026 bhgv
 * EN: Packed RGBA8 texture storage, mip and cube-face snapshots over the device ABI.
 * RU: Плотное хранилище текстур RGBA8, mip и граней куба поверх ABI устройства.
 */
#ifndef FLASHVM_GRAPHICS_TEXTURE_H
#define FLASHVM_GRAPHICS_TEXTURE_H
#include "graphics_device.h"

#ifdef __cplusplus
extern "C"
{
#endif


#define FVM_GRAPHICS_TEXTURE_PIXEL_BYTES 4U /* Packed RGBA8 / Плотный RGBA8. */
#define FVM_GRAPHICS_TEXTURE_CUBE_FACES 6U /* Cube sides / Грани куба. */


/* EN: Closed storage topology, independent of any GPU API.
 * RU: Замкнутая топология хранилища без зависимости от GPU API. */
typedef enum FVM_GraphicsTextureKind
{
    FVM_GRAPHICS_TEXTURE_2D = 1,   /* One face / Одна грань. */
    FVM_GRAPHICS_TEXTURE_CUBE = 2  /* Six equal square faces / Шесть квадратных граней. */
} FVM_GraphicsTextureKind;


/* EN: Immutable texture metadata; face-major packed mip chains.
 * RU: Неизменяемые метаданные текстуры; плотная цепочка mip на грань. */
typedef struct FVM_GraphicsTextureInfo
{
    size_t struct_size;           /* Exact sizeof / Точный размер. */
    FVM_GraphicsTextureKind kind; /* Topology / Топология. */
    unsigned int width;           /* Base width in pixels / Ширина уровня 0. */
    unsigned int height;          /* Base height in pixels / Высота уровня 0. */
    unsigned int levels;          /* Allocated levels including 0 / Число уровней. */
    unsigned int faces;           /* 1 or 6 / 1 или 6. */
    size_t bytes;                 /* All packed levels and faces / Полный объём. */
} FVM_GraphicsTextureInfo;


/* EN: Immutable byte geometry of one face and mip; no native pointer.
 * RU: Неизменяемая байтовая разметка грани/уровня без нативного указателя. */
typedef struct FVM_GraphicsTextureLevel
{
    size_t struct_size;          /* Exact sizeof / Точный размер. */
    unsigned int width;          /* Level width in pixels / Ширина уровня. */
    unsigned int height;         /* Level height in pixels / Высота уровня. */
    size_t offset;               /* Byte offset inside token / Смещение в токене. */
    size_t row_bytes;            /* Packed bytes per row / Плотная строка. */
    size_t bytes;                /* Packed level length / Объём уровня. */
} FVM_GraphicsTextureLevel;


/* EN: Allocate zero-filled packed RGBA8 storage for 1..full mip chain.
 * width/height positive and <= device max; cube requires square dimensions.
 * Each next side is max(1, floor(side/2)); no automatic generation.
 * Owner thread only; old state and out unchanged on failure.
 * RU: Выделить нулевой плотный RGBA8 для 1..полной mip-цепочки.
 * Размеры положительны и <= максимума устройства; куб требует квадрат.
 * Следующая сторона max(1, floor(side/2)); автогенерации нет.
 * Только поток владельца; при отказе прежние данные и out неизменны. */
FVM_API FVM_Result fvm_graphics_texture_create(FVM_GraphicsDevice *device,
    FVM_GraphicsTextureKind kind, unsigned int width, unsigned int height,
    unsigned int levels, FVM_GraphicsHandle *out);


/* EN: Copy metadata for a live same-device texture. out exact struct_size;
 * error leaves fields unchanged. No provider callback.
 * RU: Скопировать метаданные живой своей текстуры. Точный struct_size;
 * при ошибке поля неизменны. Без callback провайдера. */
FVM_API FVM_Result fvm_graphics_texture_info(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsTextureInfo *out);


/* EN: Copy packed dimensions and offset of face (0..faces-1), mip (0..levels-1).
 * Exact out size; unchanged on failure. No provider callback.
 * RU: Скопировать плотные размеры и смещение грани и mip; индекс с нуля.
 * Точный размер out; при отказе неизменен. Без callback провайдера. */
FVM_API FVM_Result fvm_graphics_texture_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int mip,
    FVM_GraphicsTextureLevel *out);


/* EN: Replace exactly one level from top-first straight-alpha RGBA8 rows.
 * stride >= packed row bytes; bytes must equal (height-1)*stride+row_bytes.
 * Copy synchronously, ignore intermediate row padding, one provider upload.
 * Reject foreign/lost tokens and malformed layout before any write.
 * RU: Заменить один уровень строками RGBA8 с прямой альфой сверху вниз.
 * stride >= плотной строки; bytes = (height-1)*stride+row_bytes.
 * Синхронно копировать, пропуская padding; один callback загрузки.
 * Чужие/потерянные токены и неверная разметка отвергаются до записи. */
FVM_API FVM_Result fvm_graphics_texture_upload_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int mip,
    const void *pixels, size_t stride, size_t bytes);


/* EN: Retire a live same-device texture and its entire chain. Reject other kinds;
 * token never reused on this device. Owner thread only.
 * RU: Удалить живую свою текстуру и всю цепочку. Другие виды отвергаются;
 * токен в этом устройстве не переиспользуется. Только поток владельца. */
FVM_API FVM_Result fvm_graphics_texture_dispose(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle);

#ifdef __cplusplus
}
#endif
#endif
