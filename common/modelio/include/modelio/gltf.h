/* Copyright (c) 2026 bhgv
 * EN: Host-side extraction of one embedded GLB triangle primitive.
 * RU: Извлечение одного встроенного треугольного примитива GLB на хосте.
 */
#ifndef MODELIO_GLTF_H
#define MODELIO_GLTF_H
#include "glb.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct modelio_gltf_vertex {
    float position[3]; /* Local XYZ / Локальные XYZ. */
    float normal[3]; /* Local normal or zero / Локальная нормаль или ноль. */
    float texcoord[2]; /* TEXCOORD_0 or zero / TEXCOORD_0 или ноль. */
} modelio_gltf_vertex;

typedef struct modelio_gltf_mesh {
    modelio_gltf_vertex *vertices; /* Owned array / Владеющий массив. */
    size_t *indices; /* Owned triples / Владеющий массив троек. */
    size_t vertex_count; /* Number of vertices / Число вершин. */
    size_t index_count; /* Number of indices / Число индексов. */
    unsigned has_normals; /* NORMAL present / Есть NORMAL. */
    unsigned has_texcoords; /* TEXCOORD_0 present / Есть TEXCOORD_0. */
    unsigned has_material; /* Material reference present / Есть ссылка на материал. */
    size_t material_index; /* Reference, not decoded material / Индекс, не декодированный материал. */
} modelio_gltf_mesh;

/* EN: Extract selected mesh/primitive indices (zero-based) from exact GLB data.
 * max_bytes bounds peak live allocations made by this call, including parser
 * allocation bookkeeping (not allocator overhead or borrowed input).
 * Trusted host data only: no URI access, scene evaluation or complete schema
 * validation. Supports float32 POSITION, optional NORMAL/TEXCOORD_0, packed
 * unsigned indices or generated triples. Result unchanged on error.
 * RU: Извлечь mesh/primitive (индексы с нуля) из точного буфера GLB.
 * max_bytes ограничивает пик живых выделений вызова с учётом служебных
 * заголовков парсера (без накладных расходов malloc и входа).
 * Только доверенные данные хоста: без доступа к URI, вычисления сцены и
 * полной проверки схемы. float32 POSITION, необязательные NORMAL/TEXCOORD_0,
 * упакованные беззнаковые индексы либо генерируемые тройки.
 * При ошибке результат не меняется.
 */
modelio_glb_status modelio_gltf_decode_primitive(const void *data, size_t size,
    size_t mesh_index, size_t primitive_index, size_t max_bytes,
    modelio_gltf_mesh **out);

/* EN: Export one standalone indexed triangle mesh to GLB 2.0 in one exact
 * output allocation bounded by max_bytes. Caller retains stable mesh/arrays;
 * material references are rejected (no material definition supplied).
 * Optional normal/UV flags select attributes; coordinates and index order
 * preserved, POSITION min/max emitted, smallest legal index width chosen.
 * Result owned (modelio_glb_free_bytes); both outputs unchanged on failure.
 * RU: Записать самостоятельную индексированную треугольную сетку в GLB 2.0
 * одним точным выделением с пределом max_bytes. Стабильная сетка/массивы
 * остаются у вызывающего; ссылка на материал отклоняется (нет определения).
 * Флаги normal/UV выбирают атрибуты; координаты и порядок индексов сохранены,
 * min/max POSITION записаны, разрядность индексов минимально допустимая.
 * Выход владеющий (modelio_glb_free_bytes); при ошибке оба неизменны.
 */
modelio_glb_status modelio_gltf_encode_mesh(const modelio_gltf_mesh *mesh,
    size_t max_bytes, void **out, size_t *out_size);

/* EN/RU: Free owned mesh or NULL / Освободить владеющую сетку или NULL. */
void modelio_gltf_free(modelio_gltf_mesh *mesh);

#define MODELIO_GLTF_NO_INDEX ((size_t)-1) /* Missing reference or default selector / Нет ссылки или выбор по умолчанию. */


/* EN: Static node metadata, in breadth-first order, independent of input.
 * RU: Метаданные статического узла в порядке обхода в ширину, без входа. */
typedef struct modelio_gltf_scene_node {
    size_t node_index; /* Original glTF node index / Исходный индекс узла. */
    size_t parent; /* Index in output nodes, or NO_INDEX / Индекс в выходе или NO_INDEX. */
    size_t mesh_index; /* Original mesh index, or NO_INDEX / Индекс меша или NO_INDEX. */
    size_t primitive_count; /* Number of mesh primitive references / Число примитивов меша. */
    size_t camera_index; /* Original camera index, or NO_INDEX / Индекс камеры или NO_INDEX. */
    float local[16]; /* Column-major local matrix / Локальная матрица по столбцам. */
    float world[16]; /* Column-major parent * local / Мировая матрица parent * local. */
} modelio_gltf_scene_node;


/* EN: Owned selected static scene metadata. No retained JSON or mesh bytes.
 * RU: Владеющие метаданные выбранной статической сцены, без JSON/мешей. */
typedef struct modelio_gltf_scene {
    size_t scene_index; /* Resolved zero-based scene selector / Индекс выбранной сцены. */
    size_t node_count; /* Number of reachable nodes / Число достижимых узлов. */
    modelio_gltf_scene_node *nodes; /* Owned array, NULL if empty / Владеющий массив или NULL. */
} modelio_gltf_scene;


/* EN: Read a selected GLB scene, or its explicitly declared default when
 * scene_index == NO_INDEX. Parent precedes child, root/child order preserved
 * within breadth-first traversal. Local affine matrix or TRS, checked finite
 * world matrices; references only (no mesh/material/camera data or animation).
 * Trusted host data, no I/O. max_bytes bounds peak parser+walk+result bytes;
 * result unchanged on failure, caller frees with modelio_gltf_scene_free.
 * RU: Прочитать сцену GLB либо явно объявленную default при NO_INDEX.
 * Родитель раньше потомка, порядок корней/детей сохранён в обходе в ширину.
 * Локальная affine-матрица или TRS, конечные мировые матрицы; только ссылки,
 * без мешей/материалов/данных камер/анимации. Доверенный вход, без I/O.
 * max_bytes — пик parser+обход+результат. При отказе выход неизменен.
 * Освободить через modelio_gltf_scene_free. */
modelio_glb_status modelio_gltf_decode_scene(const void *data, size_t size,
    size_t scene_index, size_t max_bytes, modelio_gltf_scene **out);


/* EN: Release owned static scene or NULL. RU: Освободить сцену или NULL. */
void modelio_gltf_scene_free(modelio_gltf_scene *scene);

/* EN: Camera projection kind / RU: Вид проекции камеры. */
typedef enum modelio_gltf_camera_kind {
    MODELIO_GLTF_PERSPECTIVE = 1,
    MODELIO_GLTF_ORTHOGRAPHIC = 2
} modelio_gltf_camera_kind;

typedef struct modelio_gltf_camera {
    modelio_gltf_camera_kind kind; /* Projection / Проекция. */
    unsigned has_aspect_ratio; /* Explicit aspect for perspective / Явное отношение сторон. */
    unsigned has_zfar; /* Finite far plane / Конечная дальняя плоскость. */
    float znear, zfar; /* Clipping distances / Расстояния плоскостей отсечения. */
    float aspect_ratio, yfov; /* Perspective ratio and radians / Перспектива и радианы. */
    float xmag, ymag; /* Orthographic half extents / Полуразмеры ортопроекции. */
} modelio_gltf_camera;

/* EN: Copy the selected camera from trusted GLB into caller storage; no
 * retained metadata. All camera records pass strict field preflight.
 * max_bytes bounds peak parser allocations; out unchanged on failure.
 * RU: Скопировать выбранную камеру GLB в память вызывающего; без удержания
 * метаданных. Все записи камер проходят строгую проверку полей.
 * max_bytes ограничивает пик выделений парсера; при ошибке out неизменен. */
modelio_glb_status modelio_gltf_decode_camera(const void *data, size_t size,
    size_t camera_index, size_t max_bytes, modelio_gltf_camera *out);

/* EN: Construct a column-major right-handed projection, clip depth [-1,+1],
 * camera looks along -Z. Use viewport_aspect only if perspective has no
 * explicit ratio. Requires a usable yfov < pi, checks finite float results.
 * On failure leave all sixteen output elements unchanged.
 * RU: Правосторонняя проекция по столбцам, глубина clip [-1,+1], взгляд -Z.
 * viewport_aspect используется только без явного отношения сторон.
 * Требуется yfov < pi, проверка конечности float. При отказе 16 элементов
 * неизменны. */
modelio_glb_status modelio_gltf_camera_projection(const modelio_gltf_camera *camera,
    float viewport_aspect, float out[16]);

#ifdef __cplusplus
}
#endif
#endif
