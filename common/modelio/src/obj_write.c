/* Copyright (c) 2026 bhgv
 * EN: Canonical OBJ text encoder, validating the retained polygon topology.
 * RU: Каноническая запись текста OBJ с проверкой сохранённой топологии граней.
 */
#include "modelio/obj.h"
#include "text_decimal.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct writer {
    unsigned char *data; /* NULL for measurement / NULL для подсчёта. */
    size_t size;
    size_t capacity;
} writer;


/* EN/RU: Append or measure the exact span / записать или подсчитать диапазон. */
static int append(writer *w, const void *data, size_t size)
{
    if (size > w->capacity - w->size) {
        return 0;
    }
    if (size && w->data != NULL) {
        memcpy(w->data + w->size, data, size);
    }
    w->size += size;
    return 1;
}

static int literal(writer *w, const char *text)
{
    return append(w, text, strlen(text));
}

static modelio_obj_status vector(writer *w, const char *type, const float *v,
    unsigned n, unsigned min, unsigned max)
{
    unsigned i;
    if (n < min || n > max) {
        return MODELIO_OBJ_MALFORMED;
    }
    if (!literal(w, type)) {
        return MODELIO_OBJ_LIMIT;
    }
    for (i = 0; i < n; ++i) {
        char text[MODELIO_TEXT_FLOAT_BYTES];
        if (!isfinite(v[i])) {
            return MODELIO_OBJ_MALFORMED;
        }
        if (!modelio_text_format_float(v[i], text)) {
            return MODELIO_OBJ_UNSUPPORTED;
        }
        if (!literal(w, " ") || !literal(w, text)) {
            return MODELIO_OBJ_LIMIT;
        }
    }
    return literal(w, "\n") ? MODELIO_OBJ_OK : MODELIO_OBJ_LIMIT;
}


/* EN: Format zero-based indices as positive decimal without sign or overflow.
 * RU: Записать индекс с нуля положительным десятичным числом без переполнения.
 */
static int index_value(writer *w, size_t index)
{
    char text[3 * sizeof(size_t) + 2];
    int n = snprintf(text, sizeof(text), "%zu", index + 1u);
    return n > 0 && (size_t)n < sizeof(text) && append(w, text, (size_t)n);
}

static modelio_obj_status corner(writer *w, const modelio_obj_mesh *m,
    const modelio_obj_corner *c)
{
    if (c->position >= m->position_count ||
        (c->texcoord != MODELIO_OBJ_NO_INDEX && c->texcoord >= m->texcoord_count) ||
        (c->normal != MODELIO_OBJ_NO_INDEX && c->normal >= m->normal_count)) {
        return MODELIO_OBJ_MALFORMED;
    }
    if (!literal(w, " ") || !index_value(w, c->position)) {
        return MODELIO_OBJ_LIMIT;
    }
    if (c->texcoord != MODELIO_OBJ_NO_INDEX) {
        if (!literal(w, "/") || !index_value(w, c->texcoord)) {
            return MODELIO_OBJ_LIMIT;
        }
    } else if (c->normal != MODELIO_OBJ_NO_INDEX && !literal(w, "/")) {
        return MODELIO_OBJ_LIMIT;
    }
    if (c->normal != MODELIO_OBJ_NO_INDEX &&
        (!literal(w, "/") || !index_value(w, c->normal))) {
        return MODELIO_OBJ_LIMIT;
    }
    return MODELIO_OBJ_OK;
}


/* EN: Preserve directive order and exact trimmed name bytes. Reject newlines,
 * comments and continuations in host-constructed names, rather than inject lines.
 * RU: Сохранять порядок директив и байты имени без краевых пробелов.
 * Отклонить переводы строк, комментарии и продолжения в именах от хоста.
 */
static modelio_obj_status directive(writer *w, const modelio_obj_mesh *m,
    const modelio_obj_directive *d)
{
    static const char *const types[] = {"o", "g", "s", "usemtl", "mtllib"};
    const char *name = NULL;
    size_t i;
    if ((unsigned)d->kind >= sizeof(types) / sizeof(types[0]) ||
        d->name_offset > m->names_size || d->name_size > m->names_size - d->name_offset ||
        (!d->name_size && d->kind != MODELIO_OBJ_OBJECT && d->kind != MODELIO_OBJ_GROUP)) {
        return MODELIO_OBJ_MALFORMED;
    }
    if (d->name_size) {
        name = m->names + d->name_offset;
        if (name[0] == ' ' || name[0] == '\t' || name[d->name_size - 1] == ' ' ||
            name[d->name_size - 1] == '\t' || name[d->name_size - 1] == '\\') {
            return MODELIO_OBJ_MALFORMED;
        }
        for (i = 0; i < d->name_size; ++i) {
            unsigned char c = (unsigned char)name[i];
            if ((c < 32 && c != '\t') || c == 127 || c == '#') {
                return MODELIO_OBJ_MALFORMED;
            }
        }
    }
    if (!literal(w, types[d->kind]) ||
        (d->name_size && (!literal(w, " ") || !append(w, name, d->name_size))) ||
        !literal(w, "\n")) {
        return MODELIO_OBJ_LIMIT;
    }
    return MODELIO_OBJ_OK;
}

static modelio_obj_status polygons(writer *w, const modelio_obj_mesh *m)
{
    size_t face = 0;
    size_t first = 0;
    size_t d = 0;
    for (;;) {
        modelio_obj_status status;
        while (d < m->directive_count && m->directives[d].first_face == face) {
            status = directive(w, m, &m->directives[d++]);
            if (status != MODELIO_OBJ_OK) {
                return status;
            }
        }
        if (face == m->face_count) {
            break;
        }
        {
            const modelio_obj_face *f = &m->faces[face++];
            size_t i;
            if (f->first_corner != first || f->corner_count < 3 ||
                f->corner_count > m->corner_count - first) {
                return MODELIO_OBJ_MALFORMED;
            }
            if (!literal(w, "f")) {
                return MODELIO_OBJ_LIMIT;
            }
            for (i = 0; i < f->corner_count; ++i) {
                status = corner(w, m, &m->corners[first++]);
                if (status != MODELIO_OBJ_OK) {
                    return status;
                }
            }
            if (!literal(w, "\n")) {
                return MODELIO_OBJ_LIMIT;
            }
        }
    }
    return first == m->corner_count && d == m->directive_count ?
        MODELIO_OBJ_OK : MODELIO_OBJ_MALFORMED;
}

#define VALID(m, field, count) ((m)->count == 0 || \
    ((m)->field && (m)->count <= SIZE_MAX / sizeof(*(m)->field)))

static modelio_obj_status mesh_text(writer *w, const modelio_obj_mesh *m)
{
    size_t i;
    modelio_obj_status status;
    if (!literal(w, "# ModelIO OBJ\n")) {
        return MODELIO_OBJ_LIMIT;
    }
    for (i = 0; i < m->position_count; ++i) {
        const modelio_obj_position *p = &m->positions[i];
        status = vector(w, "v", p->xyzw, p->components, 3, 4);
        if (status != MODELIO_OBJ_OK) {
            return status;
        }
    }
    for (i = 0; i < m->texcoord_count; ++i) {
        const modelio_obj_texcoord *t = &m->texcoords[i];
        status = vector(w, "vt", t->uvw, t->components, 1, 3);
        if (status != MODELIO_OBJ_OK) {
            return status;
        }
    }
    for (i = 0; i < m->normal_count; ++i) {
        status = vector(w, "vn", m->normals[i].xyz, 3, 3, 3);
        if (status != MODELIO_OBJ_OK) {
            return status;
        }
    }
    return polygons(w, m);
}


/* EN: Count, allocate, then encode. Results are published only on success.
 * RU: Подсчитать, выделить, записать. Публиковать результат только при успехе.
 */
modelio_obj_status modelio_obj_encode(const modelio_obj_mesh *mesh,
    size_t max_bytes, void **out, size_t *out_size)
{
    writer w;
    modelio_obj_status status;
    if (!mesh || !out || !out_size || !VALID(mesh, positions, position_count) ||
        !VALID(mesh, texcoords, texcoord_count) || !VALID(mesh, normals, normal_count) ||
        !VALID(mesh, corners, corner_count) || !VALID(mesh, faces, face_count) ||
        !VALID(mesh, directives, directive_count) || !VALID(mesh, names, names_size)) {
        return MODELIO_OBJ_ARGUMENT;
    }
    w.data = NULL;
    w.capacity = max_bytes;
    w.size = 0;
    status = mesh_text(&w, mesh);
    if (status != MODELIO_OBJ_OK) {
        return status;
    }
    w.capacity = w.size;
    w.data = malloc(w.capacity);
    if (w.data == NULL) {
        return MODELIO_OBJ_MEMORY;
    }
    w.size = 0;
    status = mesh_text(&w, mesh);
    if (status != MODELIO_OBJ_OK || w.size != w.capacity) {
        free(w.data);
        return status == MODELIO_OBJ_OK ? MODELIO_OBJ_MALFORMED : status;
    }
    *out = w.data;
    *out_size = w.size;
    return MODELIO_OBJ_OK;
}
