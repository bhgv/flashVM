/* Copyright (c) 2026 bhgv
 * EN: Extended synchronous native MRT draw with optional retained sample arrays.
 * RU: Расширенная синхронная отрисовка MRT с необязательными массивами проб.
 */
#ifndef FLASHVM_GRAPHICS_RENDER_MRT_EX_H
#define FLASHVM_GRAPHICS_RENDER_MRT_EX_H
#include "graphics_render_mrt.h"
#include "graphics_multisample.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_GRAPHICS_MRT_SCRATCH_LIMIT 268435456UL /* Transient MSAA bytes / Временные байты MSAA. */


/* EN: Caller-owned per-attachment state. Zero unused fields.
 * RU: Состояние цели вызывающего. Обнулить неиспользуемые поля. */
typedef struct FVM_GraphicsMrtColor
{
    FVM_GraphicsBlend blend; /* Used only when overridden / Только при переопределении. */
    unsigned int color_mask; /* FVM_GRAPHICS_WRITE_* bits / Биты записи. */
    void *samples;           /* Optional writable pixel-major samples / Пробы по пикселям. */
    size_t sample_bytes;     /* Exact sample array length / Точная длина массива. */
    int load_samples;        /* 1 read/write, 0 output only / 1 чтение и запись, 0 только выход. */
} FVM_GraphicsMrtColor;


/* EN: Options for a single transaction. Empty slots have zero fields.
 * RU: Параметры одной транзакции. У пустых слотов все поля нулевые. */
typedef struct FVM_GraphicsMrtOptions
{
    size_t struct_size;       /* Exact sizeof / Точный размер. */
    unsigned int samples;     /* 1, 2, 4 or 8 per pixel / Проб на пиксель. */
    unsigned int overrides;   /* One bit per independent blend/mask / Бит отдельного blend и маски. */
    FVM_GraphicsMrtColor color[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS]; /* oc0..oc3 / Выходы. */
} FVM_GraphicsMrtOptions;


/* EN: Same device, geometry, attachment, pipeline, stencil and callback
 * contract as fvm_graphics_device_draw_triangles_mrt2. NULL options selects
 * that behavior. Depth length is width*height*samples*4. For samples > 1,
 * each optional caller array holds width*height*samples packed texels in
 * attachment format. Load finite samples when requested, otherwise expand
 * the resolved texture. Success publishes resolved levels, arrays and depth
 * together. Failure changes none. Disjoint caller storage, no reentry,
 * owner thread only. Zero triangles validate records without reading arrays.
 * RU: Как fvm_graphics_device_draw_triangles_mrt2 для устройства, геометрии,
 * целей, pipeline, stencil и callback. NULL options выбирает прежний режим.
 * Длина depth равна width*height*samples*4. При samples > 1 каждый массив
 * вызывающего хранит width*height*samples плотных текселей формата цели.
 * По запросу читать конечные пробы, иначе разворачивать разрешённую текстуру.
 * Успех публикует уровни, массивы и depth вместе. Ошибка сохраняет всё.
 * Память не пересекается, только поток владельца, без повторного входа.
 * Ноль треугольников проверяет записи без чтения массивов. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_mrt_ex(FVM_GraphicsDevice *device,
    const FVM_GraphicsMrtAttachments2 *attachments, const FVM_GraphicsMrtOptions *options,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, const FVM_GraphicsStencilState *stencil,
    void *depth, size_t depth_bytes, FVM_GraphicsDrawWork work, void *work_state);

#ifdef __cplusplus
}
#endif
#endif
