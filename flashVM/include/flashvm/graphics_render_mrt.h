/* Copyright (c) 2026 bhgv
 * EN: One-shot CPU reference multiple render targets, shared D24S8.
 * RU: Разовая эталонная CPU-отрисовка в несколько целей с общей D24S8.
 */
#ifndef FLASHVM_GRAPHICS_RENDER_MRT_H
#define FLASHVM_GRAPHICS_RENDER_MRT_H
#include "graphics_stencil.h"
#include "graphics_program2.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: One borrowed texture selection; no ownership transfer.
 * RU: Выбор уровня заимствованной текстуры; без передачи владения. */
typedef struct FVM_GraphicsMrtAttachment
{
    FVM_GraphicsHandle texture; /* Live texture or zero handle / Живая текстура или нулевой handle. */
    unsigned int face; /* Selected cube face or zero / Грань или ноль. */
    unsigned int level; /* Selected mip / Mip. */
} FVM_GraphicsMrtAttachment;



/* EN: Exact-size ordered color attachment record.
 * RU: Упорядоченная запись цветовых целей точного размера. */
typedef struct FVM_GraphicsMrtAttachments2
{
    size_t struct_size; /* Exact sizeof / Точный размер. */
    FVM_GraphicsMrtAttachment color[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS]; /* oc0..oc3 / oc0..oc3. */
} FVM_GraphicsMrtAttachments2;


/* EN: One indexed triangle transaction on the built-in reference provider.
 * Eligible RGBA8 draws may execute on an attached GLES accelerator.
 * Nonempty oc0, distinct RGBA8 or finite RGBA16F textures with equal selected dimensions,
 * exact shader color mask; empty slots have all fields zero. No active
 * texture scope, no MSAA. Null pipeline selects normal default state; null
 * stencil selects ALWAYS/KEEP. Optional writable initialized D24S8 has
 * exactly width*height*4 bytes; required for depth/stencil tests or writes.
 * Blend and color mask are common across attachments, each blends with
 * its own prior destination. RGBA16F factors use unclamped components.
 * SOURCE_OVER requires both opacities in [0,1]. Half stores round ties to even,
 * rejecting out-of-range values before publication. Masked words unchanged.
 * No implicit clear, present or retained scratch.
 * No aliasing caller records, callback mutation/re-entry or concurrent access.
 * Every failure preserves all attachments and caller depth. Zero triangles
 * validate target/state/index range, but need no bound program.
 * RU: Транзакция индексных треугольников встроенного эталонного провайдера.
 * Допустимые вызовы RGBA8 могут выполняться ускорителем GLES.
 * Непустой oc0, разные RGBA8/RGBA16F одинакового размера выбранных уровней,
 * точная маска выходов шейдера; у пустого слота все поля нулевые. Без
 * активной области текстуры и MSAA. Null pipeline — обычное состояние,
 * null stencil — ALWAYS/KEEP. Необязательная D24S8 вызывающего размером
 * ровно width*height*4 нужна для проверок/записей depth/stencil.
 * Blend и маска цвета общие, каждая цель смешивается со своим цветом.
 * Для RGBA16F множители без clamp. SOURCE_OVER требует обе альфы в [0,1].
 * Округление binary16 к ближайшему/чётному. Выход из диапазона — отказ до
 * публикации. Маскированные слова неизменны.
 * Без неявного clear, present, удержания scratch. Не совмещать записи,
 * не менять их из callback, не вызывать повторно и параллельно.
 * При любом отказе все цели и глубина неизменны. Ноль треугольников
 * проверяет цели, состояние и индексы без требования программы. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_mrt2(FVM_GraphicsDevice *device,
    const FVM_GraphicsMrtAttachments2 *attachments, FVM_GraphicsHandle indices,
    size_t first_index, size_t count, const FVM_GraphicsPipelineState *pipeline,
    const FVM_GraphicsStencilState *stencil, void *depth, size_t depth_bytes,
    FVM_GraphicsDrawWork work, void *work_state);

#ifdef __cplusplus
}
#endif
#endif
