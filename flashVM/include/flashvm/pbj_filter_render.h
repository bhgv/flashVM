/* Copyright (c) 2026 bhgv
 * EN: Execute a compiled Pixel Bender filter over native RGBA surfaces.
 * RU: Исполнить скомпилированный фильтр Pixel Bender над нативным RGBA.
 */
#ifndef FVM_PBJ_FILTER_RENDER_H
#define FVM_PBJ_FILTER_RENDER_H

#include "flashvm/pbj_rgba.h"
#include "flashvm/pbj_number_plan.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Borrow immutable filter program and uniforms for one raster application.
 * RU: Заимствовать неизменяемые программу и параметры для одного применения.
 */
typedef struct FVM_PbjFilterRender {
    const FVM_PbjFloatPlan *plan;    /* EN: Compiled plan. / RU: Скомпилированный план. */
    const double *input;             /* EN: Exact numeric uniforms. / RU: Точные параметры. */
    size_t input_count;              /* EN: Input cells. / RU: Ячейки входа. */
    size_t coordinate;               /* EN: XY cell or sentinel. / RU: Ячейка XY или маркер. */
    unsigned int source_index;       /* EN: RGBA texture wire index. / RU: Индекс RGBA-текстуры. */
    FVM_PbjFilterExtensions extensions; /* EN: Signed pixel margins. / RU: Знаковые поля. */
    int32_t x;                       /* EN: Original source origin X. / RU: X начала источника. */
    int32_t y;                       /* EN: Original source origin Y. / RU: Y начала источника. */
    int transparent;                /* EN: Preserve output alpha. / RU: Сохранить альфу. */
    FVM_PbjSampleFunction extra;     /* EN: Other textures, optional. / RU: Прочие текстуры. */
    void *extra_opaque;              /* EN: Extra callback state. / RU: Данные выборки. */
    FVM_PbjGridPoll poll;            /* EN: Optional per-output-sample poll. / RU: Опрос. */
    void *poll_opaque;               /* EN: Poll callback state. / RU: Данные опроса. */
} FVM_PbjFilterRender;


/* EN: Run the complete extended grid on a whole-source RGBA8 snapshot,
 * substituting the specified four-channel texture with ZERO border.
 * Scratch source cells = source pixels * 4; output cells = extended grid
 * samples * plan arity (3 or 4). Both are private, caller-owned, exact-sized,
 * nonoverlapping and disjoint from both image buffers and request state.
 * Source and target images may alias. Optional extra callback handles all
 * other declared textures. Poll runs before each output sample. Publish
 * only the clipped straight-RGBA8 result after full success. Empty extent
 * needs no scratch, samples or callbacks. Target is unchanged on failure;
 * scratch may be altered. Callbacks may update their own state, but must
 * not change the request, plan, uniforms, scratch or image storage. No
 * ownership transfer, allocation or VM access.
 * RU: Исполнить всю расширенную сетку над снимком целого RGBA8-источника,
 * подставив указанную четырёхканальную текстуру с границей ZERO.
 * Ячейки снимка = пиксели источника * 4; ячейки выхода = число отсчётов
 * расширенной сетки * арность плана (3 или 4). Буферы частные, точного размера,
 * не пересекаются друг с другом, растрами и состоянием запроса.
 * Растры источника и назначения могут пересекаться. extra обрабатывает
 * прочие объявленные текстуры. poll вызывается до каждого отсчёта выхода.
 * Опубликовать только отсечённый прямой RGBA8 после полного успеха.
 * Пустой размер не требует буферов, отсчётов или вызовов. При отказе цель
 * неизменна, промежуточные буферы могут меняться. Без выделения, передачи
 * владения или обращений к VM. Обратные вызовы могут менять свои данные,
 * но не запрос, план, параметры, промежуточные буферы или память растра.
 */
FVM_API FVM_Result fvm_pbj_filter_render_rgba8(const FVM_PbjFilterRender *request,
    const FVM_RasterSurface *source, size_t source_bytes,
    FVM_RasterSurface *destination, size_t destination_bytes,
    float *source_cells, size_t source_count, float *output_cells, size_t output_count);

#ifdef __cplusplus
}
#endif
#endif
