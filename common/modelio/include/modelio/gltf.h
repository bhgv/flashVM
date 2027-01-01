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

/* EN: Create one independently owned static instance in world coordinates
 * using a finite, invertible column-major affine matrix (e.g. scene node.world).
 * Transform NORMAL by inverse-transpose and renormalize; reverse each triangle
 * winding on reflection, keep UV and material references. Zero absent fields.
 * max_bytes bounds output struct/vertices/indices, not borrowed source/matrix.
 * Source arrays remain stable and untouched; out unchanged on failure.
 * No skin, morph, animation, scene merge, I/O or texture evaluation.
 * RU: Создать независимый статический экземпляр в мировых координатах
 * конечной обратимой affine-матрицей по столбцам (например node.world).
 * NORMAL — обратная транспонированная с нормированием; при отражении
 * обратить обход треугольников, сохранить UV и ссылки материала. Отсутствующие
 * поля обнулить. max_bytes — структура/вершины/индексы выхода без входа.
 * Стабильные входы и выход при отказе не меняются. Без skin, morph, анимации,
 * слияния сцены, I/O и вычисления текстур. */
modelio_glb_status modelio_gltf_bake_mesh(const modelio_gltf_mesh *source,
    const float matrix[16], size_t max_bytes, modelio_gltf_mesh **out);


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

/* EN: One draw range in the merged scene, with global vertex indices.
 * RU: Диапазон вывода объединённой сцены, глобальные индексы вершин. */
typedef struct modelio_gltf_draw_range {
    size_t node_index, mesh_index, primitive_index; /* Original identities / Исходные индексы. */
    size_t first_vertex, vertex_count; /* Contiguous vertex slice / Диапазон вершин. */
    size_t first_index, index_count; /* Contiguous index slice / Диапазон индексов. */
    unsigned has_normals, has_texcoords; /* Attributes valid in this range / Наличие атрибутов. */
    unsigned has_material; /* Material reference present / Наличие материала. */
    size_t material_index; /* Original reference or zero / Индекс или ноль. */
} modelio_gltf_draw_range;

typedef struct modelio_gltf_scene_geometry {
    size_t scene_index; /* Resolved selector / Выбранная сцена. */
    size_t vertex_count, index_count, range_count; /* Exact array counts / Размеры массивов. */
    modelio_gltf_vertex *vertices; /* Owned world-space vertices / Мировые вершины. */
    size_t *indices; /* Owned global triangles / Глобальные треугольники. */
    modelio_gltf_draw_range *ranges; /* Owned draw ranges / Диапазоны вывода. */
} modelio_gltf_scene_geometry;

/* EN: Merge reachable static GLB primitives in breadth-first node and
 * primitive order, retaining distinct instances and material references.
 * Parse once; bake affine positions, normalized normals and reflected winding;
 * rebase triangle indices. max_bytes bounds peak parser, hierarchy, output
 * and temporary primitive storage. Trusted host data, no I/O, textures or
 * animation. Independent owned result, unchanged on failure.
 * RU: Объединить достижимые статические примитивы GLB в порядке обхода в
 * ширину и примитивов; отдельные экземпляры и ссылки материалов сохранены.
 * Один разбор, affine-позиции, нормали, отражённый обход и новые индексы.
 * max_bytes ограничивает пик парсера, иерархии, выхода и рабочих примитивов.
 * Доверенный вход, без I/O, текстур и анимации. Независимый владеющий выход,
 * при отказе не изменяется. */
modelio_glb_status modelio_gltf_decode_scene_geometry(const void *data, size_t size,
    size_t scene_index, size_t max_bytes, modelio_gltf_scene_geometry **out);

/* EN/RU: Release merged geometry or NULL / Освободить геометрию или NULL. */
void modelio_gltf_scene_geometry_free(modelio_gltf_scene_geometry *geometry);


/* EN: Core linear baseColorFactor, white when absent.
 * RU: Линейный baseColorFactor, по умолчанию белый. */
typedef struct modelio_gltf_base_color {
    float rgba[4]; /* Linear RGBA in [0,1] / Линейный RGBA в [0,1]. */
} modelio_gltf_base_color;


/* EN: Caller-owned pair with independent arrays in draw order.
 * RU: Пара вызывающего с собственными массивами в порядке рисования. */
typedef struct modelio_gltf_colored_scene {
    modelio_gltf_scene_geometry *geometry; /* Owned geometry / Владение геометрией. */
    modelio_gltf_base_color *colors;       /* One per range / По одному на диапазон. */
} modelio_gltf_colored_scene;


/* EN: Decode borrowed data of size bytes for scene_index as above. Also
 * validate core materials and count the color array against max_bytes.
 * Replace out only on success. No texture reads. Free before reusing out.
 * RU: Декодировать сцену scene_index из заимствованных size байт data как
 * выше. Проверить материалы и учесть цвета в max_bytes. Записать out только
 * при успехе. Без чтения текстур. Перед повторным вызовом освободить out. */
modelio_glb_status modelio_gltf_decode_scene_colors(const void *data, size_t size,
    size_t scene_index, size_t max_bytes, modelio_gltf_colored_scene *out);


/* EN: Free both arrays and clear scene. Accept NULL or zero initialization.
 * RU: Освободить обе части и обнулить scene. Допустим NULL или нулевой вход. */
void modelio_gltf_colored_scene_free(modelio_gltf_colored_scene *scene);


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

/* EN: Core metallic-roughness material, not renderer state.
 * RU: Материал metallic-roughness ядра, а не состояние рендерера. */
typedef enum modelio_gltf_alpha_mode {
    MODELIO_GLTF_OPAQUE = 0,
    MODELIO_GLTF_MASK = 1,
    MODELIO_GLTF_BLEND = 2
} modelio_gltf_alpha_mode;

typedef struct modelio_gltf_texture_ref {
    size_t texture_index; /* Original index or NO_INDEX / Исходный индекс или NO_INDEX. */
    unsigned texcoord; /* TEXCOORD set index / Индекс набора TEXCOORD. */
} modelio_gltf_texture_ref;

typedef struct modelio_gltf_material {
    float base_color[4]; /* Linear RGBA factor / Линейный коэффициент RGBA. */
    float metallic, roughness; /* Unit factors / Коэффициенты [0,1]. */
    float emissive[3]; /* Linear RGB factor / Линейный коэффициент RGB. */
    float alpha_cutoff; /* Threshold for MASK / Порог MASK. */
    float normal_scale; /* Normal XY scale / Масштаб XY нормали. */
    float occlusion_strength; /* Unit strength / Сила [0,1]. */
    modelio_gltf_alpha_mode alpha_mode; /* Alpha interpretation / Режим alpha. */
    unsigned double_sided; /* Disable backface culling / Без отсечения обратных граней. */
    modelio_gltf_texture_ref base_color_texture, metallic_roughness_texture;
    modelio_gltf_texture_ref normal_texture, occlusion_texture, emissive_texture;
} modelio_gltf_material;

/* EN: Copy one explicit material (zero-based material_index) into caller
 * storage. Core glTF 2.0 defaults, factors and five texture references only;
 * no image decode, URI access, sampler acquisition or shading. All material
 * records pass strict preflight; max_bytes bounds peak parser allocations.
 * Trusted host data, out unchanged on failure.
 * RU: Скопировать один явный материал (material_index с нуля) в выход.
 * Только defaults, коэффициенты и пять ссылок на текстуры ядра glTF 2.0;
 * без декодирования изображений, URI, sampler или шейдинга. Все записи
 * материалов проходят строгую проверку; max_bytes — пик памяти парсера.
 * Доверенный вход, при отказе out неизменен.
 */
modelio_glb_status modelio_gltf_decode_material(const void *data, size_t size,
    size_t material_index, size_t max_bytes, modelio_gltf_material *out);


/* EN: Core glTF filters; AUTO preserves an unspecified filter.
 * RU: Фильтры ядра glTF; AUTO сохраняет неопределённый выбор. */
typedef enum modelio_gltf_filter {
    MODELIO_GLTF_FILTER_AUTO = 0,
    MODELIO_GLTF_FILTER_NEAREST = 9728,
    MODELIO_GLTF_FILTER_LINEAR = 9729,
    MODELIO_GLTF_FILTER_NEAREST_MIPMAP_NEAREST = 9984,
    MODELIO_GLTF_FILTER_LINEAR_MIPMAP_NEAREST = 9985,
    MODELIO_GLTF_FILTER_NEAREST_MIPMAP_LINEAR = 9986,
    MODELIO_GLTF_FILTER_LINEAR_MIPMAP_LINEAR = 9987
} modelio_gltf_filter;

/* EN: Core texture wrapping modes. RU: Режимы повторения текстуры. */
typedef enum modelio_gltf_wrap {
    MODELIO_GLTF_WRAP_REPEAT = 10497,
    MODELIO_GLTF_WRAP_CLAMP_TO_EDGE = 33071,
    MODELIO_GLTF_WRAP_MIRRORED_REPEAT = 33648
} modelio_gltf_wrap;

typedef struct modelio_gltf_texture {
    size_t image_index; /* Image or NO_INDEX / Изображение либо NO_INDEX. */
    size_t sampler_index; /* Sampler or NO_INDEX / Sampler либо NO_INDEX. */
    modelio_gltf_filter mag_filter; /* AUTO, NEAREST or LINEAR / Фильтр увеличения. */
    modelio_gltf_filter min_filter; /* AUTO or a supported filter / Фильтр уменьшения. */
    modelio_gltf_wrap wrap_s; /* Horizontal wrapping / Повтор по горизонтали. */
    modelio_gltf_wrap wrap_t; /* Vertical wrapping / Повтор по вертикали. */
} modelio_gltf_texture;

/* EN: Decode the selected static 2D core texture's image and sampler indices
 * and sampling metadata without loading any image or URI. NO_INDEX preserves
 * missing references; unspecified filtering remains AUTO and wrapping defaults
 * to REPEAT. Trusted GLB data, strict core sampler values, max_bytes bounds
 * peak parser allocation, caller-owned out unchanged on failure.
 * RU: Декодировать индексы изображения и sampler и параметры статической
 * 2D-текстуры ядра без загрузки изображения или URI. NO_INDEX сохраняет
 * отсутствие ссылки; фильтр AUTO и повтор REPEAT по умолчанию. Доверенный
 * GLB, строгие значения sampler, max_bytes — пик памяти парсера;
 * выход владельца не меняется при отказе. */
modelio_glb_status modelio_gltf_decode_texture(const void *data, size_t size,
    size_t texture_index, size_t max_bytes, modelio_gltf_texture *out);


/* EN: Declared MIME type only. RU: Только объявленный тип MIME. */
typedef enum modelio_gltf_image_type {
    MODELIO_GLTF_IMAGE_PNG,  /* image/png */
    MODELIO_GLTF_IMAGE_JPEG  /* image/jpeg */
} modelio_gltf_image_type;


/* EN: Read-only subrange of the original GLB. Keep the GLB alive and unchanged.
 * RU: Срез исходного GLB только для чтения. Храните GLB без изменений. */
typedef struct modelio_gltf_image_view {
    const unsigned char *data;      /* Borrowed encoded bytes / Заимствованные байты. */
    size_t size;                    /* Exact byteLength / Длина без выравнивания. */
    size_t buffer_view_index;       /* Original view / Исходный индекс bufferView. */
    modelio_gltf_image_type type;   /* Declared format / Объявленный формат. */
} modelio_gltf_image_view;


/* EN: Locate images[image_index] in a trusted, complete GLB of size bytes.
 * max_bytes bounds parser allocations. No copy, URI resolution, image validation
 * or decoding. The caller owns out, unchanged on failure. Synchronous, no I/O.
 * RU: Найти images[image_index] в доверенном полном GLB длиной size байт.
 * max_bytes ограничивает выделения парсера. Без копирования, открытия URI,
 * проверки и декодирования изображения. При ошибке out вызывающего остаётся
 * прежним. Выполняется синхронно без ввода-вывода. */
modelio_glb_status modelio_gltf_view_image(const void *data, size_t size,
    size_t image_index, size_t max_bytes, modelio_gltf_image_view *out);


/* EN: Core sampler metadata and encoded image for one material input.
 * A null image.data means no texture reference for this input.
 * RU: Параметры выборки и закодированное изображение для одной карты.
 * Нулевой image.data означает отсутствие ссылки на текстуру. */
typedef struct modelio_gltf_map {
    modelio_gltf_texture texture;   /* Copied sampler and indices / Параметры и индексы. */
    modelio_gltf_image_view image;  /* Borrowed encoded bytes / Заимствованные байты. */
} modelio_gltf_map;


/* EN: One owned local mesh, effective material and its five core texture inputs.
 * RU: Одна владеющая локальная сетка, материал и его пять основных карт. */
typedef struct modelio_gltf_surface {
    modelio_gltf_mesh *mesh;                /* Release with modelio_gltf_free / Освободить через modelio_gltf_free. */
    modelio_gltf_material material;          /* Explicit or default / Явный либо стандартный материал. */
    modelio_gltf_map base_color;             /* Base color and alpha / Базовый цвет и альфа. */
    modelio_gltf_map metallic_roughness;     /* Metallic and roughness / Металличность и шероховатость. */
    modelio_gltf_map normal;                 /* Normal map / Карта нормалей. */
    modelio_gltf_map occlusion;              /* Occlusion map / Карта затенения. */
    modelio_gltf_map emissive;               /* Emissive map / Карта свечения. */
} modelio_gltf_surface;


/* EN: Decode the zero-based mesh_index and primitive_index of a trusted GLB
 * (data, size bytes) and resolve all its core PBR images in one parse. Only
 * TEXCOORD_0 and embedded PNG/JPEG declarations are supported. max_bytes bounds
 * parser plus owned mesh allocations. On success free out->mesh separately and
 * keep data unchanged for the lifetime of the image spans. No I/O or pixel
 * decoding. Synchronous, independent outputs. Failure leaves out unchanged.
 * RU: По индексам mesh_index и primitive_index с нуля разобрать доверенный GLB
 * (data, size байтов) и разрешить все основные карты PBR за один раз. Только
 * TEXCOORD_0 и объявления встроенных PNG/JPEG. max_bytes ограничивает выделения
 * парсера и сетки вместе. При успехе отдельно освободить out->mesh, хранить data
 * неизменным всё время использования срезов. Без I/O или декодирования пикселей.
 * Синхронно, с независимыми выходами. При ошибке out не меняется. */
modelio_glb_status modelio_gltf_decode_surface(const void *data, size_t size,
    size_t mesh_index, size_t primitive_index, size_t max_bytes, modelio_gltf_surface *out);

#ifdef __cplusplus
}
#endif
#endif
