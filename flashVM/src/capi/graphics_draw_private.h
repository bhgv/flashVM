/* Copyright (c) 2026 bhgv
 * EN: Shared bounded homogeneous clip and raster records for reference draw.
 * RU: Общие ограниченные записи отсечения и растеризации эталона.
 */
#ifndef FLASHVM_GRAPHICS_DRAW_PRIVATE_H
#define FLASHVM_GRAPHICS_DRAW_PRIVATE_H
#include "graphics_device_internal.h"

#define FVM_DRAW_XYZW 0xe4U /* Packed identity swizzle / Порядок компонент xyzw. */
#define FVM_DRAW_CLIP_VERTICES 12U /* Triangle clipped by 6 planes: at most 9 / Предел с запасом. */
#define FVM_DRAW_CLIP_PLANES 6U   /* Homogeneous frustum / Плоскости видимости. */
#define FVM_DRAW_VERTEX_LANES 4U  /* Position/varying xyzw / Компоненты. */
#define FVM_DRAW_TRIANGLE_VERTICES 3U /* One indexed triangle / Треугольник. */


/* EN: Double intermediates avoid overflow in clipping finite binary32.
 * RU: double в отсечении избегает переполнения конечных binary32. */
typedef struct FvmDrawVertex
{
    double position[FVM_DRAW_VERTEX_LANES]; /* Clip xyzw / Clip xyzw. */
    double varying[FVM_GRAPHICS_AGAL2_VARYINGS][FVM_DRAW_VERTEX_LANES]; /* Outputs / Выходы. */
} FvmDrawVertex;


/* EN: Scratch target, never the provider's mutable memory.
 * RU: Рабочая поверхность, не изменяемая память провайдера. */
typedef struct FvmDrawTarget
{
    FVM_GraphicsDevice *device;      /* Borrowed owner device / Заимствованное устройство. */
    unsigned char *depth; /* Optional private D24S8 copy / Закрытая копия D24S8. */
    unsigned char *extra_pixels[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U]; /* Private MRT colors / Закрытые цели MRT. */
    unsigned char *pixels;           /* Private color copy / Закрытая копия цвета. */
    FVM_GraphicsStencilState stencil; /* Fixed S8 state / Состояние S8. */
    FVM_GraphicsPipelineState state; /* Fixed draw state / Состояние вызова. */
    unsigned int height; /* Full target height / Высота цели. */
    const struct FVM_GraphicsMrtOptions *mrt; /* Borrowed per-slot state / Параметры целей. */
    unsigned int half_color_mask; /* RGBA16F attachment slots / Цели RGBA16F. */
    unsigned int color_mask; /* Exact attached/output masks / Точная маска целей/выходов. */
    int measure; /* Bound work without touching pixels / Оценка работы без записи. */
    unsigned int shader_depth; /* Late depth test for od / Поздняя проверка od. */
    unsigned int derivative_quad; /* Aligned quad for derivatives or converged mip / Квадрат производных или mip. */
    unsigned int width;              /* Full backbuffer width / Ширина back. */
    unsigned int sample_count;       /* Color/depth samples per pixel / Пробы пикселя. */
    FVM_GraphicsDrawWork work; /* Optional accounting / Учёт работы. */
    void *work_state; /* Borrowed callback state / Состояние callback. */
    unsigned int vertex_steps; /* Static records per vertex, zero for AGAL1-only / Команды вершины. */
    int direct_color; /* Exact mov oc,v0 with one varying / Прямая передача v0 в oc. */
    unsigned int fragment_steps; /* Static center records, zero for AGAL1-only / Команды фрагмента. */
    unsigned long shader_steps_left; /* Shared AGAL2 vertex/fragment/helper cap / Остаток команд. */
    unsigned int helper_steps; /* Extra AGAL instruction visits / Команды соседей. */
    unsigned int texture_reads_per_fragment; /* Static conservative cost / Стоимость выборки. */
    unsigned long texture_reads_left; /* Remaining bounded reads / Остаток чтений. */
    unsigned long samples_left;      /* Remaining bounding-box visits / Остаток проб. */
} FvmDrawTarget;


/* EN: Validate same-device typed index range, including zero triangles.
 * RU: Проверить диапазон своего типизированного индекса, в том числе ноль. */
FVM_Result fvm_draw_validate_indices(FVM_GraphicsDevice *device, FVM_GraphicsHandle indices,
    size_t first, size_t count);


/* EN: Preflight bound program, required texture slots and static read cost.
 * Set shared work/cap fields; forbidden token zero disables feedback check.
 * RU: Проверить программу, слоты и оценку чтений; заполнить бюджет. Нулевой
 * forbidden token отключает запрет обратной связи. */
FVM_Result fvm_draw_prepare(FvmDrawTarget *target, FVM_GraphicsDevice *device, size_t count,
    unsigned long forbidden_texture, FVM_GraphicsDrawWork work, void *work_state);


/* EN: Same preflight with exact output mask and all attached object tokens.
 * RU: Та же проверка с точной маской выходов и токенами всех целей. */
FVM_Result fvm_draw_prepare_targets(FvmDrawTarget *target, FVM_GraphicsDevice *device, size_t count,
    const unsigned long *tokens, unsigned int token_count, unsigned int color_mask,
    FVM_GraphicsDrawWork work, void *work_state);


/* EN: Account for reading and final publication of private packed copies.
 * RU: Учесть чтение и конечную публикацию закрытых плотных копий. */
FVM_Result fvm_draw_charge_copies(FvmDrawTarget *target, size_t color_bytes, size_t depth_bytes);


/* EN: Before shader execution, charge static center record visits, helper
 * record visits and texel reads. Only AGAL2 pairs spend the record cap;
 * AGAL1 pairs pass zero primary and retain helper/read callback semantics.
 * On refusal neither cap changes. All values bounded by decoded stage limits.
 * RU: До исполнения учесть команды центра, команды соседей и чтения текселей.
 * Предел команд для AGAL2; чистый AGAL1 передаёт primary=0 и сохраняет старый
 * учёт соседей/чтений. При отказе оба остатка неизменны. Значения ограничены IR. */
FVM_Result fvm_draw_charge_shader(FvmDrawTarget *target, unsigned int primary,
    unsigned int helpers, unsigned int reads);


/* EN: Iterate original triangles only into caller's allocated scratch.
 * RU: Обойти исходные треугольники только в выделенном scratch вызывающего. */
FVM_Result fvm_draw_triangles_scratch(FvmDrawTarget *target, FVM_GraphicsHandle indices,
    size_t first, size_t count);


/* EN: Draw into the selected CPU multisample texture scope, retaining its
 * private samples until success; resolve to the texture's base face.
 * RU: Рисовать в выбранную многовыборочную CPU-текстуру, сохранить частные
 * пробы до успеха; resolve в базовую грань текстуры. */
FVM_Result fvm_draw_multisample_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first, size_t count,
    FVM_GraphicsDrawWork work, void *work_state);


/* EN: Draw the active multiple-output scope over the requested index range.
 * Publish samples and depth only on success. Charge via the borrowed callback.
 * RU: Рисовать выбранный диапазон индексов в активную область с несколькими
 * выходами. Публиковать пробы и глубину при успехе, учитывать через callback. */
FVM_Result fvm_draw_scoped_mrt(FVM_GraphicsDevice *device, FVM_GraphicsHandle indices,
    size_t first, size_t count, FVM_GraphicsDrawWork work, void *work_state);


/* EN: Convert admitted vertex results, clip to the homogeneous frustum,
 * triangulate and rasterize into private scratch. No provider publication.
 * RU: Преобразовать допущенные вершины, отсечь, триангулировать и растеризовать
 * в закрытый scratch. Без публикации провайдеру. */
FVM_Result fvm_draw_clipped(FvmDrawTarget *target, const FVM_GraphicsShaderOutputs2 *vertices);


/* EN: Project and rasterize one clipped triangle. Failure may modify only
 * private scratch; the common caller discards the entire scratch on failure.
 * RU: Спроецировать и растеризовать один отсечённый треугольник.
 * Ошибка меняет только scratch; вызывающий целиком отбрасывает его. */
FVM_Result fvm_draw_raster(FvmDrawTarget *target,
    const FvmDrawVertex *a, const FvmDrawVertex *b, const FvmDrawVertex *c);

#endif
