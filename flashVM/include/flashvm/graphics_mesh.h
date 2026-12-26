/* Copyright (c) 2026 bhgv
 * EN: Shared bounded Graphics triangle input and texture-coordinate interpolation.
 * RU: Общий ограниченный ввод треугольников Graphics и интерполяция текстурных координат.
 */
#ifndef FLASHVM_GRAPHICS_MESH_H
#define FLASHVM_GRAPHICS_MESH_H
#include "flashvm/path.h"
#include "flashvm/bitmap_paint.h"
#include "flashvm/scene3d.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_MESH_MAX_VERTICES 65536UL
#define FVM_GRAPHICS_MESH_MAX_TRIANGLES 65535UL
#define FVM_GRAPHICS_MESH_CULL_NONE 0U
#define FVM_GRAPHICS_MESH_CULL_POSITIVE 1U
#define FVM_GRAPHICS_MESH_CULL_NEGATIVE 2U
#define FVM_GRAPHICS_MESH_MAX_RASTER_WORK 33554432UL
#define FVM_GRAPHICS_MESH_MAX_PROJECT_WORK 4194304UL /* EN: Clip work limit. / RU: Предел работы отсечения. */

typedef struct FVM_GraphicsMesh FVM_GraphicsMesh;

/* EN: One copied local vertex and its normalized texture coordinates.
 * RU: Одна скопированная локальная вершина и её текстурные координаты. */
typedef struct FVM_GraphicsMeshVertex
{
    double x, y;
    double u, v, t;
    unsigned long index;
} FVM_GraphicsMeshVertex;

/* EN: Original order and signed twice-area in y-down local coordinates.
 * RU: Исходный порядок и удвоенная знаковая площадь в координатах y вниз. */
typedef struct FVM_GraphicsMeshTriangle
{
    FVM_GraphicsMeshVertex vertices[3];
    double area2;
    unsigned long source_triangle;
    unsigned int uv_components;
} FVM_GraphicsMeshTriangle;

/* EN: Inclusive coverage and barycentric texture sample. Outside -> zeros.
 * RU: Покрытие с границей и барицентрическая выборка. Вне -> нули. */
typedef struct FVM_GraphicsMeshSample
{
    double weights[3];
    double u, v, t;
    int inside;
} FVM_GraphicsMeshSample;

/* EN: Decode xy pairs, optional index triples and optional uv/uvt per vertex.
 * A null index array selects consecutive triples; non-null empty selects none.
 * Null uvt selects no texture mapping. Positive area is clockwise (y down).
 * Ignore exactly degenerate triangles; validate all supplied vertices and
 * indices, including culled triangles. On error preserve out; on success
 * caller owns a new mesh and may release the input buffers.
 * RU: Декодировать пары xy, необязательные тройки индексов и uv/uvt на вершину.
 * Null indices выбирает последовательные тройки; ненулевой пустой массив — ни одной.
 * Null uvt означает отсутствие текстурной разметки. Положительная площадь — обход
 * по часовой стрелке. Вырожденные треугольники пропускаются; все входы, даже
 * отсечённые треугольники, проверяются. Ошибка сохраняет out; при успехе
 * вызывающий владеет новым mesh и может освободить исходные буферы. */
FVM_API FVM_Result fvm_graphics_mesh_build(const double *vertices, size_t coordinate_count,
                                          const long *indices, size_t index_count,
                                          const double *uvt, size_t uvt_count,
                                          unsigned int culling, unsigned int swf_version,
                                          FVM_GraphicsMesh **out);

FVM_API void fvm_graphics_mesh_destroy(FVM_GraphicsMesh *mesh);
FVM_API size_t fvm_graphics_mesh_count(const FVM_GraphicsMesh *mesh);
FVM_API FVM_Result fvm_graphics_mesh_get(const FVM_GraphicsMesh *mesh, size_t triangle,
                                        FVM_GraphicsMeshTriangle *out);

/* EN: Query inclusive coverage. UV uses affine weights; UVT uses
 * weighted u*t and v*t divided by weighted t. No texture filtering.
 * RU: Проверить покрытие с границей. UV использует аффинные веса;
 * UVT — взвешенные u*t и v*t, делённые на взвешенное t. Без фильтрации. */
FVM_API FVM_Result fvm_graphics_mesh_sample(const FVM_GraphicsMesh *mesh, size_t triangle,
                                           double x, double y, FVM_GraphicsMeshSample *out);

/* EN: Return an owned positive-winding contour for each admitted triangle.
 * Useful for a solid union/mask; not per-triangle alpha compositing.
 * RU: Вернуть собственный контур положительного обхода для каждого треугольника.
 * Для одноцветного объединения/маски, не покомпонентной альфа-композиции. */
FVM_API FVM_Result fvm_graphics_mesh_outline(const FVM_GraphicsMesh *mesh, FVM_Path **out);

/* EN: Draw in device pixels, clipped to dst. If bitmap is non-null, use
 * normalized UV/UVT and its sampling/color parameters (not its matrix).
 * Single pixel-center top-left coverage; source order, straight-alpha over.
 * Stage all writes and enforce max_work candidate pixels before rendering.
 * RU: Рисовать в пикселях устройства с отсечением по dst. При bitmap
 * использовать UV/UVT и его семплирование/цвет (не матрицу).
 * Покрытие по центру пикселя с правилом top-left; порядок источника, RGBA over.
 * Запись транзакционная, max_work ограничивает число проверяемых пикселей. */
FVM_API FVM_Result fvm_graphics_mesh_draw(const FVM_GraphicsMesh *mesh, FVM_RasterSurface *dst,
                                         FVM_RasterColor solid, const FVM_BitmapPaint *bitmap,
                                         unsigned long max_work);

/* EN: Copy mesh after a finite bounded affine transformation of x/y.
 * Preserve UVT, indices and source order; do not reapply local culling.
 * Discard exactly degenerate transformed triangles. Errors preserve out.
 * RU: Скопировать mesh после конечного ограниченного affine для x/y.
 * Сохранить UVT, индексы и порядок; не повторять локальный culling.
 * Пропустить точно вырожденные треугольники. Ошибка сохраняет out. */
FVM_API FVM_Result fvm_graphics_mesh_copy_affine(const FVM_GraphicsMesh *mesh,
                                                  const FVM_Affine *matrix, FVM_GraphicsMesh **out);

/* EN: Project an existing locally culled mesh into device pixels. Clip each
 * triangle against positive homogeneous depth and the four viewport planes
 * before dividing; compose its UV/UVT weight with reciprocal world depth.
 * Source order and source triangle IDs survive; clipped polygons emit a fan.
 * On failure leave out untouched; on success caller owns the new mesh.
 * RU: Проецировать локально отсечённый mesh в пиксели устройства. До деления
 * отсечь каждый треугольник по положительной однородной глубине и четырём
 * плоскостям viewport; объединить вес UV/UVT с обратной мировой глубиной.
 * Порядок и ID исходных треугольников сохраняются; многоугольник даёт веер.
 * При ошибке out не меняется; при успехе вызывающий владеет новым mesh. */
FVM_API FVM_Result fvm_graphics_mesh_project_device(const FVM_GraphicsMesh *mesh,
    const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device, const FVM_PathBounds *viewport,
    double near_depth, unsigned long max_work, FVM_GraphicsMesh **out);


/* [GC:] EN: Snapshot validated triangles and current paint into a clip.
 * Empty meshes are no-ops; reset the active part, preserve the pen cursor.
 * RU: Скопировать проверенные треугольники и текущий стиль в клип.
 * Пустой mesh ничего не меняет; сбросить активную часть, сохранить курсор. */
FVM_API FVM_Result fvm_graphics_clip_append_mesh(FVM_Context *context, FVM_Object *clip,
                                                  const FVM_GraphicsMesh *mesh);

/* [GC:] EN: Validate typed numeric inputs then publish one retained mesh.
 * RU: Проверить численный типизированный ввод и опубликовать один mesh. */
FVM_API FVM_Result fvm_graphics_clip_draw_triangles(FVM_Context *context, FVM_Object *clip,
    const double *vertices, size_t coordinate_count, const long *indices, size_t index_count,
    const double *uvt, size_t uvt_count, unsigned int culling, unsigned int swf_version);

#ifdef __cplusplus
}
#endif
#endif
