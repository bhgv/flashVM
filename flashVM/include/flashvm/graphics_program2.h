/* Copyright (c) 2026 bhgv
 * EN: Additive full-bank invocation ABI for native AGAL shader plans.
 * RU: Дополнительный ABI вызова с полными банками нативных планов AGAL.
 */
#ifndef FLASHVM_GRAPHICS_PROGRAM2_H
#define FLASHVM_GRAPHICS_PROGRAM2_H
#include "graphics_program.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS 16U /* Fragment sampler limit / Предел fs. */
#define FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS 4U /* Fragment color registers / Цветовые выходы. */
#define FVM_GRAPHICS_AGAL2_VARYINGS 10U /* Inter-stage register limit / Предел varying. */


/* EN: Full explicit inputs; only read components must be finite.
 * RU: Полные явные входы; конечны только читаемые компоненты. */
typedef struct FVM_GraphicsShaderInputs2
{
    size_t struct_size; /* Exact sizeof / Точный размер. */
    float attributes[FVM_GRAPHICS_AGAL_ATTRIBUTES][4]; /* Vertex attributes / Атрибуты. */
    float constants[FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS][4]; /* Stage constants / Константы. */
    float varyings[FVM_GRAPHICS_AGAL2_VARYINGS][4]; /* Fragment inputs / Входы фрагмента. */
} FVM_GraphicsShaderInputs2;


/* EN: Full invocation output; unused lanes and discarded color are zero.
 * RU: Полный выход вызова; неиспользуемые компоненты и отброшенный цвет нулевые. */
typedef struct FVM_GraphicsShaderOutputs2
{
    size_t struct_size; /* Exact sizeof / Точный размер. */
    int discarded; /* Fragment kill flag / Флаг отбрасывания. */
    float output[4]; /* Clip position or color / Позиция или цвет. */
    float varyings[FVM_GRAPHICS_AGAL2_VARYINGS][4]; /* Vertex outputs / Выходы вершины. */
} FVM_GraphicsShaderOutputs2;


/* EN: Run an uploaded same-device plan with complete explicit input banks.
 * Borrow exact-size records until return; version limits remain enforced.
 * Preserve the complete output on failure. Owner thread; no GPU execution.
 * RU: Выполнить загруженный план своего устройства с полными явными банками.
 * Записи точного размера заимствуются до возврата; пределы версии сохраняются.
 * При отказе весь выход неизменен. Поток владельца; без GPU. */
FVM_API FVM_Result fvm_graphics_program_run2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs2 *inputs, FVM_GraphicsShaderOutputs2 *out);


/* EN: Complete fragment-only output; colors_written is a bit mask
 * of definitely written color registers. Discard clears all values/masks.
 * Depth is the finite raw od.x; raster conversion to D24 is separate.
 * RU: Полные выходы фрагмента; colors_written — маска записанных цветовых
 * регистров. Discard обнуляет значения и маски. Depth — конечный исходный
 * od.x; преобразование в D24 производится отдельно. */
typedef struct FVM_GraphicsShaderFragmentOutputs2
{
    size_t struct_size; /* Exact sizeof / Точный размер. */
    int discarded; /* Kill flag / Флаг отбрасывания. */
    unsigned int colors_written; /* oc0..oc3 bit mask / Маска oc0..oc3. */
    unsigned int depth_written; /* Nonzero for od.x / Неноль для od.x. */
    float colors[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS][4]; /* Color banks / Банки цвета. */
    float depth; /* Raw od.x or zero / Исходный od.x либо ноль. */
} FVM_GraphicsShaderFragmentOutputs2;


/* EN: Run the uploaded fragment stage with the supplied full input record
 * and report all color/depth outputs. Exact struct sizes, owner thread;
 * unchanged out on failure. Derivative plans require raster context.
 * RU: Исполнить фрагмент с переданными полными входами, выдать весь
 * цвет/глубину. Точные размеры записей, поток владельца; при ошибке
 * out неизменен. Производным нужен растровый контекст. */
FVM_API FVM_Result fvm_graphics_program_run_fragment2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const FVM_GraphicsShaderInputs2 *inputs,
    FVM_GraphicsShaderFragmentOutputs2 *out);


/* EN: Same fragment-only result using the bound program and device constant
 * bank rather than inputs.constants. Owner thread; out unchanged on failure.
 * RU: Тот же результат привязанной программы с константами устройства
 * вместо inputs.constants. Поток владельца; при ошибке out неизменен. */
FVM_API FVM_Result fvm_graphics_program_run_bound_fragment2(FVM_GraphicsDevice *device,
    const FVM_GraphicsShaderInputs2 *inputs, FVM_GraphicsShaderFragmentOutputs2 *out);


/* EN: Same full records for the bound plan; use device constants instead of
 * inputs.constants. Borrow inputs until return; output unchanged on error.
 * RU: Те же полные записи для привязанного плана; константы устройства
 * вместо inputs.constants. Вход до возврата, выход неизменен при ошибке. */
FVM_API FVM_Result fvm_graphics_program_run_bound2(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs2 *inputs,
    FVM_GraphicsShaderOutputs2 *out);


/* EN: Fetch attributes of vertex index from current device bindings and run
 * the bound vertex plan with full constants and outputs. No draw; owner thread.
 * Preserve output on failure. Same buffer ownership as run_bound_vertex.
 * RU: Получить атрибуты номера vertex из привязок устройства и выполнить
 * вершинный план с полными константами и выходами. Без draw; поток владельца.
 * При ошибке выход неизменен. Владение буферами как у run_bound_vertex. */
FVM_API FVM_Result fvm_graphics_program_run_bound_vertex2(FVM_GraphicsDevice *device,
    size_t vertex, FVM_GraphicsShaderOutputs2 *out);

/* EN: Same weak binding and ownership as texture_bind, slots 0..15.
 * High slots on constrained devices return UNSUPPORTED. No guest admission.
 * RU: Слабая привязка и владение как texture_bind, слоты 0..15.
 * Высокие слоты на constrained дают UNSUPPORTED. Без гостевого допуска. */
FVM_API FVM_Result fvm_graphics_texture_bind2(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture);


/* EN: Read the full weak slot bank, same rules as texture_get_bound.
 * RU: Читать полный банк слабых слотов, правила как texture_get_bound. */
FVM_API FVM_Result fvm_graphics_texture_get_bound2(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle *out);


/* EN: Read declared sampler metadata within the fragment's wire version;
 * output unchanged on failure, NOT_FOUND if slot unreferenced.
 * RU: Читать объявленные метаданные fs в пределах версии фрагмента;
 * при ошибке выход неизменен, NOT_FOUND для неиспользуемого слота. */
FVM_API FVM_Result fvm_graphics_program_sampler2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, unsigned int *out_faces,
    FVM_GraphicsSamplerState *out);


/* EN: Read declared texture encoding with same version and ownership rules.
 * RU: Читать объявленный формат текстуры с теми же правилами версии и владения. */
FVM_API FVM_Result fvm_graphics_program_sampler_encoding2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, FVM_GraphicsTextureEncoding *out);


/* EN: Copy validated state into the full effective bank; same owner-thread
 * rules and bind/ignoresampler semantics as legacy. High constrained slots
 * are UNSUPPORTED; prior state is unchanged on failure.
 * RU: Копировать проверенное состояние в полный эффективный банк; правила
 * потока владельца, bind/ignoresampler как раньше. Высокие constrained
 * слоты не поддерживаются; при ошибке прежнее состояние неизменно. */
FVM_API FVM_Result fvm_graphics_program_set_sampler_state2(FVM_GraphicsDevice *device,
    unsigned int slot, const FVM_GraphicsSamplerState *state);


/* EN: Copy effective state of full bank; exact initialized output record,
 * unchanged on failure. All slots reset on context loss.
 * RU: Копировать эффективное состояние полного банка; выход точного размера
 * неизменен при ошибке. При потере контекста весь банк сбрасывается. */
FVM_API FVM_Result fvm_graphics_program_get_sampler_state2(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsSamplerState *out);

#ifdef __cplusplus
}
#endif
#endif
