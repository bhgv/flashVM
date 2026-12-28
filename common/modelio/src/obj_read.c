/* Copyright (c) 2026 bhgv
 * EN: Two-pass, bounded OBJ polygon decoder. No files or scene side effects.
 * RU: Двухпроходное ограниченное чтение многоугольников OBJ без файлов и побочных эффектов.
 */
#include "modelio/obj.h"
#include "text_decimal.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct span {
    const unsigned char *data;
    size_t size;
} span;

typedef struct reader {
    modelio_obj_mesh seen;   /* Counts in this pass / счётчики прохода. */
    modelio_obj_mesh *target; /* NULL for counting / NULL при подсчёте. */
    size_t remaining;        /* Retained bytes after header / остаток памяти. */
} reader;


/* EN/RU: OBJ horizontal blanks / горизонтальные пробелы OBJ. */
static int blank(unsigned char c)
{
    return c == ' ' || c == '\t';
}

static span trim(span s)
{
    while (s.size && blank(*s.data)) {
        ++s.data;
        --s.size;
    }
    while (s.size && blank(s.data[s.size - 1])) {
        --s.size;
    }
    return s;
}

static span token(span *line)
{
    span t;
    *line = trim(*line);
    t.data = line->data;
    t.size = 0;
    while (t.size < line->size && !blank(t.data[t.size])) {
        ++t.size;
    }
    line->data += t.size;
    line->size -= t.size;
    return t;
}

static int equals(span t, const char *literal)
{
    return t.size == strlen(literal) && memcmp(t.data, literal, t.size) == 0;
}


/* EN: Charge every retained element, then copy only into preallocated arrays.
 * RU: Учесть каждый сохраняемый элемент, копировать только в выделенные массивы.
 */
static int push(reader *r, void *target, size_t *count, size_t capacity,
    size_t element, const void *value)
{
    if (*count >= capacity || element > r->remaining) {
        return 0;
    }
    if (target != NULL) {
        memcpy((unsigned char *)target + *count * element, value, element);
    }
    r->remaining -= element;
    ++*count;
    return 1;
}

#define PUSH(r, field, count, value) \
    push((r), (r)->target ? (r)->target->field : NULL, &(r)->seen.count, \
         (r)->target ? (r)->target->count : SIZE_MAX, sizeof(*(r)->seen.field), (value))


/* EN: Read 1..4 decimal components, with a grammar-specific min/max.
 * RU: Читать 1..4 десятичных компоненты с определёнными грамматикой пределами.
 */
static int components(span line, float *out, unsigned min, unsigned max, unsigned *n)
{
    unsigned count = 0;
    span t;
    while ((t = token(&line)).size != 0) {
        if (count == max || !modelio_text_parse_float(t.data, t.size, out + count)) {
            return 0;
        }
        ++count;
    }
    *n = count;
    return count >= min;
}

static modelio_obj_status vertex(reader *r, span type, span line)
{
    if (equals(type, "v")) {
        modelio_obj_position p;
        memset(&p, 0, sizeof(p));
        p.xyzw[3] = 1.0f;
        if (!components(line, p.xyzw, 3, 4, &p.components)) {
            return MODELIO_OBJ_MALFORMED;
        }
        return PUSH(r, positions, position_count, &p) ? MODELIO_OBJ_OK : MODELIO_OBJ_LIMIT;
    }
    if (equals(type, "vt")) {
        modelio_obj_texcoord t;
        memset(&t, 0, sizeof(t));
        if (!components(line, t.uvw, 1, 3, &t.components)) {
            return MODELIO_OBJ_MALFORMED;
        }
        return PUSH(r, texcoords, texcoord_count, &t) ? MODELIO_OBJ_OK : MODELIO_OBJ_LIMIT;
    }
    {
        modelio_obj_normal n;
        unsigned count;
        memset(&n, 0, sizeof(n));
        if (!components(line, n.xyz, 3, 3, &count)) {
            return MODELIO_OBJ_MALFORMED;
        }
        return PUSH(r, normals, normal_count, &n) ? MODELIO_OBJ_OK : MODELIO_OBJ_LIMIT;
    }
}


/* EN: Resolve an exact nonzero integer against the declarations already seen.
 * RU: Разрешить точный ненулевой индекс относительно уже прочитанных объявлений.
 */
static int index_value(span t, size_t count, size_t *out)
{
    size_t i = 0;
    size_t value = 0;
    int negative = 0;
    if (t.size == 0) {
        return 0;
    }
    if (t.data[0] == '-' || t.data[0] == '+') {
        negative = t.data[0] == '-';
        ++i;
    }
    if (i == t.size) {
        return 0;
    }
    for (; i < t.size; ++i) {
        unsigned char c = t.data[i];
        if (c < '0' || c > '9' || value > (SIZE_MAX - (size_t)(c - '0')) / 10u) {
            return 0;
        }
        value = value * 10u + (size_t)(c - '0');
    }
    if (value == 0 || value > count) {
        return 0;
    }
    *out = negative ? count - value : value - 1u;
    return 1;
}

static span index_part(span *t)
{
    span part;
    part.data = t->data;
    part.size = 0;
    while (part.size < t->size && t->data[part.size] != '/') {
        ++part.size;
    }
    t->data += part.size;
    t->size -= part.size;
    return part;
}

/* EN: The four corner forms v, v/vt, v//vn, v/vt/vn are unambiguous.
 * RU: Четыре однозначных формы угла v, v/vt, v//vn, v/vt/vn.
 */
static int corner(span t, const modelio_obj_mesh *m, modelio_obj_corner *out)
{
    span part = index_part(&t);
    out->texcoord = MODELIO_OBJ_NO_INDEX;
    out->normal = MODELIO_OBJ_NO_INDEX;
    if (!index_value(part, m->position_count, &out->position)) {
        return 0;
    }
    if (!t.size) {
        return 1;
    }
    ++t.data;
    --t.size;
    part = index_part(&t);
    if (part.size && !index_value(part, m->texcoord_count, &out->texcoord)) {
        return 0;
    }
    if (!t.size) {
        return part.size != 0;
    }
    ++t.data;
    --t.size;
    return index_value(t, m->normal_count, &out->normal);
}

static modelio_obj_status face(reader *r, span line)
{
    modelio_obj_face f;
    span t;
    f.first_corner = r->seen.corner_count;
    while ((t = token(&line)).size != 0) {
        modelio_obj_corner c;
        if (!corner(t, &r->seen, &c)) {
            return MODELIO_OBJ_MALFORMED;
        }
        if (!PUSH(r, corners, corner_count, &c)) {
            return MODELIO_OBJ_LIMIT;
        }
    }
    f.corner_count = r->seen.corner_count - f.first_corner;
    if (f.corner_count < 3) {
        return MODELIO_OBJ_MALFORMED;
    }
    return PUSH(r, faces, face_count, &f) ? MODELIO_OBJ_OK : MODELIO_OBJ_LIMIT;
}


/* EN: Preserve the literal argument span, never interpret paths or load MTL.
 * RU: Сохранить литеральный аргумент; не интерпретировать пути и не читать MTL.
 */
static modelio_obj_status directive(reader *r, span type, span arg)
{
    modelio_obj_directive d;
    if (equals(type, "o")) {
        d.kind = MODELIO_OBJ_OBJECT;
    } else if (equals(type, "g")) {
        d.kind = MODELIO_OBJ_GROUP;
    } else if (equals(type, "s")) {
        d.kind = MODELIO_OBJ_SMOOTHING;
    } else if (equals(type, "usemtl")) {
        d.kind = MODELIO_OBJ_USE_MATERIAL;
    } else if (equals(type, "mtllib")) {
        d.kind = MODELIO_OBJ_MATERIAL_LIBRARY;
    } else {
        return MODELIO_OBJ_UNSUPPORTED;
    }
    arg = trim(arg);
    if (arg.size == 0 && d.kind != MODELIO_OBJ_OBJECT && d.kind != MODELIO_OBJ_GROUP) {
        return MODELIO_OBJ_MALFORMED;
    }
    if (arg.size > r->remaining || (r->target &&
        (r->seen.names_size > r->target->names_size ||
         arg.size > r->target->names_size - r->seen.names_size))) {
        return MODELIO_OBJ_LIMIT;
    }
    d.first_face = r->seen.face_count;
    d.name_offset = r->seen.names_size;
    d.name_size = arg.size;
    if (r->target && arg.size) {
        memcpy(r->target->names + d.name_offset, arg.data, arg.size);
    }
    r->seen.names_size += arg.size;
    r->remaining -= arg.size;
    return PUSH(r, directives, directive_count, &d) ? MODELIO_OBJ_OK : MODELIO_OBJ_LIMIT;
}


/* EN: One line is an independent statement. Accept CR/LF/CRLF and comments;
 * reject control bytes and line continuation instead of silently losing data.
 * RU: Строка — отдельный оператор. CR/LF/CRLF, комментарии; управляющие байты
 * и продолжение строки отклоняются вместо скрытой потери данных.
 */
static modelio_obj_status statement(reader *r, span line)
{
    size_t i;
    span type;
    for (i = 0; i < line.size; ++i) {
        unsigned char c = line.data[i];
        if ((c < 32 && !blank(c)) || c == 127) {
            return MODELIO_OBJ_MALFORMED;
        }
        if (c == '#') {
            line.size = i;
            break;
        }
    }
    line = trim(line);
    if (line.size && line.data[line.size - 1] == '\\') {
        return MODELIO_OBJ_UNSUPPORTED;
    }
    type = token(&line);
    if (!type.size) {
        return MODELIO_OBJ_OK;
    }
    if (equals(type, "v") || equals(type, "vt") || equals(type, "vn")) {
        return vertex(r, type, line);
    }
    if (equals(type, "f")) {
        return face(r, line);
    }
    return directive(r, type, line);
}

static modelio_obj_status parse(reader *r, const unsigned char *data, size_t size)
{
    size_t p = 0;
    while (p < size) {
        span line;
        modelio_obj_status status;
        line.data = data + p;
        line.size = 0;
        while (p < size && data[p] != '\r' && data[p] != '\n') {
            ++line.size;
            ++p;
        }
        status = statement(r, line);
        if (status != MODELIO_OBJ_OK) {
            return status;
        }
        if (p < size) {
            ++p;
        }
    }
    return MODELIO_OBJ_OK;
}

void modelio_obj_free(modelio_obj_mesh *mesh)
{
    if (mesh != NULL) {
        free(mesh->positions);
        free(mesh->texcoords);
        free(mesh->normals);
        free(mesh->corners);
        free(mesh->faces);
        free(mesh->directives);
        free(mesh->names);
        free(mesh);
    }
}

void modelio_obj_free_bytes(void *bytes)
{
    free(bytes);
}

#define ALLOC(mesh, field, count) \
    ((mesh)->count == 0 || ((mesh)->field = malloc((mesh)->count * sizeof(*(mesh)->field))) != NULL)

/* EN: Count and validate, then fill exact-size allocations. A failed parse
 * releases private storage; caller output and input remain unchanged.
 * RU: Проверить и подсчитать, затем заполнить точные массивы. При отказе
 * частная память освобождается, вход и результат вызывающего неизменны.
 */
modelio_obj_status modelio_obj_decode(const void *data, size_t size,
    size_t max_mesh_bytes, modelio_obj_mesh **out)
{
    modelio_obj_mesh *mesh;
    reader r;
    modelio_obj_status status;
    if (data == NULL || out == NULL) {
        return MODELIO_OBJ_ARGUMENT;
    }
    if (max_mesh_bytes < sizeof(*mesh)) {
        return MODELIO_OBJ_LIMIT;
    }
    memset(&r, 0, sizeof(r));
    r.remaining = max_mesh_bytes - sizeof(*mesh);
    status = parse(&r, data, size);
    if (status != MODELIO_OBJ_OK) {
        return status;
    }
    mesh = malloc(sizeof(*mesh));
    if (mesh == NULL) {
        return MODELIO_OBJ_MEMORY;
    }
    *mesh = r.seen;
    if (!ALLOC(mesh, positions, position_count) || !ALLOC(mesh, texcoords, texcoord_count) ||
        !ALLOC(mesh, normals, normal_count) || !ALLOC(mesh, corners, corner_count) ||
        !ALLOC(mesh, faces, face_count) || !ALLOC(mesh, directives, directive_count) ||
        !ALLOC(mesh, names, names_size)) {
        modelio_obj_free(mesh);
        return MODELIO_OBJ_MEMORY;
    }
    memset(&r, 0, sizeof(r));
    r.target = mesh;
    r.remaining = max_mesh_bytes - sizeof(*mesh);
    status = parse(&r, data, size);
    if (status != MODELIO_OBJ_OK || r.seen.position_count != mesh->position_count ||
        r.seen.texcoord_count != mesh->texcoord_count || r.seen.normal_count != mesh->normal_count ||
        r.seen.corner_count != mesh->corner_count || r.seen.face_count != mesh->face_count ||
        r.seen.directive_count != mesh->directive_count || r.seen.names_size != mesh->names_size) {
        modelio_obj_free(mesh);
        return status == MODELIO_OBJ_OK ? MODELIO_OBJ_MALFORMED : status;
    }
    *out = mesh;
    return MODELIO_OBJ_OK;
}
