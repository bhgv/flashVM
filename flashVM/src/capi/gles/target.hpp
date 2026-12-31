/* Copyright (c) 2026 bhgv
 * EN: One private GLES framebuffer for an atomic Stage3D draw.
 * RU: Закрытый кадровый буфер GLES на время атомарного вызова Stage3D.
 */
#ifndef FVM_GLES_TARGET_HPP
#define FVM_GLES_TARGET_HPP
#include "../../../ports/gles/egl_runtime.hpp"
extern "C"
{
#include "../graphics_draw_private.h"
}


/* EN: Per-context direct transfer capability and portable encoder.
 * RU: Возможность прямого чтения и шейдер упаковки для одного контекста. */
struct FvmGlesDepthCache
{
    GLuint program;          /* Linked D24 encoder or zero / Шейдер D24 либо ноль. */
    GLuint stencilProgram;   /* Linked S8 encoder or zero / Шейдер S8 либо ноль. */
    bool checked;            /* Extension list inspected / Расширения проверены. */
    bool direct;             /* Driver supports packed read / Доступно прямое чтение. */
};


/* EN: Dispose the cache before closing its active context. If gl is NULL,
 * the lost context reclaims its own names. Cache must start zeroed.
 * RU: Удалить кеш до закрытия активного контекста. При gl == NULL имена
 * удалит потерянный контекст. В начале работы обнулить кеш. */
void fvm_gles_release_depth_cache(const FvmGl *gl, FvmGlesDepthCache *cache);


/* EN: Owned names and staging storage in the current private context.
 * RU: Имена объектов и рабочая память текущего закрытого контекста. */
struct FvmGlesTarget
{
    FvmGlesDepthCache *cache; /* Optional borrowed context cache / Заимствованный кеш либо NULL. */
    GLuint framebuffer;       /* Color and optional D24S8 / Цвет и необязательная D24S8. */
    GLuint color[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS]; /* Owned color names by output / Имена цветов по выходам. */
    GLuint depthColor;        /* Optional RGBA8 encoder target / Цель упаковщика. */
    float half_expected[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS][4]; /* Proven constants / Доказанные константы. */
    GLuint depth;             /* Packed depth and stencil / Упакованная глубина с трафаретом. */
    unsigned char *rgba[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS]; /* Pending readback by output / Закрытое чтение по выходам. */
    GLuint *packed;           /* Native GL_UNSIGNED_INT_24_8 / Машинный порядок 24+8. */
};


/* EN: Upload borrowed scratch and apply pipeline on the active gl context.
 * Zero out before assigning a cache. Release it even on false (CPU retry).
 * RU: Загрузить рабочую копию и настроить активный контекст gl.
 * Обнулить out до привязки кеша. Освободить и при false (повтор на CPU). */
bool fvm_gles_begin_target(const FvmGl *gl, FvmDrawTarget *target, FvmGlesTarget *out);


/* EN: Synchronize the current context and commit both planes to target on
 * success only. Call once after drawing with state created by begin_target.
 * RU: Синхронизировать текущий контекст и обновить обе плоскости target
 * только при успехе. Вызвать один раз после рисования со state от begin_target. */
bool fvm_gles_read_target(const FvmGl *gl, FvmDrawTarget *target, FvmGlesTarget *state);


/* EN: Dispose all partial or complete state in the same active gl context.
 * RU: Освободить полное или частичное состояние в том же активном контексте gl. */
void fvm_gles_release_target(const FvmGl *gl, FvmGlesTarget *state);

#endif
