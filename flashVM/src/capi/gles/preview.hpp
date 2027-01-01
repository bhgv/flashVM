/* Copyright (c) 2026 bhgv
 * EN: Retained GLES names for the private fixed-shader preview.
 * RU: Сохранённые имена GLES для отдельного просмотра модели.
 */
#ifndef FVM_GLES_PREVIEW_HPP
#define FVM_GLES_PREVIEW_HPP
#include "../preview_mesh.hpp"
#include "../../standard/bitmap_skin_constants.h"
#include "../../../ports/gles/egl_runtime.hpp"


/* EN: Zero-initialized, single model and framebuffer per device.
 * RU: Обнулённый кеш одной модели и framebuffer на устройство. */
struct FvmGlesPreview
{
    GLuint skin_program; /* Skin shader / Программа скелета. */
    GLuint skin_array;   /* Bind data format / Формат данных скелета. */
    GLuint skin_buffer;  /* Bind positions and weights / Координаты и веса. */
    uint64_t skin_revision; /* Retained skeleton geometry / Номер сетки. */
    size_t skin_uploads; /* Full uploads / Полные загрузки. */
    size_t skin_draws;   /* Palette draws / Показы с матрицами. */
    GLint skin_wire;     /* Unlit edge pass / Рёбра без освещения. */
    size_t palette_uploads; /* Changed palettes / Загрузки поз. */
    size_t palette_bones;   /* Valid uniform prefix / Число загруженных костей. */
    GLfloat palette[FVM_SKIN_BONES][FVM_SKIN_GL_ROWS][4]; /* Linked program state / Матрицы программы. */
    GLint skin_palette;  /* Joint transforms / Преобразования суставов. */
    GLint skin_rows;     /* Camera axes / Оси камеры. */
    GLint skin_viewport; /* Projection / Проекция. */
    GLuint program;     /* Fixed shader / Постоянный шейдер. */
    GLint rows_uniform, viewport_uniform, wire_uniform; /* Linked locations / Адреса uniform. */
    GLuint array;       /* Vertex format / Формат вершин. */
    GLuint buffer;      /* Model geometry / Геометрия модели. */
    GLuint edges;       /* Edge index buffer / Индексы рёбер. */
    size_t edge_corners; /* Reusable index capacity in corners / Ёмкость по углам. */
    GLuint framebuffer; /* Private color and depth / Свой цвет и глубина. */
    GLuint color;       /* RGBA8 texture / Текстура RGBA8. */
    GLuint depth;       /* D24 on demand / D24 по требованию. */
    FvmPreviewVertex *shadow; /* Exact cached geometry / Точная копия геометрии. */
    uint64_t revision;  /* Immutable ticket or zero / Номер или ноль. */
    size_t geometry_uploads; /* Diagnostic upload count / Число загрузок. */
    size_t count;       /* Cached corner count / Число углов. */
    unsigned int width; /* Allocated width / Ширина. */
    unsigned int height;/* Allocated height / Высота. */
    size_t readback_pixels; /* Last successful transfer / Пиксели последнего чтения. */
    size_t cpu_flip_rows; /* Rows exchanged in pairs on CPU / Строки, переставленные CPU. */
};


/* EN: Delete all names in the active context, or abandon them on context loss.
 * RU: Удалить имена в активном контексте или сбросить при его потере. */
void fvm_gles_preview_release(const FvmGl *gl, FvmGlesPreview &cache);


/* EN: Draw one checked model and read color into caller-owned scratch.
 * Null pixels requires null region and keeps the full RGBA image on GPU.
 * A borrowed color name is attached only for this draw, without readback.
 * RU: Вывести проверенную модель и прочитать цвет в память вызывающего.
 * При pixels == null нужен region == null, полный результат остаётся на GPU.
 * Заимствованная текстура подключается на один вызов без чтения. */
bool fvm_gles_preview_draw(const FvmGl *gl, FvmGlesPreview &cache,
    const FvmPreviewVertex *vertices, size_t count, const FvmPreviewCamera &camera,
    unsigned int width, unsigned int height, bool transparent, unsigned char *pixels, bool wire = false,
    const FvmPreviewRect *region = 0, uint64_t revision = 0, GLuint borrowed = 0, const FvmBitmapSkin *skin = 0);
#endif
