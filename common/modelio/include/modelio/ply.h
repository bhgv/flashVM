/* Copyright (c) 2026 bhgv
 * EN: Memory-only PLY polygon and point-cloud exchange, independent of graphics.
 * RU: Обмен полигонами и облаками точек PLY в памяти, независимо от графики.
 */
#ifndef MODELIO_PLY_H
#define MODELIO_PLY_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum modelio_ply_status {
    MODELIO_PLY_OK = 0,     /* Result transferred / Результат передан. */
    MODELIO_PLY_ARGUMENT,   /* Missing required pointer / Нет указателя. */
    MODELIO_PLY_MALFORMED,  /* Invalid grammar, value or range / Ошибка данных. */
    MODELIO_PLY_LIMIT,      /* Logical memory cap / Лимит памяти. */
    MODELIO_PLY_MEMORY,     /* Allocation failure / Отказ выделения. */
    MODELIO_PLY_UNSUPPORTED /* Unadmitted schema / Неподдержанная схема. */
} modelio_ply_status;

typedef enum modelio_ply_encoding {
    MODELIO_PLY_ASCII = 0, /* Canonical decimal text / Десятичный текст. */
    MODELIO_PLY_BINARY_LE, /* Binary little-endian / Binary LE. */
    MODELIO_PLY_BINARY_BE  /* Binary big-endian / Binary BE. */
} modelio_ply_encoding;

/* EN/RU: Presence of independent optional attributes / Наличие независимых атрибутов. */
#define MODELIO_PLY_NORMALS 1u /* Complete nx/ny/nz / Полная нормаль. */
#define MODELIO_PLY_RGB 2u     /* Complete red/green/blue / Полный RGB. */
#define MODELIO_PLY_ALPHA 4u   /* Explicit alpha alongside RGB / Явная alpha с RGB. */
#define MODELIO_PLY_UV 8u      /* Complete vertex UV / Полные UV вершин. */
#define MODELIO_PLY_CORNER_UV 16u /* UV pair per face corner / Пара UV на угол грани. */
#define MODELIO_PLY_EDGE_RGB 32u /* Complete edge RGB / Полный RGB ребра. */
#define MODELIO_PLY_EDGE_ALPHA 64u /* Explicit edge alpha / Явная alpha ребра. */
#define MODELIO_PLY_FACE_NORMALS 128u /* Complete face normal / Полная нормаль грани. */
#define MODELIO_PLY_FACE_RGB 256u /* Complete face RGB / Полный RGB грани. */
#define MODELIO_PLY_FACE_ALPHA 512u /* Explicit face alpha with RGB / Явная alpha грани. */

typedef struct modelio_ply_vertex {
    float position[3];    /* XYZ, finite binary32 storage / Конечные XYZ float. */
    float normal[3];      /* Unnormalized; zero if absent / Без нормализации, ноль при отсутствии. */
    unsigned char rgba[4]; /* Straight RGBA8, white if absent / Прямой RGBA8, белый при отсутствии. */
    float uv[2]; /* Finite UV, zero if absent / Конечные UV, ноль при отсутствии. */
} modelio_ply_vertex;

typedef struct modelio_ply_face {
    size_t first_index; /* Offset into packed indices / Смещение в массиве индексов. */
    size_t index_count; /* Polygon, not triangulated / Многоугольник без триангуляции. */
    float normal[3]; /* Unnormalized, zero if absent / Без нормализации, ноль при отсутствии. */
    unsigned char rgba[4]; /* Straight RGBA8, white if absent / Прямой RGBA8, белый при отсутствии. */
} modelio_ply_face;

/* EN: Explicit two-endpoint edge, independent of polygon topology.
 * RU: Явное ребро с двумя концами независимо от полигонов. */
typedef struct modelio_ply_edge {
    size_t vertex[2]; /* Zero-based endpoint indices / Индексы концов с нуля. */
    unsigned char rgba[4]; /* Straight RGBA8, white if absent / Прямой RGBA8, белый по умолчанию. */
} modelio_ply_edge;

typedef struct modelio_ply_mesh {
    modelio_ply_vertex *vertices; /* Owned vertex array / Собственный массив вершин. */
    size_t vertex_count;          /* Points or polygon vertices / Точки или вершины. */
    modelio_ply_face *faces;      /* Owned face array / Собственный массив граней. */
    size_t face_count;            /* Zero for point cloud / Ноль у облака точек. */
    size_t *indices;              /* Packed zero-based indices / Плотные индексы с нуля. */
    size_t index_count;           /* Total polygon corners / Общее число углов. */
    unsigned attributes;         /* MODELIO_PLY_* flags / Флаги атрибутов. */
    float *corner_uv; /* Owned 2*index_count UV scalars or NULL / Собственные 2*index_count UV или NULL. */
    modelio_ply_edge *edges; /* Owned explicit edge array / Собственный массив рёбер. */
    size_t edge_count; /* Zero when absent / Ноль при отсутствии. */
} modelio_ply_mesh;


/* EN: Decode stable borrowed PLY 1.0 bytes: ASCII, binary LE or BE, admitted
 * vertex schema, optional polygon faces with independent normals/RGBA and explicit colored edges. max_mesh_bytes includes public
 * mesh and all retained arrays, excluding input and fixed scratch. Output
 * unchanged on any failure. No I/O, triangulation or renderer. Caller owns
 * successful result and must release it with modelio_ply_free.
 * RU: Прочитать стабильные заимствованные байты PLY 1.0: ASCII, binary LE
 * или BE, допустимую схему вершин, необязательные многоугольники с нормалями/RGBA и цветные рёбра.
 * max_mesh_bytes включает структуру и все массивы, без входа и постоянной
 * рабочей памяти. При ошибке результат неизменен. Без I/O, триангуляции
 * и рендерера. Результат принадлежит вызывающему, освободить modelio_ply_free. */
modelio_ply_status modelio_ply_decode(const void *data, size_t size,
    size_t max_mesh_bytes, modelio_ply_mesh **out);


/* EN: Encode stable borrowed mesh arrays into canonical PLY 1.0, using
 * float32 geometry, optional normals/RGBA/vertex UV and independent corner
 * UV, uint32 face list counts and indices, independent face normals/RGBA, uint32 edge endpoints and optional edge RGBA8.
 * max_bytes bounds exact output allocation; no terminal NUL. No I/O.
 * On failure both outputs unchanged. Caller releases bytes with
 * modelio_ply_free_bytes. Binary export requires IEEE binary32 host floats.
 * RU: Записать стабильные заимствованные массивы в канонический PLY 1.0:
 * геометрия float32, необязательные нормали/RGBA/UV вершин и углов, размеры списков и индексы
 * uint32; независимые нормали/RGBA граней, концы рёбер uint32 и необязательный RGBA8. max_bytes ограничивает точное выделение без NUL. Без I/O.
 * При ошибке оба результата неизменны. Освободить modelio_ply_free_bytes.
 * Binary требует float IEEE binary32 на хосте. */
modelio_ply_status modelio_ply_encode(const modelio_ply_mesh *mesh,
    modelio_ply_encoding encoding, size_t max_bytes, void **out, size_t *out_size);


/* EN/RU: Release encoded bytes or NULL / Освободить байты или NULL. */
void modelio_ply_free_bytes(void *bytes);


/* EN/RU: Release a decoded mesh or NULL / Освободить результат или NULL. */
void modelio_ply_free(modelio_ply_mesh *mesh);

#ifdef __cplusplus
}
#endif
#endif
