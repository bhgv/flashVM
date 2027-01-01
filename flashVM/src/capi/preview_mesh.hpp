/* Copyright (c) 2026 bhgv
 * EN: Fixed-shader model preview data shared by the AVM2 adapter and GLES.
 * RU: Данные просмотра модели с фиксированным шейдером для AVM2 и GLES.
 */
#ifndef FVM_PREVIEW_MESH_HPP
#define FVM_PREVIEW_MESH_HPP
#include <stddef.h>
#include <stdint.h>

/* EN: Six GLsizei edge indices per face. Point maps reserve UINT32_MAX.
 * RU: Шесть индексов рёбер GLsizei на грань. UINT32_MAX служит признаком пустого слота. */
#define FVM_PREVIEW_EMPTY_POINT (static_cast<uint32_t>(-1))
#define FVM_PREVIEW_POINTS FVM_PREVIEW_EMPTY_POINT
#define FVM_PREVIEW_FACES ((FVM_PREVIEW_POINTS >> 1) / 6U)
#define FVM_PREVIEW_RADIUS 3.0 /* Camera at z=4, near plane at w=1 / Ближняя плоскость. */
#define FVM_PREVIEW_ANGLE 3600.0 /* Absolute angle in degrees / Модуль угла в градусах. */
#define FVM_PREVIEW_ZOOM 1024.0 /* Radius in pixels / Радиус в пикселях. */
#define FVM_PREVIEW_CENTRE 4096.0 /* Maximum centre offset in pixels / Смещение центра. */

struct FVM_GraphicsDevice;
struct FvmBitmapSkin;


/* EN: Expanded corners retain independent normals and RGB (0..255).
 * RU: Углы грани сохраняют отдельные нормали и RGB (0..255). */
struct FvmPreviewVertex
{
    float position[3]; /* Model XYZ / Координаты модели. */
    float normal[3];   /* Unit normal or zero / Нормаль или ноль. */
    float color[3];    /* Unlit RGB / Цвет без освещения. */
};


/* EN: One shared input point's projected coordinates for native admission.
 * RU: Спроецированные координаты одной общей вершины для нативного допуска. */
struct FvmPreviewProjected
{
    double values[3]; /* XY and reciprocal-depth / XY и обратная глубина. */
};


/* EN: Camera rotation rows and viewport geometry derived from checked angles.
 * RU: Строки вращения камеры и геометрия окна из проверенных углов. */
struct FvmPreviewCamera
{
    float rows[3][4]; /* XYZ rotation, padding / Вращение и дополнение. */
    float size;       /* Camera scale in pixels / Масштаб в пикселях. */
    float x;          /* Horizontal centre in pixels / Центр по X. */
    float y;          /* Vertical centre in pixels / Центр по Y. */
};


/* EN: Conservative clipped readback bounds, top-down and half-open.
 * RU: Консервативная отсечённая область чтения, сверху вниз, полуинтервал. */
struct FvmPreviewRect
{
    unsigned int left;   /* First column / Начальный столбец. */
    unsigned int top;    /* First row / Начальная строка. */
    unsigned int right;  /* Exclusive column / Конечный столбец. */
    unsigned int bottom; /* Exclusive row / Конечная строка. */
};


/* EN: Try the fixed GLES preview on the current device. Borrow validated
 * geometry until return. A nonzero revision identifies immutable geometry
 * within the owning VM context; zero compares exact copied bytes. Write only
 * a complete top-down RGBA image; no depth transfer. Region bounds all
 * fragments, NULL reads the whole target. The trusted region also restricts
 * clear and rasterization; empty regions complete without GPU draw or transfer.
 * False requests CPU.
 * RU: Попытаться вывести модель GLES. Проверенные вершины заимствуются на
 * вызов, ненулевой revision обозначает неизменные вершины контекста; ноль включает
 * точное сравнение байтов. Записать полный RGBA сверху вниз без
 * чтения глубины. Region ограничивает все фрагменты, NULL читает всю цель.
 * Область ограничивает очистку и растеризацию; пустая область не требует
 * вывода GPU или передачи пикселей.
 * False означает повтор на CPU. */
bool fvm_graphics_preview(FVM_GraphicsDevice *device,
    const FvmPreviewVertex *vertices, size_t count, const FvmPreviewCamera &camera,
    unsigned int width, unsigned int height, bool transparent, unsigned char *pixels, bool wire = false,
    const FvmPreviewRect *region = 0, uint64_t revision = 0, const FvmBitmapSkin *skin = 0);
#endif
