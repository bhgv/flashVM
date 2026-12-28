/* Copyright (c) 2026 bhgv
 * EN: Shared bounded homogeneous clip and raster records for reference draw.
 * RU: Общие ограниченные записи отсечения и растеризации эталона.
 */
#ifndef FLASHVM_GRAPHICS_DRAW_PRIVATE_H
#define FLASHVM_GRAPHICS_DRAW_PRIVATE_H
#include "graphics_device_internal.h"

#define FVM_DRAW_CLIP_VERTICES 12U /* Triangle clipped by 6 planes: at most 9 / Предел с запасом. */
#define FVM_DRAW_CLIP_PLANES 6U   /* Homogeneous frustum / Плоскости видимости. */
#define FVM_DRAW_VERTEX_LANES 4U  /* Position/varying xyzw / Компоненты. */
#define FVM_DRAW_TRIANGLE_VERTICES 3U /* One indexed triangle / Треугольник. */


/* EN: Double intermediates avoid overflow in clipping finite binary32.
 * RU: double в отсечении избегает переполнения конечных binary32. */
typedef struct FvmDrawVertex
{
    double position[FVM_DRAW_VERTEX_LANES]; /* Clip xyzw / Clip xyzw. */
    double varying[FVM_GRAPHICS_AGAL_VARYINGS][FVM_DRAW_VERTEX_LANES]; /* Outputs / Выходы. */
} FvmDrawVertex;


/* EN: Scratch target, never the provider's mutable memory.
 * RU: Рабочая поверхность, не изменяемая память провайдера. */
typedef struct FvmDrawTarget
{
    FVM_GraphicsDevice *device;      /* Borrowed owner device / Заимствованное устройство. */
    unsigned char *depth; /* Optional private D24S8 copy / Закрытая копия D24S8. */
    unsigned char *pixels;           /* Private RGBA8 copy / Закрытая копия RGBA8. */
    FVM_GraphicsStencilState stencil; /* Fixed S8 state / Состояние S8. */
    FVM_GraphicsPipelineState state; /* Fixed draw state / Состояние вызова. */
    unsigned int width;              /* Full backbuffer width / Ширина back. */
    FVM_GraphicsDrawWork work; /* Optional accounting / Учёт работы. */
    void *work_state; /* Borrowed callback state / Состояние callback. */
    unsigned int texture_reads_per_fragment; /* Static conservative cost / Стоимость выборки. */
    unsigned long texture_reads_left; /* Remaining bounded reads / Остаток чтений. */
    unsigned long samples_left;      /* Remaining bounding-box visits / Остаток проб. */
} FvmDrawTarget;


/* EN: Convert admitted vertex results, clip to the homogeneous frustum,
 * triangulate and rasterize into private scratch. No provider publication.
 * RU: Преобразовать допущенные вершины, отсечь, триангулировать и растеризовать
 * в закрытый scratch. Без публикации провайдеру. */
FVM_Result fvm_draw_clipped(FvmDrawTarget *target, const FVM_GraphicsShaderOutputs *vertices);


/* EN: Project and rasterize one clipped triangle. Failure may modify only
 * private scratch; the common caller discards the entire scratch on failure.
 * RU: Спроецировать и растеризовать один отсечённый треугольник.
 * Ошибка меняет только scratch; вызывающий целиком отбрасывает его. */
FVM_Result fvm_draw_raster(FvmDrawTarget *target,
    const FvmDrawVertex *a, const FvmDrawVertex *b, const FvmDrawVertex *c);

#endif
