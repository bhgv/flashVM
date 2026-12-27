/* Copyright (c) 2026 bhgv
 * EN: Native, provider-independent AGAL1 program storage and CPU invocation.
 * RU: Независимое нативное хранение программ AGAL1 и выполнение на CPU.
 */
#ifndef FLASHVM_GRAPHICS_PROGRAM_H
#define FLASHVM_GRAPHICS_PROGRAM_H
#include "graphics_device.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_AGAL_ATTRIBUTES 8U  /* Vertex input registers / Атрибуты. */
#define FVM_GRAPHICS_AGAL_CONSTANTS 128U /* Largest direct constant bank / Константы. */
#define FVM_GRAPHICS_AGAL_VARYINGS 8U     /* Inter-stage registers / Между стадиями. */


/* EN: One invocation selects the vertex or fragment program.
 * RU: Один вызов выбирает вершинную или фрагментную программу. */
typedef enum FVM_GraphicsShaderStage
{
    FVM_GRAPHICS_SHADER_VERTEX = 0,   /* AGAL stage byte zero / Байт стадии 0. */
    FVM_GRAPHICS_SHADER_FRAGMENT = 1  /* AGAL stage byte one / Байт стадии 1. */
} FVM_GraphicsShaderStage;


/* EN: Borrowed finite binary32 register values; only read lanes matter.
 * RU: Заимствованные конечные binary32 регистры; важны только читаемые компоненты. */
typedef struct FVM_GraphicsShaderInputs
{
    size_t struct_size;                                   /* Exact sizeof / Точный размер. */
    float attributes[FVM_GRAPHICS_AGAL_ATTRIBUTES][4];    /* va in vertex / va в вершине. */
    float constants[FVM_GRAPHICS_AGAL_CONSTANTS][4];      /* vc or fc (first 28) / vc или fc. */
    float varyings[FVM_GRAPHICS_AGAL_VARYINGS][4];         /* v in fragment / v во фрагменте. */
} FVM_GraphicsShaderInputs;


/* EN: Complete copy-only invocation result. Discard zeros the other fields.
 * RU: Полный копируемый результат. При discard остальные поля нулевые. */
typedef struct FVM_GraphicsShaderOutputs
{
    size_t struct_size;                           /* Exact sizeof / Точный размер. */
    int discarded;                                /* Fragment killed / Фрагмент отброшен. */
    float output[4];                              /* op or oc / Позиция или цвет. */
    float varyings[FVM_GRAPHICS_AGAL_VARYINGS][4]; /* Vertex outputs / Выходы вершины. */
} FVM_GraphicsShaderOutputs;


/* EN: Allocate an empty, device-owned program with a bounded retained plan.
 * The output handle is unchanged on failure. No provider callback.
 * RU: Выделить пустую программу устройства с ограниченным планом.
 * При ошибке токен неизменен. Без callback провайдера. */
FVM_API FVM_Result fvm_graphics_program_create(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle *out);


/* EN: Decode exact AGAL1 vertex/fragment byte spans and link varying lanes.
 * Replace the prior pair only on success; borrow both sources until return.
 * Sampling, indirect registers and later AGAL versions are unsupported.
 * Owner thread only; no provider callbacks or native shader compilation.
 * RU: Декодировать точные диапазоны байтов AGAL1 и связать компоненты varying.
 * Заменить прежнюю пару только при успехе; данные нужны до возврата.
 * Выборка, косвенные регистры и поздние версии AGAL пока не поддержаны.
 * Только поток владельца; без callback и компиляции шейдера провайдером. */
FVM_API FVM_Result fvm_graphics_program_upload(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes);


/* EN: Evaluate one invocation with exact-size input and output records.
 * Result unchanged on error; no rasterization, sampling or GPU execution.
 * Reject nonfinite read values and undefined arithmetic. Owner thread only.
 * RU: Вычислить один вызов с точными размерами записей входа/выхода.
 * Результат неизменен при ошибке; без растеризации, выборки и GPU.
 * Неконечные входы и неопределённые операции отклоняются. Поток владельца. */
FVM_API FVM_Result fvm_graphics_program_run(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out);


/* EN: Release a live same-device program, invalidating its token.
 * RU: Освободить живую программу своего устройства, аннулировать токен. */
FVM_API FVM_Result fvm_graphics_program_dispose(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle);

#ifdef __cplusplus
}
#endif
#endif
