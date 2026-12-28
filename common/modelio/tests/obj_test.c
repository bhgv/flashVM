/* Copyright (c) 2026 bhgv
 * EN: OBJ polygon and independent index tests, exact budgets and rollback.
 * RU: Проверки многоугольников OBJ и независимых индексов, лимитов и отката.
 */
#include "modelio/obj.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "OBJ test:%d: %s\n", __LINE__, #expr); return 0; } } while (0)

/* EN: Source fixture only, no binary or compiled mesh in the repository.
 * RU: Только исходный пример, без бинарной или скомпилированной модели.
 */
static const char fixture[] =
    "# original concave polygon / исходный вогнутый многоугольник\r\n"
    "mtllib data/materials.mtl\n"
    "o model\r"
    "v 0 -0.0 0\n"
    "v 3 0 0 2\n"
    "v 3 3 0\n"
    "v 1 1 0\n"
    "v 0 3 0\n"
    "vt .25\nvt 0.5 0.75\nvt 1 1 2\n"
    "vn 0 0 1\n"
    "g front detail\n"
    "s 1\n"
    "usemtl металл\n"
    "f -5/1/1 -4//-1 -3/2 -2 -1/3/1 # concave: keep all five corners\n"
    "g\n"
    "usemtl next\n"
    "f 1 2 4\n"
    "s off";

static size_t mesh_size(const modelio_obj_mesh *m)
{
    return sizeof(*m) + m->position_count * sizeof(*m->positions) +
        m->texcoord_count * sizeof(*m->texcoords) + m->normal_count * sizeof(*m->normals) +
        m->face_count * sizeof(*m->faces) + m->corner_count * sizeof(*m->corners) +
        m->directive_count * sizeof(*m->directives) + m->names_size;
}

static int floats_equal(float a, float b)
{
    return a == b && (a != 0.0f || !!signbit(a) == !!signbit(b));
}


/* EN: Compare semantic fields rather than struct padding.
 * RU: Сравнить смысловые поля вместо padding структуры.
 */
static int same_mesh(const modelio_obj_mesh *a, const modelio_obj_mesh *b)
{
    size_t i;
    unsigned j;
    CHECK(a->position_count == b->position_count && a->texcoord_count == b->texcoord_count &&
        a->normal_count == b->normal_count && a->corner_count == b->corner_count &&
        a->face_count == b->face_count && a->directive_count == b->directive_count &&
        a->names_size == b->names_size);
    for (i = 0; i < a->position_count; ++i) {
        CHECK(a->positions[i].components == b->positions[i].components);
        for (j = 0; j < 4; ++j) {
            CHECK(floats_equal(a->positions[i].xyzw[j], b->positions[i].xyzw[j]));
        }
    }
    for (i = 0; i < a->texcoord_count; ++i) {
        CHECK(a->texcoords[i].components == b->texcoords[i].components);
        for (j = 0; j < 3; ++j) {
            CHECK(floats_equal(a->texcoords[i].uvw[j], b->texcoords[i].uvw[j]));
        }
    }
    for (i = 0; i < a->normal_count; ++i) {
        for (j = 0; j < 3; ++j) {
            CHECK(floats_equal(a->normals[i].xyz[j], b->normals[i].xyz[j]));
        }
    }
    for (i = 0; i < a->corner_count; ++i) {
        CHECK(a->corners[i].position == b->corners[i].position &&
            a->corners[i].texcoord == b->corners[i].texcoord &&
            a->corners[i].normal == b->corners[i].normal);
    }
    for (i = 0; i < a->face_count; ++i) {
        CHECK(a->faces[i].first_corner == b->faces[i].first_corner &&
            a->faces[i].corner_count == b->faces[i].corner_count);
    }
    for (i = 0; i < a->directive_count; ++i) {
        CHECK(a->directives[i].kind == b->directives[i].kind &&
            a->directives[i].first_face == b->directives[i].first_face &&
            a->directives[i].name_offset == b->directives[i].name_offset &&
            a->directives[i].name_size == b->directives[i].name_size);
    }
    CHECK(a->names_size == 0 || !memcmp(a->names, b->names, a->names_size));
    return 1;
}

static int roundtrip(void)
{
    modelio_obj_mesh *a = NULL;
    modelio_obj_mesh *b = NULL;
    void *encoded = NULL;
    void *repeat = NULL;
    size_t size = 0;
    size_t again = 0;
    CHECK(modelio_obj_decode(fixture, sizeof(fixture) - 1, 8192, &a) == MODELIO_OBJ_OK);
    CHECK(a->position_count == 5 && a->texcoord_count == 3 && a->normal_count == 1 &&
        a->corner_count == 8 && a->face_count == 2 && a->directive_count == 8);
    CHECK(a->positions[1].components == 4 && a->positions[1].xyzw[3] == 2 &&
        signbit(a->positions[0].xyzw[1]) && a->texcoords[2].uvw[2] == 2);
    CHECK(a->faces[0].corner_count == 5 && a->faces[1].first_corner == 5 &&
        a->faces[1].corner_count == 3);
    CHECK(a->corners[0].position == 0 && a->corners[0].texcoord == 0 && a->corners[0].normal == 0);
    CHECK(a->corners[1].position == 1 && a->corners[1].texcoord == MODELIO_OBJ_NO_INDEX &&
        a->corners[1].normal == 0 && a->corners[2].texcoord == 1 &&
        a->corners[2].normal == MODELIO_OBJ_NO_INDEX && a->corners[3].position == 3 &&
        a->corners[3].normal == MODELIO_OBJ_NO_INDEX && a->corners[3].texcoord == MODELIO_OBJ_NO_INDEX);
    CHECK(a->directives[0].kind == MODELIO_OBJ_MATERIAL_LIBRARY &&
        a->directives[5].kind == MODELIO_OBJ_GROUP && a->directives[5].name_size == 0 &&
        a->directives[7].first_face == 2);
    CHECK(modelio_obj_decode(fixture, sizeof(fixture) - 1, mesh_size(a) - 1, &b) == MODELIO_OBJ_LIMIT && !b);
    CHECK(modelio_obj_decode(fixture, sizeof(fixture) - 1, mesh_size(a), &b) == MODELIO_OBJ_OK);
    CHECK(same_mesh(a, b));
    modelio_obj_free(b); b = NULL;
    CHECK(modelio_obj_encode(a, 8192, &encoded, &size) == MODELIO_OBJ_OK && size > 0);
    CHECK(modelio_obj_encode(a, size - 1, &repeat, &again) == MODELIO_OBJ_LIMIT && !repeat && !again);
    CHECK(modelio_obj_decode(encoded, size, mesh_size(a), &b) == MODELIO_OBJ_OK);
    CHECK(same_mesh(a, b));
    CHECK(modelio_obj_encode(b, size, &repeat, &again) == MODELIO_OBJ_OK &&
        size == again && !memcmp(encoded, repeat, size));
    modelio_obj_free_bytes(encoded); modelio_obj_free_bytes(repeat);
    modelio_obj_free(a); modelio_obj_free(b);
    puts("ModelIO OBJ polygon, relative indices, metadata and exact roundtrip: PASS");
    return 1;
}

static int errors(void)
{
    static const char *const malformed[] = {
        "v 0 0\n", "v nan 0 0\n", "v 1e500 0 0\n", "v 0 0 0 1 2\n",
        "v 0 0 0\nf 0 1 1\n", "v 0 0 0\nf -2 1 1\n",
        "v 0 0 0\nf 2 1 1\n", "v 0 0 0\nf 1/ 1 1\n",
        "v 0 0 0\nf 1// 1 1\n", "v 0 0 0\nf 1/1 1 1\n",
        "v 0 0 0\nf 1/1/1/1 1 1\n", "v 0 0 0\nf 1 1\n",
        "v 0 0 0\nf 9999999999999999999999999999999 1 1\n",
        "usemtl\n", "mtllib\n", "s\n", "vt 1 2 3 4\n", "vn 0 1\n"
    };
    static const char *const unsupported[] = {"curv 1 2\n", "l 1 2\n", "p 1\n", "v 0 0 \\\n0\n"};
    static const char embedded_nul[] = {'v',' ','0',' ','0',' ',0,'\n'};
    modelio_obj_mesh sentinel;
    modelio_obj_mesh *m = &sentinel;
    modelio_obj_mesh *a = NULL;
    void *out = &sentinel;
    size_t size = 17;
    size_t i;
    for (i = 0; i < sizeof(malformed) / sizeof(malformed[0]); ++i) {
        CHECK(modelio_obj_decode(malformed[i], strlen(malformed[i]), 8192, &m) == MODELIO_OBJ_MALFORMED && m == &sentinel);
    }
    for (i = 0; i < sizeof(unsupported) / sizeof(unsupported[0]); ++i) {
        CHECK(modelio_obj_decode(unsupported[i], strlen(unsupported[i]), 8192, &m) == MODELIO_OBJ_UNSUPPORTED && m == &sentinel);
    }
    CHECK(modelio_obj_decode(embedded_nul, sizeof(embedded_nul), 8192, &m) == MODELIO_OBJ_MALFORMED && m == &sentinel);
    CHECK(modelio_obj_decode("", 0, sizeof(*a)-1, &m) == MODELIO_OBJ_LIMIT && m == &sentinel);
    CHECK(modelio_obj_decode("", 0, sizeof(*a), &a) == MODELIO_OBJ_OK && a->face_count == 0);
    modelio_obj_free(a); a = NULL;
    CHECK(modelio_obj_decode(fixture, sizeof(fixture) - 1, 8192, &a) == MODELIO_OBJ_OK);
    a->corners[0].position = a->position_count;
    CHECK(modelio_obj_encode(a, 8192, &out, &size) == MODELIO_OBJ_MALFORMED && out == &sentinel && size == 17);
    a->corners[0].position = 0;
    a->faces[1].first_corner = 4;
    CHECK(modelio_obj_encode(a, 8192, &out, &size) == MODELIO_OBJ_MALFORMED && out == &sentinel && size == 17);
    a->faces[1].first_corner = 5;
    a->names[0] = '\n';
    CHECK(modelio_obj_encode(a, 8192, &out, &size) == MODELIO_OBJ_MALFORMED && out == &sentinel && size == 17);
    modelio_obj_free(a);
    puts("ModelIO OBJ malformed/unsupported, bounds and transactional output: PASS");
    return 1;
}

/* EN: Exhaust line truncations and one-byte mutations; successful decodes
 * must remain valid after canonical encoding. No external fuzzer needed.
 * RU: Проверить усечения и однобайтовые изменения; успешное чтение должно
 * сохранять модель при канонической записи. Внешний фаззер не нужен.
 */
static int mutations(void)
{
    char input[sizeof(fixture) - 1];
    size_t i;
    for (i = 0; i < sizeof(input) * 2; ++i) {
        size_t length = sizeof(input);
        modelio_obj_mesh *m = NULL;
        modelio_obj_status status;
        memcpy(input, fixture, sizeof(input));
        if (i < sizeof(input)) {
            length = i;
        } else {
            input[i - sizeof(input)] = (char)((i * 73u) & 255u);
        }
        status = modelio_obj_decode(input, length, 8192, &m);
        if (status == MODELIO_OBJ_OK) {
            void *out = NULL;
            size_t size = 0;
            modelio_obj_mesh *other = NULL;
            CHECK(modelio_obj_encode(m, 16384, &out, &size) == MODELIO_OBJ_OK);
            CHECK(modelio_obj_decode(out, size, 8192, &other) == MODELIO_OBJ_OK);
            CHECK(same_mesh(m, other));
            modelio_obj_free_bytes(out);
            modelio_obj_free(m);
            modelio_obj_free(other);
        } else {
            CHECK(m == NULL);
        }
    }
    puts("ModelIO OBJ truncation and mutation roundtrip: PASS");
    return 1;
}

int main(void)
{
    return roundtrip() && errors() && mutations() ? 0 : 1;
}
