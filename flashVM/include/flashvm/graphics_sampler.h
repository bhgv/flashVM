/* Copyright (c) 2026 bhgv
 * EN: Explicit-level RGBA8 sampler for the common reference graphics path.
 * RU: Выборка RGBA8 с явным уровнем для общего эталонного пути графики.
 */
#ifndef FLASHVM_GRAPHICS_SAMPLER_H
#define FLASHVM_GRAPHICS_SAMPLER_H
#include "graphics_texture.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Spatial filters within one mip level, not implicit LOD selection.
 * RU: Пространственные фильтры одного mip, не неявный выбор LOD. */
typedef enum FVM_GraphicsTextureFilter
{
    FVM_GRAPHICS_TEXTURE_NEAREST = 0, /* Nearest texel / Ближайший тексель. */
    FVM_GRAPHICS_TEXTURE_LINEAR = 1   /* Four texels / Четыре текселя. */
} FVM_GraphicsTextureFilter;


/* EN: Independent normalized coordinate addressing on each axis.
 * RU: Независимая адресация нормированных координат каждой оси. */
typedef enum FVM_GraphicsTextureWrap
{
    FVM_GRAPHICS_TEXTURE_CLAMP = 0, /* Extend edge texels / Продлить края. */
    FVM_GRAPHICS_TEXTURE_REPEAT = 1 /* Unit-period repeat / Период 1. */
} FVM_GraphicsTextureWrap;


/* EN: Sample live RGBA8 storage at explicit zero-based face/mip. u,v finite,
 * normalized; (0,0) is top-left and texel centers are (i+0.5)/size.
 * Address each axis independently; nearest or bilinear within one level.
 * Write four straight normalized RGBA doubles to out_rgba (caller-owned).
 * No gamma conversion, cube direction mapping, mip blending or implicit LOD.
 * Owner thread only; no allocation or state change. Output unchanged on
 * invalid input, absent provider read extension or any provider failure.
 * RU: Выбрать RGBA8 живой текстуры с явной гранью/mip от нуля. u,v конечны,
 * нормированы; (0,0) — верхний левый угол, центр (i+0.5)/размер.
 * Независимая адресация осей; ближайший или билинейный внутри одного уровня.
 * Записать четыре прямых нормированных double RGBA в память вызывающего.
 * Без гаммы, отображения направления cube, смешивания mip и неявного LOD.
 * Только поток владельца; без выделения и изменения состояния. При неверном
 * входе, отсутствии чтения или ошибке провайдера выход неизменен. */
FVM_API FVM_Result fvm_graphics_texture_sample(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    double u, double v, FVM_GraphicsTextureWrap wrap_u, FVM_GraphicsTextureWrap wrap_v,
    FVM_GraphicsTextureFilter filter, double out_rgba[4]);

#ifdef __cplusplus
}
#endif
#endif
