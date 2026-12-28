/* Copyright (c) 2026 bhgv
 * EN: Strict PLY 1.0 header admission with fixed property schema.
 * RU: Строгий допуск заголовка PLY 1.0 с фиксированной схемой свойств.
 */
#include "ply_private.h"
#include <string.h>


/* EN/RU: Header-only horizontal whitespace / Горизонтальные пробелы. */
static int blank(unsigned char c)
{
    return c == ' ' || c == '\t';
}


/* EN: Read one LF/CRLF header line; never consume body bytes as text.
 * RU: Читать одну строку LF/CRLF; не читать байты тела как текст. */
static int line_read(PlyCursor *cursor, PlySpan *line)
{
    size_t i;
    line->data = cursor->data + cursor->pos;
    line->size = 0;
    while (cursor->pos < cursor->size && cursor->data[cursor->pos] != '\n') {
        ++cursor->pos;
        ++line->size;
    }
    if (cursor->pos == cursor->size) {
        return 0;
    }
    ++cursor->pos;
    if (line->size && line->data[line->size - 1] == '\r') {
        --line->size;
    }
    for (i = 0; i < line->size; ++i) {
        const unsigned char c = line->data[i];
        if ((c < 32u && !blank(c)) || c == 127u) {
            return 0;
        }
    }
    return 1;
}


/* EN: Advance a span over one horizontal token.
 * RU: Сдвинуть диапазон на один горизонтальный токен. */
static PlySpan token(PlySpan *line)
{
    PlySpan part;
    while (line->size && blank(*line->data)) {
        ++line->data;
        --line->size;
    }
    part.data = line->data;
    part.size = 0;
    while (part.size < line->size && !blank(part.data[part.size])) {
        ++part.size;
    }
    line->data += part.size;
    line->size -= part.size;
    return part;
}


/* EN/RU: Exact byte comparison / Точное сравнение байтов. */
static int equals(PlySpan span, const char *literal)
{
    return span.size == strlen(literal) && memcmp(span.data, literal, span.size) == 0;
}


/* EN/RU: Parse known scalar names and width aliases / Имена и алиасы типов. */
static PlyScalar scalar(PlySpan span)
{
    if (equals(span, "char") || equals(span, "int8")) {
        return PLY_I8;
    }
    if (equals(span, "uchar") || equals(span, "uint8")) {
        return PLY_U8;
    }
    if (equals(span, "short") || equals(span, "int16")) {
        return PLY_I16;
    }
    if (equals(span, "ushort") || equals(span, "uint16")) {
        return PLY_U16;
    }
    if (equals(span, "int") || equals(span, "int32")) {
        return PLY_I32;
    }
    if (equals(span, "uint") || equals(span, "uint32")) {
        return PLY_U32;
    }
    if (equals(span, "float") || equals(span, "float32")) {
        return PLY_F32;
    }
    if (equals(span, "double") || equals(span, "float64")) {
        return PLY_F64;
    }
    return PLY_SCALAR_INVALID;
}


/* EN: Map common UV naming pairs to one semantic pair; never mix styles.
 * RU: Сопоставить распространённые пары имён UV; не смешивать стили. */
static unsigned uv_property(PlySpan name, unsigned *style)
{
    static const char *const pairs[3][2] = {
        {"u", "v"}, {"s", "t"}, {"texture_u", "texture_v"}
    };
    unsigned i;
    for (i = 0; i < 3u; ++i) {
        if (equals(name, pairs[i][0]) || equals(name, pairs[i][1])) {
            *style = i + 1u;
            return equals(name, pairs[i][0]) ? PLY_U : PLY_V;
        }
    }
    return PLY_PROPERTY_COUNT;
}


/* EN: Add a known vertex property exactly once, in header order.
 * RU: Добавить известное свойство вершины ровно один раз, в порядке заголовка. */
static modelio_ply_status vertex_property(PlySchema *schema, PlySpan line)
{
    static const char *const names[PLY_U] = {
        "x", "y", "z", "nx", "ny", "nz", "red", "green", "blue", "alpha"
    }; /* Admitted semantic lanes / Допустимые компоненты. */
    const PlyScalar type = scalar(token(&line));
    const PlySpan name = token(&line);
    unsigned i, mask, style = 0;
    if (type == PLY_SCALAR_INVALID) {
        return MODELIO_PLY_UNSUPPORTED;
    }
    if (!name.size || token(&line).size) {
        return MODELIO_PLY_MALFORMED;
    }
    for (i = 0; i < PLY_U; ++i) {
        if (equals(name, names[i])) {
            break;
        }
    }
    if (i == PLY_U) {
        i = uv_property(name, &style);
    }
    if (i == PLY_PROPERTY_COUNT) {
        return MODELIO_PLY_UNSUPPORTED;
    }
    mask = 1u << i;
    if (schema->mask & mask) {
        return MODELIO_PLY_MALFORMED;
    }
    if ((i >= PLY_R && i <= PLY_A) ? type != PLY_U8 :
        (type != PLY_F32 && type != PLY_F64)) {
        return MODELIO_PLY_UNSUPPORTED;
    }
    if (style) {
        if (schema->uv_style && schema->uv_style != style) {
            return MODELIO_PLY_UNSUPPORTED;
        }
        schema->uv_style = style;
    }
    schema->fields[schema->field_count].property = (PlyProperty)i;
    schema->fields[schema->field_count].scalar = type;
    ++schema->field_count;
    schema->mask |= mask;
    return MODELIO_PLY_OK;
}


/* EN: Admit one index list and optionally one real-valued UV list, either order.
 * RU: Допустить один список индексов и необязательный список UV в любом порядке. */
static modelio_ply_status face_property(PlySchema *schema, PlySpan line)
{
    PlyScalar count_type;
    PlyScalar item_type;
    PlySpan name;
    if (!equals(token(&line), "list")) {
        return MODELIO_PLY_UNSUPPORTED;
    }
    count_type = scalar(token(&line));
    item_type = scalar(token(&line));
    name = token(&line);
    if (!modelio_ply_integer_type(count_type)) {
        return MODELIO_PLY_UNSUPPORTED;
    }
    if (token(&line).size) {
        return MODELIO_PLY_MALFORMED;
    }
    if (equals(name, "vertex_indices") || equals(name, "vertex_index")) {
        if (schema->face_count_type != PLY_SCALAR_INVALID ||
            !modelio_ply_integer_type(item_type)) {
            return MODELIO_PLY_UNSUPPORTED;
        }
        schema->face_count_type = count_type;
        schema->face_index_type = item_type;
    } else if (equals(name, "texcoord")) {
        if (schema->face_uv_count_type != PLY_SCALAR_INVALID ||
            (item_type != PLY_F32 && item_type != PLY_F64) || !schema->faces) {
            return MODELIO_PLY_UNSUPPORTED;
        }
        schema->face_uv_count_type = count_type;
        schema->face_uv_scalar = item_type;
        schema->face_uv_first = schema->face_count_type == PLY_SCALAR_INVALID;
        schema->attributes |= MODELIO_PLY_CORNER_UV;
    } else {
        return MODELIO_PLY_UNSUPPORTED;
    }
    return MODELIO_PLY_OK;
}


/* EN: Verify complete position/normal/RGB groups, and optional alpha.
 * RU: Проверить полные группы позиции/нормали/RGB и необязательную alpha. */
static modelio_ply_status groups(PlySchema *schema)
{
    const unsigned positions = (1u << PLY_X) | (1u << PLY_Y) | (1u << PLY_Z);
    const unsigned normals = (1u << PLY_NX) | (1u << PLY_NY) | (1u << PLY_NZ);
    const unsigned rgb = (1u << PLY_R) | (1u << PLY_G) | (1u << PLY_B);
    const unsigned uv = (1u << PLY_U) | (1u << PLY_V);
    if ((schema->mask & positions) != positions ||
        ((schema->mask & normals) && (schema->mask & normals) != normals) ||
        ((schema->mask & rgb) && (schema->mask & rgb) != rgb) ||
        ((schema->mask & uv) && (schema->mask & uv) != uv) ||
        ((schema->mask & (1u << PLY_A)) && (schema->mask & rgb) != rgb)) {
        return MODELIO_PLY_UNSUPPORTED;
    }
    if (schema->mask & uv) {
        schema->attributes |= MODELIO_PLY_UV;
    }
    if (schema->mask & normals) {
        schema->attributes |= MODELIO_PLY_NORMALS;
    }
    if (schema->mask & rgb) {
        schema->attributes |= MODELIO_PLY_RGB;
    }
    if (schema->mask & (1u << PLY_A)) {
        schema->attributes |= MODELIO_PLY_ALPHA;
    }
    return MODELIO_PLY_OK;
}


/* EN: Check initial magic and versioned format line; no default encoding.
 * RU: Проверить магию и версионный format; без кодировки по умолчанию. */
static modelio_ply_status start(PlyCursor *cursor, PlySchema *schema)
{
    PlySpan line;
    PlySpan format;
    PlySpan version;
    if (!line_read(cursor, &line) || !equals(token(&line), "ply") || token(&line).size ||
        !line_read(cursor, &line) || !equals(token(&line), "format")) {
        return MODELIO_PLY_MALFORMED;
    }
    format = token(&line);
    version = token(&line);
    if (!version.size || token(&line).size) {
        return MODELIO_PLY_MALFORMED;
    }
    if (!equals(version, "1.0")) {
        return MODELIO_PLY_UNSUPPORTED;
    }
    if (equals(format, "ascii")) {
        schema->format = PLY_ASCII;
    } else if (equals(format, "binary_little_endian")) {
        schema->format = PLY_LE;
    } else if (equals(format, "binary_big_endian")) {
        schema->format = PLY_BE;
    } else {
        return MODELIO_PLY_UNSUPPORTED;
    }
    return MODELIO_PLY_OK;
}


/* EN/RU: Contract/Договор — ply_private.h. */
modelio_ply_status modelio_ply_header(const unsigned char *data, size_t size, PlySchema *out)
{
    PlySchema schema;
    PlyCursor cursor;
    PlySpan line;
    int seen_vertex = 0;
    int seen_face = 0;
    modelio_ply_status status;
    memset(&schema, 0, sizeof(schema));
    cursor.data = data;
    cursor.size = size;
    cursor.pos = 0;
    cursor.format = PLY_ASCII;
    status = start(&cursor, &schema);
    if (status != MODELIO_PLY_OK) {
        return status;
    }
    while (line_read(&cursor, &line)) {
        PlySpan kind = token(&line);
        if (equals(kind, "comment") || equals(kind, "obj_info")) {
            continue;
        }
        if (equals(kind, "end_header")) {
            if (token(&line).size || !seen_vertex || (seen_face && schema.face_count_type == PLY_SCALAR_INVALID)) {
                return MODELIO_PLY_MALFORMED;
            }
            status = groups(&schema);
            if (status == MODELIO_PLY_OK) {
                schema.body = cursor.pos;
                *out = schema;
            }
            return status;
        }
        if (equals(kind, "element")) {
            const PlySpan name = token(&line);
            const PlySpan count = token(&line);
            size_t n;
            if (!modelio_ply_unsigned(count, (size_t)-1, &n) || token(&line).size) {
                return MODELIO_PLY_MALFORMED;
            }
            if (!seen_vertex && equals(name, "vertex")) {
                schema.vertices = n;
                seen_vertex = 1;
            } else if (seen_vertex && !seen_face && equals(name, "face")) {
                schema.faces = n;
                seen_face = 1;
            } else {
                return MODELIO_PLY_UNSUPPORTED;
            }
        } else if (equals(kind, "property") && seen_vertex) {
            status = seen_face ? face_property(&schema, line) : vertex_property(&schema, line);
            if (status != MODELIO_PLY_OK) {
                return status;
            }
        } else {
            return MODELIO_PLY_UNSUPPORTED;
        }
    }
    return MODELIO_PLY_MALFORMED;
}
