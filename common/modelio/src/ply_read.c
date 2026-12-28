/* Copyright (c) 2026 bhgv
 * EN: Two-pass PLY point/mesh decode with exact retained-memory accounting.
 * RU: Двухпроходное чтение PLY точек/полигонов с точным учётом памяти.
 */
#include "ply_private.h"
#include <stdlib.h>
#include <string.h>


/* EN: Current vertex values in declared field order. Defaults are stored
 * identically in all encodings; optional flags belong to the schema.
 * RU: Значения вершины в объявленном порядке. Defaults одинаковы во всех
 * кодировках; необязательные флаги принадлежат схеме. */
static int vertex(PlyCursor *cursor, const PlySchema *schema, modelio_ply_vertex *out)
{
    unsigned i;
    memset(out, 0, sizeof(*out));
    memset(out->rgba, 255, sizeof(out->rgba));
    for (i = 0; i < schema->field_count; ++i) {
        const PlyField *field = &schema->fields[i];
        if (field->property <= PLY_Z) {
            if (!modelio_ply_real(cursor, field->scalar, &out->position[field->property])) {
                return 0;
            }
        } else if (field->property <= PLY_NZ) {
            if (!modelio_ply_real(cursor, field->scalar, &out->normal[field->property - PLY_NX])) {
                return 0;
            }
        } else if (field->property >= PLY_U) {
            if (!modelio_ply_real(cursor, field->scalar, &out->uv[field->property - PLY_U])) {
                return 0;
            }
        } else {
            size_t value;
            if (!modelio_ply_integer(cursor, field->scalar, &value)) {
                return 0;
            }
            out->rgba[field->property - PLY_R] = (unsigned char)value;
        }
    }
    return 1;
}


/* EN: Read one bounded list of indices, optionally into caller-owned staging.
 * RU: Прочитать ограниченный список индексов, при наличии — во временный массив. */
static modelio_ply_status polygon_indices(PlyCursor *cursor, const PlySchema *schema,
    size_t max, size_t *dest, size_t *out_count)
{
    size_t count, j;
    if (!modelio_ply_integer(cursor, schema->face_count_type, &count) || count < 3u) {
        return MODELIO_PLY_MALFORMED;
    }
    if (count > max) {
        return MODELIO_PLY_LIMIT;
    }
    for (j = 0; j < count; ++j) {
        size_t value;
        if (!modelio_ply_integer(cursor, schema->face_index_type, &value) || value >= schema->vertices) {
            return MODELIO_PLY_MALFORMED;
        }
        if (dest) {
            dest[j] = value;
        }
    }
    *out_count = count;
    return MODELIO_PLY_OK;
}


/* EN: Read UV pairs; the wire count is scalar count, not corner count.
 * RU: Прочитать пары UV; размер списка в скалярах, а не в углах. */
static modelio_ply_status polygon_uv(PlyCursor *cursor, const PlySchema *schema,
    size_t max, float *dest, size_t *out_count)
{
    size_t size, j;
    if (!modelio_ply_integer(cursor, schema->face_uv_count_type, &size) ||
        size < 6u || size % 2u) {
        return MODELIO_PLY_MALFORMED;
    }
    if (size / 2u > max) {
        return MODELIO_PLY_LIMIT;
    }
    for (j = 0; j < size; ++j) {
        float value;
        if (!modelio_ply_real(cursor, schema->face_uv_scalar, &value)) {
            return MODELIO_PLY_MALFORMED;
        }
        if (dest) {
            dest[j] = value;
        }
    }
    *out_count = size / 2u;
    return MODELIO_PLY_OK;
}


/* EN: Parse edge rows in declared scalar order. Both endpoints must be
 * nonnegative and refer to a declared vertex; preserve loops and duplicates.
 * In pass one target is NULL; in pass two the exact edge array is allocated.
 * RU: Разобрать рёбра в объявленном порядке. Концы неотрицательны и ссылаются
 * на вершины; петли и дубликаты сохраняются. target=NULL при первом проходе,
 * при втором массив выделен точно. */
static modelio_ply_status edges(PlyCursor *cursor, const PlySchema *schema,
    modelio_ply_mesh *target)
{
    size_t i;
    for (i = 0; i < schema->edges; ++i) {
        modelio_ply_edge edge;
        unsigned lane;
        memset(&edge, 0, sizeof(edge));
        memset(edge.rgba, 255, sizeof(edge.rgba));
        for (lane = 0; lane < schema->edge_field_count; ++lane) {
            const PlyEdgeField *field = &schema->edge_fields[lane];
            size_t value;
            if (!modelio_ply_integer(cursor, field->scalar, &value)) {
                return MODELIO_PLY_MALFORMED;
            }
            if (field->property <= PLY_EDGE_VERTEX2) {
                if (value >= schema->vertices) {
                    return MODELIO_PLY_MALFORMED;
                }
                edge.vertex[field->property] = value;
            } else {
                edge.rgba[field->property - PLY_EDGE_R] = (unsigned char)value;
            }
        }
        if (target) {
            target->edges[i] = edge;
        }
    }
    return MODELIO_PLY_OK;
}


/* EN: Parse all records without writing caller storage. In pass two, fill
 * only exact preallocated arrays. Track every index against max_indices.
 * RU: Разобрать все записи без изменения памяти вызывающего. Во втором
 * проходе заполнить только точные массивы; ограничить число индексов. */
static modelio_ply_status body(PlyCursor *cursor, const PlySchema *schema,
    size_t max_indices, modelio_ply_mesh *target, size_t *out_count)
{
    size_t i;
    size_t total = 0;
    for (i = 0; i < schema->vertices; ++i) {
        modelio_ply_vertex v;
        if (!vertex(cursor, schema, &v)) {
            return MODELIO_PLY_MALFORMED;
        }
        if (target) {
            target->vertices[i] = v;
        }
    }
    if (schema->edge_before_face) {
        const modelio_ply_status status = edges(cursor, schema, target);
        if (status != MODELIO_PLY_OK) {
            return status;
        }
    }
    for (i = 0; i < schema->faces; ++i) {
        modelio_ply_face face;
        size_t count = 0, uv_count = 0;
        size_t *index = target ? target->indices + total : NULL;
        float *uv = target && target->corner_uv ? target->corner_uv + 2u * total : NULL;
        unsigned lane;
        memset(&face, 0, sizeof(face));
        memset(face.rgba, 255, sizeof(face.rgba));
        for (lane = 0; lane < schema->face_field_count; ++lane) {
            const PlyFaceField *field = &schema->face_fields[lane];
            modelio_ply_status status = MODELIO_PLY_OK;
            if (field->property == PLY_FACE_INDICES) {
                status = polygon_indices(cursor, schema, max_indices - total, index, &count);
            } else if (field->property == PLY_FACE_UV) {
                status = polygon_uv(cursor, schema, max_indices - total, uv, &uv_count);
            } else if (field->property <= PLY_FACE_NZ) {
                if (!modelio_ply_real(cursor, field->scalar, &face.normal[field->property])) {
                    return MODELIO_PLY_MALFORMED;
                }
            } else {
                size_t value;
                if (!modelio_ply_integer(cursor, field->scalar, &value)) {
                    return MODELIO_PLY_MALFORMED;
                }
                face.rgba[field->property - PLY_FACE_R] = (unsigned char)value;
            }
            if (status != MODELIO_PLY_OK) {
                return status;
            }
        }
        if ((schema->attributes & MODELIO_PLY_CORNER_UV) && uv_count != count) {
            return MODELIO_PLY_MALFORMED;
        }
        if (target) {
            face.first_index = total;
            face.index_count = count;
            target->faces[i] = face;
        }
        total += count;
    }
    if (!schema->edge_before_face) {
        const modelio_ply_status status = edges(cursor, schema, target);
        if (status != MODELIO_PLY_OK) {
            return status;
        }
    }
    if (!modelio_ply_end(cursor)) {
        return MODELIO_PLY_MALFORMED;
    }
    *out_count = total;
    return MODELIO_PLY_OK;
}


/* EN: Account for a fixed-size array without multiplication overflow.
 * RU: Учесть массив фиксированного размера без переполнения умножения. */
static int reserve(size_t *remaining, size_t count, size_t element)
{
    if (count > *remaining / element) {
        return 0;
    }
    *remaining -= count * element;
    return 1;
}


/* EN/RU: Contract/Договор — modelio/ply.h. */
void modelio_ply_free(modelio_ply_mesh *mesh)
{
    if (mesh) {
        free(mesh->vertices);
        free(mesh->faces);
        free(mesh->indices);
        free(mesh->corner_uv);
        free(mesh->edges);
        free(mesh);
    }
}


/* EN/RU: Contract/Договор — modelio/ply.h. */
modelio_ply_status modelio_ply_decode(const void *data, size_t size,
    size_t max_mesh_bytes, modelio_ply_mesh **out)
{
    PlySchema schema;
    PlyCursor cursor;
    modelio_ply_mesh *mesh;
    modelio_ply_status status;
    size_t remaining;
    size_t indices;
    size_t actual;
    size_t bytes_per_corner;
    if (!data || !out) {
        return MODELIO_PLY_ARGUMENT;
    }
    if (max_mesh_bytes < sizeof(*mesh)) {
        return MODELIO_PLY_LIMIT;
    }
    status = modelio_ply_header(data, size, &schema);
    if (status != MODELIO_PLY_OK) {
        return status;
    }
    remaining = max_mesh_bytes - sizeof(*mesh);
    if (!reserve(&remaining, schema.vertices, sizeof(*mesh->vertices)) ||
        !reserve(&remaining, schema.faces, sizeof(*mesh->faces)) ||
        !reserve(&remaining, schema.edges, sizeof(*mesh->edges))) {
        return MODELIO_PLY_LIMIT;
    }
    cursor.data = data;
    cursor.size = size;
    cursor.pos = schema.body;
    cursor.format = schema.format;
    bytes_per_corner = sizeof(*mesh->indices);
    if (schema.attributes & MODELIO_PLY_CORNER_UV) {
        bytes_per_corner += 2u * sizeof(float);
    }
    status = body(&cursor, &schema, remaining / bytes_per_corner, NULL, &indices);
    if (status != MODELIO_PLY_OK) {
        return status;
    }
    mesh = calloc(1, sizeof(*mesh));
    if (!mesh) {
        return MODELIO_PLY_MEMORY;
    }
    mesh->vertex_count = schema.vertices;
    mesh->face_count = schema.faces;
    mesh->index_count = indices;
    mesh->attributes = schema.attributes;
    mesh->edge_count = schema.edges;
    if (schema.vertices) {
        mesh->vertices = malloc(schema.vertices * sizeof(*mesh->vertices));
    }
    if (schema.faces) {
        mesh->faces = malloc(schema.faces * sizeof(*mesh->faces));
    }
    if (schema.edges) {
        mesh->edges = malloc(schema.edges * sizeof(*mesh->edges));
    }
    if (indices) {
        mesh->indices = malloc(indices * sizeof(*mesh->indices));
        if (schema.attributes & MODELIO_PLY_CORNER_UV) {
            mesh->corner_uv = malloc(indices * 2u * sizeof(float));
        }
    }
    if ((schema.vertices && !mesh->vertices) || (schema.faces && !mesh->faces) ||
        (indices && !mesh->indices) || (schema.edges && !mesh->edges) ||
        ((schema.attributes & MODELIO_PLY_CORNER_UV) && !mesh->corner_uv)) {
        modelio_ply_free(mesh);
        return MODELIO_PLY_MEMORY;
    }
    cursor.pos = schema.body;
    status = body(&cursor, &schema, indices, mesh, &actual);
    if (status != MODELIO_PLY_OK || actual != indices) {
        modelio_ply_free(mesh);
        return status == MODELIO_PLY_OK ? MODELIO_PLY_MALFORMED : status;
    }
    *out = mesh;
    return MODELIO_PLY_OK;
}
