/* Copyright (c) 2026 bhgv
 * EN: Canonical PLY 1.0 writer, exact measurement and transactional output.
 * RU: Каноническая запись PLY 1.0, точный подсчёт и транзакционный результат.
 */
#include "modelio/ply.h"
#include "text_decimal.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


typedef struct PlyWriter {
    unsigned char *data; /* NULL for measurement / NULL при подсчёте. */
    size_t size;         /* Bytes emitted / Число байтов. */
    size_t capacity;     /* Maximum allowed / Допустимый предел. */
    modelio_ply_encoding encoding; /* Body encoding / Кодировка тела. */
} PlyWriter;


/* EN: Append exactly this range, or measure with the same bound.
 * RU: Дописать точный диапазон или подсчитать с тем же лимитом. */
static int append(PlyWriter *w, const void *data, size_t size)
{
    if (size > w->capacity - w->size) {
        return 0;
    }
    if (w->data && size) {
        memcpy(w->data + w->size, data, size);
    }
    w->size += size;
    return 1;
}


/* EN/RU: Append a literal / Дописать литерал. */
static int literal(PlyWriter *w, const char *text)
{
    return append(w, text, strlen(text));
}


/* EN/RU: Append a decimal size without locale grouping / Десятичный размер. */
static int number(PlyWriter *w, size_t value)
{
    char text[3 * sizeof(size_t) + 2];
    int n = snprintf(text, sizeof(text), "%zu", value);
    return n > 0 && (size_t)n < sizeof(text) && append(w, text, (size_t)n);
}


/* EN: Append exact 32-bit wire order independent of host integer endian.
 * RU: Дописать 32 бит заданного порядка независимо от порядка целых хоста. */
static int word(PlyWriter *w, uint32_t value)
{
    unsigned char bytes[4];
    unsigned i;
    for (i = 0; i < sizeof(bytes); ++i) {
        unsigned shift = w->encoding == MODELIO_PLY_BINARY_LE ? i * 8u : (3u - i) * 8u;
        bytes[i] = (unsigned char)(value >> shift);
    }
    return append(w, bytes, sizeof(bytes));
}


/* EN: Validate IEEE binary32 layout before memcpy packing, as for STL.
 * RU: Проверить представление IEEE binary32 до упаковки memcpy, как STL. */
static int binary32_supported(void)
{
    const float one = 1.0f;
    uint32_t bits = 0;
    if (sizeof(float) != sizeof(bits) || FLT_RADIX != 2 || FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128) {
        return 0;
    }
    memcpy(&bits, &one, sizeof(bits));
    return bits == UINT32_C(0x3f800000);
}


/* EN: Canonical format and properties; omit empty face unless an attribute schema is explicit.
 * RU: Канонический format и свойства; без пустого face, если нет явной схемы атрибутов. */
static int header(PlyWriter *w, const modelio_ply_mesh *m)
{
    const char *format = w->encoding == MODELIO_PLY_ASCII ? "ascii" :
        w->encoding == MODELIO_PLY_BINARY_LE ? "binary_little_endian" : "binary_big_endian";
    if (!literal(w, "ply\nformat ") || !literal(w, format) || !literal(w, " 1.0\nelement vertex ") ||
        !number(w, m->vertex_count) || !literal(w, "\nproperty float x\nproperty float y\nproperty float z\n")) {
        return 0;
    }
    if ((m->attributes & MODELIO_PLY_NORMALS) &&
        !literal(w, "property float nx\nproperty float ny\nproperty float nz\n")) {
        return 0;
    }
    if ((m->attributes & MODELIO_PLY_RGB) &&
        !literal(w, "property uchar red\nproperty uchar green\nproperty uchar blue\n")) {
        return 0;
    }
    if ((m->attributes & MODELIO_PLY_ALPHA) && !literal(w, "property uchar alpha\n")) {
        return 0;
    }
    if ((m->attributes & MODELIO_PLY_UV) &&
        !literal(w, "property float s\nproperty float t\n")) {
        return 0;
    }
    if ((m->face_count || (m->attributes & (MODELIO_PLY_FACE_NORMALS | MODELIO_PLY_FACE_RGB))) &&
        (!literal(w, "element face ") || !number(w, m->face_count) ||
        !literal(w, "\nproperty list uint uint vertex_indices\n"))) {
        return 0;
    }
    if ((m->attributes & MODELIO_PLY_CORNER_UV) &&
        !literal(w, "property list uint float texcoord\n")) {
        return 0;
    }
    if ((m->attributes & MODELIO_PLY_FACE_NORMALS) &&
        !literal(w, "property float nx\nproperty float ny\nproperty float nz\n")) {
        return 0;
    }
    if ((m->attributes & MODELIO_PLY_FACE_RGB) &&
        !literal(w, "property uchar red\nproperty uchar green\nproperty uchar blue\n")) {
        return 0;
    }
    if ((m->attributes & MODELIO_PLY_FACE_ALPHA) && !literal(w, "property uchar alpha\n")) {
        return 0;
    }
    if (m->edge_count || (m->attributes & MODELIO_PLY_EDGE_RGB)) {
        if (!literal(w, "element edge ") || !number(w, m->edge_count) ||
            !literal(w, "\nproperty uint vertex1\nproperty uint vertex2\n")) {
            return 0;
        }
        if ((m->attributes & MODELIO_PLY_EDGE_RGB) &&
            !literal(w, "property uchar red\nproperty uchar green\nproperty uchar blue\n")) {
            return 0;
        }
        if ((m->attributes & MODELIO_PLY_EDGE_ALPHA) && !literal(w, "property uchar alpha\n")) {
            return 0;
        }
    }
    return literal(w, "end_header\n");
}


/* EN: Append finite geometry in selected encoding, with ASCII separator
 * only when another field in the same record has already been emitted.
 * RU: Записать конечную геометрию, ASCII-разделитель только после поля. */
static modelio_ply_status real(PlyWriter *w, float value, int between)
{
    if (!isfinite(value)) {
        return MODELIO_PLY_MALFORMED;
    }
    if (w->encoding == MODELIO_PLY_ASCII) {
        char text[MODELIO_TEXT_FLOAT_BYTES];
        if (!modelio_text_format_float(value, text)) {
            return MODELIO_PLY_UNSUPPORTED;
        }
        if ((between && !literal(w, " ")) || !literal(w, text)) {
            return MODELIO_PLY_LIMIT;
        }
    } else {
        uint32_t bits;
        memcpy(&bits, &value, sizeof(bits));
        if (!word(w, bits)) {
            return MODELIO_PLY_LIMIT;
        }
    }
    return MODELIO_PLY_OK;
}


/* EN: Write all explicitly present vertex attributes, not unused defaults.
 * RU: Записать явно присутствующие атрибуты, не неиспользуемые defaults. */
static modelio_ply_status vertices(PlyWriter *w, const modelio_ply_mesh *m)
{
    size_t i;
    for (i = 0; i < m->vertex_count; ++i) {
        const modelio_ply_vertex *v = m->vertices + i;
        unsigned lane;
        modelio_ply_status status;
        for (lane = 0; lane < 3u; ++lane) {
            status = real(w, v->position[lane], lane != 0u);
            if (status != MODELIO_PLY_OK) {
                return status;
            }
        }
        if (m->attributes & MODELIO_PLY_NORMALS) {
            for (lane = 0; lane < 3u; ++lane) {
                status = real(w, v->normal[lane], 1);
                if (status != MODELIO_PLY_OK) {
                    return status;
                }
            }
        }
        if (m->attributes & MODELIO_PLY_RGB) {
            const unsigned channels = m->attributes & MODELIO_PLY_ALPHA ? 4u : 3u;
            for (lane = 0; lane < channels; ++lane) {
                if (w->encoding == MODELIO_PLY_ASCII) {
                    if (!literal(w, " ") || !number(w, v->rgba[lane])) {
                        return MODELIO_PLY_LIMIT;
                    }
                } else if (!append(w, v->rgba + lane, 1)) {
                    return MODELIO_PLY_LIMIT;
                }
            }
        }
        if (m->attributes & MODELIO_PLY_UV) {
            for (lane = 0; lane < 2u; ++lane) {
                status = real(w, v->uv[lane], 1);
                if (status != MODELIO_PLY_OK) {
                    return status;
                }
            }
        }
        if (w->encoding == MODELIO_PLY_ASCII && !literal(w, "\n")) {
            return MODELIO_PLY_LIMIT;
        }
    }
    return MODELIO_PLY_OK;
}


/* EN: Validate contiguous polygon ranges and canonical uint32 count/indices
 * before writing each polygon. Unreferenced or out-of-range indices reject.
 * RU: Проверить непрерывные диапазоны граней и uint32 размер/индексы;
 * неиспользованные и выходящие за диапазон индексы отклонить. */
static modelio_ply_status faces(PlyWriter *w, const modelio_ply_mesh *m)
{
    size_t i;
    size_t first = 0;
    for (i = 0; i < m->face_count; ++i) {
        const modelio_ply_face *f = &m->faces[i];
        size_t j;
        if (f->first_index != first || f->index_count < 3u || f->index_count > m->index_count - first ||
            f->index_count > UINT32_MAX ||
            ((m->attributes & MODELIO_PLY_CORNER_UV) && f->index_count > UINT32_MAX / 2u)) {
            return MODELIO_PLY_MALFORMED;
        }
        if (w->encoding == MODELIO_PLY_ASCII ? !number(w, f->index_count) : !word(w, (uint32_t)f->index_count)) {
            return MODELIO_PLY_LIMIT;
        }
        for (j = 0; j < f->index_count; ++j) {
            const size_t index = m->indices[first + j];
            if (index >= m->vertex_count || index > UINT32_MAX) {
                return MODELIO_PLY_MALFORMED;
            }
            if (w->encoding == MODELIO_PLY_ASCII) {
                if (!literal(w, " ") || !number(w, index)) {
                    return MODELIO_PLY_LIMIT;
                }
            } else if (!word(w, (uint32_t)index)) {
                return MODELIO_PLY_LIMIT;
            }
        }
        if (m->attributes & MODELIO_PLY_CORNER_UV) {
            size_t scalars;
            scalars = 2u * f->index_count;
            if (w->encoding == MODELIO_PLY_ASCII ?
                (!literal(w, " ") || !number(w, scalars)) : !word(w, (uint32_t)scalars)) {
                return MODELIO_PLY_LIMIT;
            }
            for (j = 0; j < scalars; ++j) {
                modelio_ply_status status = real(w, m->corner_uv[2u * first + j], 1);
                if (status != MODELIO_PLY_OK) {
                    return status;
                }
            }
        }
        if (m->attributes & MODELIO_PLY_FACE_NORMALS) {
            for (j = 0; j < 3u; ++j) {
                const modelio_ply_status status = real(w, f->normal[j], 1);
                if (status != MODELIO_PLY_OK) {
                    return status;
                }
            }
        }
        if (m->attributes & MODELIO_PLY_FACE_RGB) {
            const unsigned channels = m->attributes & MODELIO_PLY_FACE_ALPHA ? 4u : 3u;
            for (j = 0; j < channels; ++j) {
                if (w->encoding == MODELIO_PLY_ASCII) {
                    if (!literal(w, " ") || !number(w, f->rgba[j])) {
                        return MODELIO_PLY_LIMIT;
                    }
                } else if (!append(w, f->rgba + j, 1)) {
                    return MODELIO_PLY_LIMIT;
                }
            }
        }
        first += f->index_count;
        if (w->encoding == MODELIO_PLY_ASCII && !literal(w, "\n")) {
            return MODELIO_PLY_LIMIT;
        }
    }
    return first == m->index_count ? MODELIO_PLY_OK : MODELIO_PLY_MALFORMED;
}


/* EN: Emit explicit edge rows after polygons, keeping direction, loops,
 * duplicates and independent colors. w counts or writes; m owns input.
 * Validate uint32 indices before emission. RU: Рёбра после полигонов:
 * сохранить направление, петли, дубликаты и независимые цвета. w считает
 * или пишет; m владеет входом. Проверить индексы uint32 перед записью. */
static modelio_ply_status edges(PlyWriter *w, const modelio_ply_mesh *m)
{
    size_t i;
    for (i = 0; i < m->edge_count; ++i) {
        const modelio_ply_edge *edge = &m->edges[i];
        unsigned lane;
        for (lane = 0; lane < 2u; ++lane) {
            const size_t index = edge->vertex[lane];
            if (index >= m->vertex_count || index > UINT32_MAX) {
                return MODELIO_PLY_MALFORMED;
            }
            if (w->encoding == MODELIO_PLY_ASCII) {
                if ((lane && !literal(w, " ")) || !number(w, index)) {
                    return MODELIO_PLY_LIMIT;
                }
            } else if (!word(w, (uint32_t)index)) {
                return MODELIO_PLY_LIMIT;
            }
        }
        if (m->attributes & MODELIO_PLY_EDGE_RGB) {
            const unsigned channels = m->attributes & MODELIO_PLY_EDGE_ALPHA ? 4u : 3u;
            for (lane = 0; lane < channels; ++lane) {
                if (w->encoding == MODELIO_PLY_ASCII) {
                    if (!literal(w, " ") || !number(w, edge->rgba[lane])) {
                        return MODELIO_PLY_LIMIT;
                    }
                } else if (!append(w, &edge->rgba[lane], 1)) {
                    return MODELIO_PLY_LIMIT;
                }
            }
        }
        if (w->encoding == MODELIO_PLY_ASCII && !literal(w, "\n")) {
            return MODELIO_PLY_LIMIT;
        }
    }
    return MODELIO_PLY_OK;
}


/* EN: The same exact validation and emission in counting and writing passes.
 * RU: Одинаковые проверка и запись в проходах подсчёта и заполнения. */
static modelio_ply_status write_mesh(PlyWriter *w, const modelio_ply_mesh *m)
{
    modelio_ply_status status;
    if (!header(w, m)) {
        return MODELIO_PLY_LIMIT;
    }
    status = vertices(w, m);
    if (status == MODELIO_PLY_OK) {
        status = faces(w, m);
    }
    return status == MODELIO_PLY_OK ? edges(w, m) : status;
}


/* EN/RU: Contract/Договор — modelio/ply.h. */
void modelio_ply_free_bytes(void *bytes)
{
    free(bytes);
}


/* EN/RU: Contract/Договор — modelio/ply.h. */
modelio_ply_status modelio_ply_encode(const modelio_ply_mesh *mesh,
    modelio_ply_encoding encoding, size_t max_bytes, void **out, size_t *out_size)
{
    PlyWriter writer;
    modelio_ply_status status;
    size_t expected;
    unsigned allowed = MODELIO_PLY_NORMALS | MODELIO_PLY_RGB | MODELIO_PLY_ALPHA |
        MODELIO_PLY_UV | MODELIO_PLY_CORNER_UV | MODELIO_PLY_EDGE_RGB | MODELIO_PLY_EDGE_ALPHA |
        MODELIO_PLY_FACE_NORMALS | MODELIO_PLY_FACE_RGB | MODELIO_PLY_FACE_ALPHA;
    if (!mesh || !out || !out_size || (mesh->vertex_count && !mesh->vertices) ||
        (mesh->face_count && !mesh->faces) || (mesh->index_count && !mesh->indices) ||
        (mesh->edge_count && !mesh->edges) ||
        (encoding != MODELIO_PLY_ASCII && encoding != MODELIO_PLY_BINARY_LE && encoding != MODELIO_PLY_BINARY_BE)) {
        return MODELIO_PLY_ARGUMENT;
    }
    if (mesh->face_count > SIZE_MAX / sizeof(*mesh->faces) ||
        mesh->edge_count > SIZE_MAX / sizeof(*mesh->edges)) {
        return MODELIO_PLY_LIMIT;
    }
    if ((mesh->attributes & ~allowed) || ((mesh->attributes & MODELIO_PLY_ALPHA) &&
        !(mesh->attributes & MODELIO_PLY_RGB)) ||
        ((mesh->attributes & MODELIO_PLY_EDGE_ALPHA) && !(mesh->attributes & MODELIO_PLY_EDGE_RGB)) ||
        ((mesh->attributes & MODELIO_PLY_FACE_ALPHA) && !(mesh->attributes & MODELIO_PLY_FACE_RGB)) ||
        ((mesh->attributes & MODELIO_PLY_CORNER_UV) &&
        (!mesh->face_count || !mesh->index_count || !mesh->corner_uv ||
        mesh->index_count > SIZE_MAX / (2u * sizeof(float))))) {
        return MODELIO_PLY_MALFORMED;
    }
    if (encoding != MODELIO_PLY_ASCII && !binary32_supported()) {
        return MODELIO_PLY_UNSUPPORTED;
    }
    writer.data = NULL;
    writer.size = 0;
    writer.capacity = max_bytes;
    writer.encoding = encoding;
    status = write_mesh(&writer, mesh);
    if (status != MODELIO_PLY_OK) {
        return status;
    }
    expected = writer.size;
    writer.data = malloc(expected);
    if (!writer.data) {
        return MODELIO_PLY_MEMORY;
    }
    writer.capacity = expected;
    writer.size = 0;
    status = write_mesh(&writer, mesh);
    if (status != MODELIO_PLY_OK || writer.size != expected) {
        free(writer.data);
        return status == MODELIO_PLY_OK ? MODELIO_PLY_MALFORMED : status;
    }
    *out = writer.data;
    *out_size = expected;
    return MODELIO_PLY_OK;
}
