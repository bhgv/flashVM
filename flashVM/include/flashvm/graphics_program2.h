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

#ifdef __cplusplus
}
#endif
#endif
