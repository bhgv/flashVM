/* Copyright (c) 2026 bhgv
 * EN: Independent MTL properties, exact budget, duplicate names and OBJ join.
 * RU: Независимые свойства MTL, точный лимит, дубликаты имён и связь OBJ.
 */
#include "modelio/mtl.h"
#include "modelio/obj.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "MTL test:%d: %s\n", __LINE__, #expr); return 0; } } while (0)

static const char fixture[] =
    "# original materials / исходные материалы\r\n"
    "newmtl металл polished\r"
    "Ka .125 0 1\nKd 0.25 .5 .75\nKs 1 1 2\nKe 0 1e-1 .5\nTf 1 0 0\n"
    "Ns 1000\nNi 1.5\nTr .25 # inverse opacity / обратная непрозрачность\nillum 10\n"
    "map_Ka ambient.png\nmap_Kd ../textures/metal plate.png\nmap_Ks spec.png\nmap_Ke emission.png\n"
    "map_Ns gloss.png\nmap_d alpha.png\nmap_bump bump.png\ndisp height.png\ndecal decal.png\n"
    "newmtl empty\nnewmtl translucent\nd .125";


/* EN/RU: Compare exact retained bytes / Сверить точные байты. */
static int name_is(const modelio_mtl_library *lib, modelio_mtl_span s, const char *name)
{
    return s.size == strlen(name) && s.offset <= lib->text_size &&
        s.size <= lib->text_size - s.offset && memcmp(lib->text + s.offset, name, s.size) == 0;
}


/* EN: Check independently given constants and all map types; no round-trip oracle.
 * RU: Проверить независимо заданные константы и все карты; без round-trip. */
static int properties(void)
{
    modelio_mtl_library *lib = NULL;
    modelio_mtl_library *again = NULL;
    const modelio_mtl_material *m;
    size_t budget, i, index = 99;
    static const char *const paths[] = {"ambient.png", "../textures/metal plate.png", "spec.png", "emission.png",
        "gloss.png", "alpha.png", "bump.png", "height.png", "decal.png"};
    CHECK(modelio_mtl_decode(fixture, sizeof(fixture) - 1, 8192, &lib) == MODELIO_MTL_OK);
    CHECK(lib->material_count == 3);
    m = lib->materials;
    CHECK(name_is(lib, m[0].name, "металл polished"));
    CHECK(m[0].present == (MODELIO_MTL_KA | MODELIO_MTL_KD | MODELIO_MTL_KS | MODELIO_MTL_KE |
        MODELIO_MTL_TF | MODELIO_MTL_NS | MODELIO_MTL_NI | MODELIO_MTL_OPACITY | MODELIO_MTL_ILLUM));
    CHECK(m[0].ambient[0] == .125f && m[0].ambient[1] == 0 && m[0].ambient[2] == 1);
    CHECK(m[0].diffuse[0] == .25f && m[0].diffuse[1] == .5f && m[0].diffuse[2] == .75f);
    CHECK(m[0].specular[2] == 2 && m[0].emissive[1] == .1f && m[0].transmission[0] == 1);
    CHECK(m[0].shininess == 1000 && m[0].optical_density == 1.5f && m[0].opacity == .75f && m[0].illumination == 10);
    for (i = 0; i < MODELIO_MTL_MAP_COUNT; ++i) {
        CHECK(name_is(lib, m[0].maps[i], paths[i]) && m[1].maps[i].size == 0);
    }
    CHECK(name_is(lib, m[1].name, "empty") && !m[1].present && m[1].opacity == 1 && m[1].optical_density == 1);
    CHECK(name_is(lib, m[2].name, "translucent") && m[2].present == MODELIO_MTL_OPACITY && m[2].opacity == .125f);
    CHECK(modelio_mtl_find(lib, "empty", 5, &index) == MODELIO_MTL_OK && index == 1);
    CHECK(modelio_mtl_find(lib, "Empty", 5, &index) == MODELIO_MTL_NOT_FOUND && index == 1);
    budget = sizeof(*lib) + lib->material_count * sizeof(*lib->materials) + lib->text_size;
    again = lib;
    CHECK(modelio_mtl_decode(fixture, sizeof(fixture) - 1, budget - 1, &again) == MODELIO_MTL_LIMIT && again == lib);
    CHECK(modelio_mtl_decode(fixture, sizeof(fixture) - 1, budget, &again) == MODELIO_MTL_OK && again != lib);
    CHECK(again->text_size == lib->text_size && memcmp(again->text, lib->text, lib->text_size) == 0);
    modelio_mtl_free(again);
    modelio_mtl_free(lib);
    return 1;
}


/* EN: Resolve exact OBJ usemtl bytes, preserve names and reject ambiguity.
 * RU: Разрешить точные байты usemtl OBJ, сохранить имена и отклонить неоднозначность. */
static int join(void)
{
    static const char obj[] = "mtllib data/materials.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl металл polished\nf 1 2 3\n";
    static const char duplicates[] = "newmtl x\nnewmtl y\nnewmtl x\n";
    modelio_obj_mesh *mesh = NULL;
    modelio_mtl_library *lib = NULL;
    size_t index = 45;
    const modelio_obj_directive *d;
    CHECK(modelio_obj_decode(obj, sizeof(obj) - 1, 8192, &mesh) == MODELIO_OBJ_OK);
    CHECK(mesh->directive_count == 2 && mesh->face_count == 1);
    d = &mesh->directives[1];
    CHECK(d->kind == MODELIO_OBJ_USE_MATERIAL && d->first_face == 0);
    CHECK(modelio_mtl_decode(fixture, sizeof(fixture) - 1, 8192, &lib) == MODELIO_MTL_OK);
    CHECK(modelio_mtl_find(lib, mesh->names + d->name_offset, d->name_size, &index) == MODELIO_MTL_OK && index == 0);
    modelio_obj_free(mesh);
    modelio_mtl_free(lib);
    CHECK(modelio_mtl_decode(duplicates, sizeof(duplicates) - 1, 8192, &lib) == MODELIO_MTL_OK);
    CHECK(lib->material_count == 3);
    CHECK(modelio_mtl_find(lib, "y", 1, &index) == MODELIO_MTL_OK && index == 1);
    CHECK(modelio_mtl_find(lib, "x", 1, &index) == MODELIO_MTL_AMBIGUOUS && index == 1);
    CHECK(modelio_mtl_find(lib, "z", 1, &index) == MODELIO_MTL_NOT_FOUND && index == 1);
    modelio_mtl_free(lib);
    return 1;
}


/* EN: Every rejected input preserves a known live output pointer.
 * RU: Каждый отклонённый вход сохраняет известный живой указатель. */
static int errors(void)
{
    static const struct {
        const char *source; /* Bad input / Неверный вход. */
        modelio_mtl_status result; /* Expected status / Эталонный статус. */
    } cases[] = {
        {"Kd 0 0 0", MODELIO_MTL_MALFORMED},
        {"newmtl", MODELIO_MTL_MALFORMED},
        {"newmtl a\nKd 1 2", MODELIO_MTL_MALFORMED},
        {"newmtl a\nKd 1 2 3 4", MODELIO_MTL_MALFORMED},
        {"newmtl a\nKd 1 -2 0", MODELIO_MTL_MALFORMED},
        {"newmtl a\nKd nan 0 0", MODELIO_MTL_MALFORMED},
        {"newmtl a\nKd 1e99 0 0", MODELIO_MTL_MALFORMED},
        {"newmtl a\nKd 1 0 0\nKd 0 0 0", MODELIO_MTL_MALFORMED},
        {"newmtl a\nNs 1001", MODELIO_MTL_MALFORMED},
        {"newmtl a\nNi 0", MODELIO_MTL_MALFORMED},
        {"newmtl a\nd 2", MODELIO_MTL_MALFORMED},
        {"newmtl a\nd .5\nTr .5", MODELIO_MTL_MALFORMED},
        {"newmtl a\nillum 11", MODELIO_MTL_MALFORMED},
        {"newmtl a\nillum 1.0", MODELIO_MTL_MALFORMED},
        {"newmtl a\nmap_Kd", MODELIO_MTL_MALFORMED},
        {"newmtl a\nbump a\nmap_bump b", MODELIO_MTL_MALFORMED},
        {"newmtl a\nmap_Kd -unknown 1 file.png", MODELIO_MTL_UNSUPPORTED},
        {"newmtl a\nKd xyz 1 1 1", MODELIO_MTL_UNSUPPORTED},
        {"newmtl a\nKa spectral a.rfl", MODELIO_MTL_UNSUPPORTED},
        {"newmtl a\nd -halo 1", MODELIO_MTL_UNSUPPORTED},
        {"newmtl a\nPr .4", MODELIO_MTL_UNSUPPORTED},
        {"newmtl a\nmap_Kd a\\\n", MODELIO_MTL_UNSUPPORTED},
        {"newmtl a\v", MODELIO_MTL_MALFORMED}
    };
    static const char nul[] = {'n','e','w','m','t','l',' ','a','\0','b'};
    size_t i;
    modelio_mtl_library *lib = NULL;
    modelio_mtl_library *out;
    CHECK(modelio_mtl_decode("", 0, sizeof(*lib), &lib) == MODELIO_MTL_OK &&
        !lib->material_count && !lib->text_size);
    out = lib;
    for (i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        CHECK(modelio_mtl_decode(cases[i].source, strlen(cases[i].source), 8192, &out) == cases[i].result && out == lib);
    }
    CHECK(modelio_mtl_decode(nul, sizeof(nul), 8192, &out) == MODELIO_MTL_MALFORMED && out == lib);
    CHECK(modelio_mtl_decode("", 0, sizeof(*lib) - 1, &out) == MODELIO_MTL_LIMIT && out == lib);
    CHECK(modelio_mtl_decode(NULL, 0, 8192, &out) == MODELIO_MTL_ARGUMENT && out == lib);
    modelio_mtl_free(lib);
    modelio_mtl_free(NULL);
    return 1;
}


/* EN/RU: Run independent fixtures / Выполнить независимые проверки. */
int main(void)
{
    if (!properties() || !join() || !errors()) {
        return 1;
    }
    puts("MTL properties, names, map spans, OBJ join, budget and rollback: PASS");
    return 0;
}
