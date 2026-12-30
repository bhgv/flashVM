/* Copyright (c) 2026 bhgv
 * EN: One ESSL program per EGL owner, transient sampler copies per draw.
 * RU: Одна программа ESSL у владельца EGL, временные копии текстур на вызов.
 */
#ifndef FLASHVM_GLES_SHADERS_HPP
#define FLASHVM_GLES_SHADERS_HPP
#include "../../../ports/gles/egl_runtime.hpp"
#include "flashvm/graphics_program2.h"


/* EN: Zero before use. Retain the exact source pair to recognize re-uploaded AGAL.
 * RU: Обнулить перед работой. Оба исходника отличают повторную загрузку AGAL. */
struct FvmGlesCache
{
    GLuint id;                                         /* Linked name / Связанная программа. */
    char *vertex;                                      /* Owned vertex ESSL / Вершинный текст. */
    char *fragment;                                    /* Owned fragment ESSL / Фрагментный текст. */
    GLint attributes[FVM_GRAPHICS_AGAL_ATTRIBUTES];    /* Locations of va / Адреса va. */
    GLint vertexBank[FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS]; /* Locations of vc / Адреса vc. */
    GLint fragmentBank[FVM_GRAPHICS_AGAL2_FRAGMENT_CONSTANTS]; /* Locations of fc / Адреса fc. */
    GLint samplers[FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS];  /* Locations of fs / Адреса fs. */
};


/* EN: Draw-local bindings. Only textures belong to this draw.
 * RU: Привязки текущей отрисовки. Только текстуры принадлежат ей. */
struct FvmGlesProgram
{
    GLuint id;                                      /* Borrowed from cache / Из кеша. */
    GLint attributes[FVM_GRAPHICS_AGAL_ATTRIBUTES]; /* Active va, -1 if unused / va либо -1. */
    unsigned int mask;                               /* All validated va reads / Все чтения va. */
    GLuint textures[FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS]; /* Owned snapshots / Свои снимки. */
};


/* EN: Bind the device's checked pair in the current private GL context. The driver
 * may block. Release zero-initialized out even on failure. Cache belongs to this EGL owner.
 * RU: Привязать проверенную пару устройства в текущем частном GL. Драйвер может
 * блокировать. Обнулённый out освободить и при ошибке. Кеш принадлежит владельцу EGL. */
bool fvm_gles_bind_program(const FvmGl *gl, FVM_GraphicsDevice *device,
    FvmGlesProgram *out, FvmGlesCache *cache);


/* EN: Delete draw-local resources of program in the same current context, retaining cache.
 * RU: Удалить ресурсы отрисовки program в том же текущем контексте, сохранив кеш. */
void fvm_gles_release_program(const FvmGl *gl, FvmGlesProgram *program);


/* EN: Dispose of cache in its current context. Use null gl after context loss.
 * RU: Удалить кеш в своём текущем контексте. После потери контекста gl равен NULL. */
void fvm_gles_release_cache(const FvmGl *gl, FvmGlesCache *cache);

#endif
