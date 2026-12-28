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
    for (i = 0; i < schema->faces; ++i) {
        size_t count;
        size_t j;
        if (!modelio_ply_integer(cursor, schema->face_count_type, &count) || count < 3u) {
            return MODELIO_PLY_MALFORMED;
        }
        if (count > max_indices - total) {
            return MODELIO_PLY_LIMIT;
        }
        if (target) {
            target->faces[i].first_index = total;
            target->faces[i].index_count = count;
        }
        for (j = 0; j < count; ++j) {
            size_t value;
            if (!modelio_ply_integer(cursor, schema->face_index_type, &value) || value >= schema->vertices) {
                return MODELIO_PLY_MALFORMED;
            }
            if (target) {
                target->indices[total + j] = value;
            }
        }
        total += count;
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
        !reserve(&remaining, schema.faces, sizeof(*mesh->faces))) {
        return MODELIO_PLY_LIMIT;
    }
    cursor.data = data;
    cursor.size = size;
    cursor.pos = schema.body;
    cursor.format = schema.format;
    status = body(&cursor, &schema, remaining / sizeof(*mesh->indices), NULL, &indices);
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
    if (schema.vertices) {
        mesh->vertices = malloc(schema.vertices * sizeof(*mesh->vertices));
    }
    if (schema.faces) {
        mesh->faces = malloc(schema.faces * sizeof(*mesh->faces));
    }
    if (indices) {
        mesh->indices = malloc(indices * sizeof(*mesh->indices));
    }
    if ((schema.vertices && !mesh->vertices) || (schema.faces && !mesh->faces) ||
        (indices && !mesh->indices)) {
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
