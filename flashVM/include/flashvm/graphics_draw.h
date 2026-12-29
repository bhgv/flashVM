/* Copyright (c) 2026 bhgv
 * EN: Optional reference raster surface ABI and indexed AGAL color draw.
 * RU: Необязательный ABI эталонной поверхности и индексированное рисование AGAL.
 */
#ifndef FLASHVM_GRAPHICS_DRAW_H
#define FLASHVM_GRAPHICS_DRAW_H
#include "graphics_vertex.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_REFERENCE_DRAW_ABI 1UL /* Surface copy ABI / ABI копии поверхности. */
#define FVM_GRAPHICS_DRAW_MAX_TRIANGLES 65535UL /* Triangle submission bound / Предел пакета. */
#define FVM_GRAPHICS_DRAW_MAX_TEXEL_READS 16777216UL /* Conservative 4-byte reads per draw / Предел чтений. */
#define FVM_GRAPHICS_DRAW_MAX_SAMPLES 16777216UL /* Bounding-box sample visits per draw / Предел проб. */
#define FVM_GRAPHICS_DRAW_MAX_AGAL2_STEPS 16777216UL /* Record visits per AGAL2 draw / Посещения команд AGAL2. */


/* EN: Optional synchronous copy of the exact back RGBA8 surface, straight
 * alpha, top row first. read preserves dst on failure; replace preserves
 * provider state on failure. Both borrow caller data only until return.
 * Neither presents, and no callback may re-enter VM/device code.
 * RU: Необязательная синхронная копия точной back-поверхности RGBA8,
 * прямая альфа, строки сверху. При отказе read сохраняет dst, replace —
 * состояние провайдера. Данные заимствуются только до возврата.
 * Не выполняют present и не входят повторно в VM/устройство. */
typedef struct FVM_GraphicsReferenceDrawBackend
{
    size_t struct_size;  /* Exact sizeof / Точный размер. */
    unsigned long abi;   /* FVM_GRAPHICS_REFERENCE_DRAW_ABI / Версия. */
    FVM_Result (*read_back)(void *state, void *dst, size_t bytes); /* Copy / Копия. */
    FVM_Result (*replace_back)(void *state, const void *src, size_t bytes); /* Commit / Публикация. */
} FVM_GraphicsReferenceDrawBackend;


/* EN: Create with the admitted geometry and reference surface extensions.
 * Pipeline is optional, all tables copied, state transfers only on success.
 * Same ownership and failure rules as device_create_with_geometry.
 * RU: Создать с допустимыми расширениями геометрии и эталонной поверхности.
 * Pipeline необязателен, таблицы копируются, state передаётся при успехе.
 * Владение и ошибки как в device_create_with_geometry. */
FVM_API FVM_Result fvm_graphics_device_create_with_reference_draw(
    const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend,
    const FVM_GraphicsPipelineBackend *pipeline, const FVM_GraphicsGeometryBackend *geometry,
    const FVM_GraphicsReferenceDrawBackend *draw, void *state, FVM_GraphicsDevice **out);


/* EN: Draw count triangles using consecutive little-endian uint16 indices
 * starting at first_index in a live same-device INDEX_U16 buffer.
 * Use bound program, required vertex slots, current constants and pipeline
 * (full viewport defaults if unset). Clip x,y to +/-w and z to [0,w].
 * Reference RGBA8 and optional D24S8 depth/stencil, perspective varyings,
 * clockwise screen-facing cull,
 * top-left pixel centers, replace/source-over/factor pairs, scissor and color write mask.
 * Reject unavailable depth attachment, unsupported reads, invalid ranges or work cap.
 * Copy active color and any depth surface to bounded scratch; publish on success;
 * any failure preserves target/back/front and present_id. No implicit present.
 * Zero triangles: validate range/surface, then no provider callbacks.
 * RU: Рисовать count треугольников по последовательным uint16-индексам
 * little endian с first_index живого своего буфера INDEX_U16.
 * Выбранная программа, нужные слоты, банки констант и pipeline (полный
 * viewport по умолчанию). Отсечь x,y по +/-w и z по [0,w].
 * Эталон RGBA8 и необязательная D24S8 (глубина и stencil),
 * перспектива varying, лицевая сторона по часовой
 * стрелке экрана, правило top-left, replace/source-over/factor pairs, scissor и маска цвета.
 * Отклонить отсутствующую depth, недоступное чтение, неверный диапазон и бюджет.
 * Скопировать цвет цели и используемую depth в ограниченный scratch;
 * любой отказ сохраняет цель/back/front и present_id. Без неявного present.
 * Ноль треугольников: проверить диапазон/поверхность без callback. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count);

/* EN: Optional work callback; synchronous, no re-entry. Charge one unit
 * per original triangle and bounding-box sample, plus one per 4096 bytes
 * of each active color/depth surface copy. For tex, charge the conservative
 * static read cost per executed fragment plus mip helpers. If either shader
 * is AGAL2, also charge one per static vertex/fragment token for each
 * evaluated invocation (including both branch arms in the bound). The
 * AGAL2 record-visit cap includes helpers. Any non-OK cancels the whole draw.
 * RU: Необязательный синхронный учёт без повторного входа. Единица на
 * исходный треугольник и пробу, плюс на 4096 байт копий цвета/depth цели.
 * Для tex учесть верхнюю оценку чтений и mip-помощников. Если хотя бы
 * одна стадия AGAL2, учесть каждый статический token на каждый вызов
 * (обе ветви в оценке); предел AGAL2 включает помощников.
 * Любой отказ отменяет весь пакет. */
typedef FVM_Result (*FVM_GraphicsDrawWork)(void *state, size_t units);

FVM_API FVM_Result fvm_graphics_device_draw_triangles_counted(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    FVM_GraphicsDrawWork work, void *work_state);

/* EN: One-shot reference color draw to an existing RGBA8 or CPU RGBA16F face/mip, no
 * backbuffer required. Null pipeline selects full target viewport/defaults;
 * otherwise exact validated state for target size, depth test/write rejected.
 * Device bound program/vertices/textures/constants are used; any referenced
 * texture slot pointing to target object rejects feedback. Target read,
 * scratch raster and single transactional upload; no other face/mip, surface,
 * present_id, pipeline or stencil change. Optional counted work as above.
 * RU: Разовое эталонное рисование цвета в грань/mip RGBA8 или CPU RGBA16F, без backbuffer.
 * Null pipeline — исходные параметры полного target; иначе точное состояние
 * для размера цели, depth test/write отклоняются. Используются программа,
 * вершины, текстуры и константы устройства; используемый слот самой цели
 * запрещает обратную связь. Чтение цели, scratch, одна атомарная загрузка.
 * Не меняет прочие грани/mip, поверхности, present_id, pipeline, stencil.
 * Необязательный учёт работы как выше. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_to_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, FVM_GraphicsDrawWork work, void *work_state);

#ifdef __cplusplus
}
#endif
#endif
