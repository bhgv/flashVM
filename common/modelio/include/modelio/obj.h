/* Copyright (c) 2026 bhgv
 * EN: Memory-only indexed Wavefront OBJ exchange; no filesystem or renderer.
 * RU: Индексированный обмен Wavefront OBJ в памяти; без файловой системы и рендерера.
 */
#ifndef MODELIO_OBJ_H
#define MODELIO_OBJ_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MODELIO_OBJ_NO_INDEX ((size_t)-1)

typedef enum modelio_obj_status {
    MODELIO_OBJ_OK = 0,
    MODELIO_OBJ_ARGUMENT,
    MODELIO_OBJ_MALFORMED,
    MODELIO_OBJ_LIMIT,
    MODELIO_OBJ_MEMORY,
    MODELIO_OBJ_UNSUPPORTED
} modelio_obj_status;

/* EN: Preserve the original XYZ and optional homogeneous W, without division.
 * RU: Сохранять исходные XYZ и необязательное W, без деления.
 */
typedef struct modelio_obj_position {
    float xyzw[4];
    unsigned components; /* 3 or 4 / 3 или 4. */
} modelio_obj_position;

typedef struct modelio_obj_texcoord {
    float uvw[3];
    unsigned components; /* 1..3 / от 1 до 3. */
} modelio_obj_texcoord;

typedef struct modelio_obj_normal {
    float xyz[3];
} modelio_obj_normal;

/* EN: All indices are zero-based; position is mandatory.
 * RU: Все индексы с нуля; позиция обязательна.
 */
typedef struct modelio_obj_corner {
    size_t position;
    size_t texcoord; /* MODELIO_OBJ_NO_INDEX if absent / если отсутствует. */
    size_t normal;   /* MODELIO_OBJ_NO_INDEX if absent / если отсутствует. */
} modelio_obj_corner;

typedef struct modelio_obj_face {
    size_t first_corner;
    size_t corner_count; /* Polygon, not triangulated / многоугольник без триангуляции. */
} modelio_obj_face;

/* EN: Preserve face-related OBJ directives, without opening MTL or images.
 * RU: Сохранить директивы граней, не открывая MTL и изображения.
 */
typedef enum modelio_obj_directive_kind {
    MODELIO_OBJ_OBJECT = 0,
    MODELIO_OBJ_GROUP,
    MODELIO_OBJ_SMOOTHING,
    MODELIO_OBJ_USE_MATERIAL,
    MODELIO_OBJ_MATERIAL_LIBRARY
} modelio_obj_directive_kind;

typedef struct modelio_obj_directive {
    modelio_obj_directive_kind kind;
    size_t first_face; /* Applies before this face / перед этой гранью. */
    size_t name_offset;
    size_t name_size;  /* Byte span, not NUL-terminated / диапазон без NUL. */
} modelio_obj_directive;

typedef struct modelio_obj_mesh {
    modelio_obj_position *positions;
    size_t position_count;
    modelio_obj_texcoord *texcoords;
    size_t texcoord_count;
    modelio_obj_normal *normals;
    size_t normal_count;
    modelio_obj_corner *corners;
    size_t corner_count;
    modelio_obj_face *faces;
    size_t face_count;
    modelio_obj_directive *directives;
    size_t directive_count;
    char *names;
    size_t names_size;
} modelio_obj_mesh;

/* EN: Decode a stable borrowed span in two passes. max_mesh_bytes includes
 * the public mesh struct and every retained array, not the borrowed input.
 * Transfer ownership only on success; on error *out is unchanged.
 * RU: Разобрать стабильный заимствованный диапазон в два прохода.
 * max_mesh_bytes включает структуру и все массивы, но не вход.
 * Передать владение только при успехе; при отказе *out не меняется.
 */
modelio_obj_status modelio_obj_decode(const void *data, size_t size,
    size_t max_mesh_bytes, modelio_obj_mesh **out);

/* EN: Encode a stable borrowed mesh; output max_bytes, no terminal NUL.
 * Positive canonical indices; original polygon order and directives retained.
 * RU: Записать стабильную заимствованную сетку, не более max_bytes, без NUL.
 * Канонические положительные индексы; порядок граней и директив сохраняется.
 */
modelio_obj_status modelio_obj_encode(const modelio_obj_mesh *mesh,
    size_t max_bytes, void **out, size_t *out_size);

/* EN/RU: Release only returned objects / освободить только возвращённые объекты. */
void modelio_obj_free(modelio_obj_mesh *mesh);
void modelio_obj_free_bytes(void *bytes);

#ifdef __cplusplus
}
#endif
#endif
