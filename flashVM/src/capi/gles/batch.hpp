/* Copyright (c) 2026 bhgv
 * EN: Device-local EGL context and bounded program cache for indexed batches.
 * RU: Контекст EGL устройства и ограниченный кеш программ индексного рисования.
 */
#ifndef FLASHVM_GLES_BATCH_HPP
#define FLASHVM_GLES_BATCH_HPP
#include "shaders.hpp"
#include "target.hpp"
#include "preview.hpp"


/* EN: One owner per Stage3D generation. No host GL names escape to guest code.
 * RU: Один владелец на поколение Stage3D. Имена GL недоступны гостю. */
struct FvmAccelerator
{
    FvmEgl *owner;       /* Private EGL context / Собственный контекст EGL. */
    FvmGlesCache cache;  /* One linked pair / Одна пара программ. */
    FvmGlesPreview preview; /* Retained model and target / Сохранённая модель и цель. */
    FvmGlesDepthCache depthCache; /* D24 readback program / Программа чтения D24. */
};


/* EN: In the current engine context draw count triangles from first in indices
 * into target. NULL on success, static reason on failure. Never publishes.
 * RU: В текущем контексте engine отрисовать count треугольников из indices
 * от first в target. Вернуть NULL либо описание отказа. Без публикации. */
const char *fvm_gles_batch(FvmAccelerator *engine, FvmDrawTarget *target,
    FVM_GraphicsHandle indices, size_t first, size_t count);

#endif
