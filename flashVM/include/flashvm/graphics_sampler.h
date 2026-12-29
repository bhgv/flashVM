/* Copyright (c) 2026 bhgv
 * EN: Portable normalized RGBA8 reference sampling, independent of GPU ABI.
 * RU: Переносимая нормированная выборка RGBA8 независимо от ABI GPU.
 */
#ifndef FLASHVM_GRAPHICS_SAMPLER_H
#define FLASHVM_GRAPHICS_SAMPLER_H
#include "graphics_texture.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_GRAPHICS_TEXTURE_SLOTS 8U /* AGAL1 fs bank / Банк fs AGAL1. */
#define FVM_GRAPHICS_SAMPLE_COMPONENTS 4U /* RGBA lanes / Компоненты RGBA. */


/* EN: Normalize each texture coordinate separately.
 * RU: Нормировать каждую координату текстуры отдельно. */
typedef enum FVM_GraphicsTextureAddress
{
    FVM_GRAPHICS_TEXTURE_CLAMP = 0, /* Clamp to edge / Ограничить край. */
    FVM_GRAPHICS_TEXTURE_REPEAT = 1 /* Repeat with period one / Повторять. */
} FVM_GraphicsTextureAddress;


/* EN: Texel interpolation within a mip face.
 * RU: Интерполяция текселей внутри грани уровня mip. */
typedef enum FVM_GraphicsTextureFilter
{
    FVM_GRAPHICS_TEXTURE_NEAREST = 0, /* One texel / Один тексель. */
    FVM_GRAPHICS_TEXTURE_LINEAR = 1 /* Bilinear four texels / Билинейная. */
} FVM_GraphicsTextureFilter;


/* EN: Select level from explicit finite LOD; not implicit derivatives.
 * RU: Выбор уровня по явному конечному LOD, без производных. */
typedef enum FVM_GraphicsMipFilter
{
    FVM_GRAPHICS_MIP_NONE = 0, /* Level zero / Нулевой уровень. */
    FVM_GRAPHICS_MIP_NEAREST = 1, /* Round clamped LOD / Ближайший уровень. */
    FVM_GRAPHICS_MIP_LINEAR = 2 /* Blend adjacent levels / Между уровнями. */
} FVM_GraphicsMipFilter;


/* EN: Face order used by direction projection and texture sample_face.
 * RU: Порядок граней проекции направления и sample_face. */
typedef enum FVM_GraphicsCubeFace
{
    FVM_GRAPHICS_CUBE_POSITIVE_X = 0, /* +X. */
    FVM_GRAPHICS_CUBE_NEGATIVE_X = 1, /* -X. */
    FVM_GRAPHICS_CUBE_POSITIVE_Y = 2, /* +Y. */
    FVM_GRAPHICS_CUBE_NEGATIVE_Y = 3, /* -Y. */
    FVM_GRAPHICS_CUBE_POSITIVE_Z = 4, /* +Z. */
    FVM_GRAPHICS_CUBE_NEGATIVE_Z = 5 /* -Z. */
} FVM_GraphicsCubeFace;


/* EN: Copied scalar sampling modes, not a graphics provider table.
 * RU: Копируемые режимы выборки, не таблица провайдера. */
typedef struct FVM_GraphicsSamplerState
{
    size_t struct_size; /* Exact sizeof / Точный размер. */
    FVM_GraphicsTextureAddress address_u; /* Horizontal / Горизонталь. */
    FVM_GraphicsTextureAddress address_v; /* Vertical / Вертикаль. */
    FVM_GraphicsTextureFilter filter; /* In-level / Внутри уровня. */
    FVM_GraphicsMipFilter mip; /* Explicit LOD / Явный LOD. */
} FVM_GraphicsSamplerState;


/* EN: Initialize clamp/clamp, nearest texel, level zero; out non-null.
 * RU: Инициализировать clamp/clamp, ближайший тексель, уровень ноль. */
FVM_API FVM_Result fvm_graphics_sampler_init(FVM_GraphicsSamplerState *out);


/* EN: Sample one zero-based face of a live texture at finite normalized u,v
 * (top-left origin), explicit finite lod and validated state. Output four
 * floats RGBA in [0,1] for byte textures, finite unclamped values for RGBA16F.
 * No transfer function or premultiplication. No surface
 * required; provider must support geometry buffer reads. Up to eight 4-byte or 8-byte
 * reads, no allocation; output unchanged on error. Owner thread only.
 * RU: Выбрать из живой текстуры грань от нуля по конечным u,v (начало сверху
 * слева), явному конечному lod и проверенному состоянию. Четыре float RGBA
 * в [0,1] для байтовых текстур, конечные без clamp для RGBA16F.
 * Без преобразования цвета или premultiply. Без поверхности, нужно
 * чтение буферов провайдера. До восьми чтений по 4 или 8 байт, без выделения,
 * при отказе out неизменен. Только поток владельца. */
FVM_API FVM_Result fvm_graphics_texture_sample_face(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, double u, double v, double lod,
    const FVM_GraphicsSamplerState *sampler, float out[FVM_GRAPHICS_SAMPLE_COMPONENTS]);


/* EN: Sample a square six-face cube using a finite nonzero direction.
 * Face order +X,-X,+Y,-Y,+Z,-Z, ties prefer X then Y then Z; clamp per
 * face, no seamless border sampling. Both address selectors must be CLAMP.
 * Same LOD, output and ownership rules as sample_face.
 * RU: Выбрать из квадратного куба с шестью гранями по конечному ненулевому
 * направлению. Порядок +X,-X,+Y,-Y,+Z,-Z; при равенстве X, затем Y, затем Z.
 * Обе координаты CLAMP, без шва между гранями. Остальные правила как sample_face. */
FVM_API FVM_Result fvm_graphics_texture_sample_cube(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, double x, double y, double z, double lod,
    const FVM_GraphicsSamplerState *sampler, float out[FVM_GRAPHICS_SAMPLE_COMPONENTS]);

/* EN: Bind a live same-device 2D/cube texture to a slot 0..7; zero handle
 * unbinds. Weak native token; no retain, allocation or read. Invalid input
 * leaves prior binding; device loss and texture disposal clear binding.
 * RU: Привязать живую текстуру своего устройства к слоту 0..7; нулевой
 * токен снимает привязку. Слабый токен; без удержания, выделения и чтения.
 * При ошибке прежняя привязка сохранена; потеря/удаление очищает её. */
FVM_API FVM_Result fvm_graphics_texture_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture);


/* EN: Copy live slot token or NOT_FOUND. Owner thread, out unchanged on error.
 * RU: Копировать живой токен слота либо NOT_FOUND. Поток владельца, при ошибке out неизменен. */
FVM_API FVM_Result fvm_graphics_texture_get_bound(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle *out);

#ifdef __cplusplus
}
#endif
#endif
