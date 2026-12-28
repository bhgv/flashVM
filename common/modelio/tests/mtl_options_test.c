/* Copyright (c) 2026 bhgv
 * EN: Independent map option wire fixtures, exact limits and invalid records.
 * RU: Независимые фикстуры опций, точные лимиты и ошибочные записи.
 */
#include "modelio/mtl.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "MTL options:%d: %s\n", __LINE__, #expr); return 0; } } while (0) /* Explicit failure / Явная ошибка. */

/* EN: Mixed order and arity; original paths and independent expected wire.
 * RU: Смешанный порядок и число полей; исходные пути и ожидаемые байты. */
static const char input[] = "newmtl stone\n"
    "map_Kd -clamp on -s 2 .5 -t .125 -o -1 2 -mm -.25 1.5 -blendu off -blendv on -cc off -texres 512 stone tiles.png\n"
    "map_bump -imfchan z -bm -0.5 -o 3 4 5 relief.png\n"
    "map_d opacity.png\nnewmtl absent\n";
static const char canonical[] = "# ModelIO MTL\nnewmtl stone\n"
    "map_Kd -o -1.000000000e+00 2.000000000e+00 0.000000000e+00"
    " -s 2.000000000e+00 5.000000000e-01 1.000000000e+00"
    " -t 1.250000000e-01 0.000000000e+00 0.000000000e+00"
    " -mm -2.500000000e-01 1.500000000e+00 -clamp on -blendu off -blendv on -cc off -texres 512 stone tiles.png\n"
    "map_d opacity.png\n"
    "bump -o 3.000000000e+00 4.000000000e+00 5.000000000e+00 -bm -5.000000000e-01 -imfchan z relief.png\n"
    "newmtl absent\n";


/* EN: Assert exact decoded fields/options, path bytes and canonical
 * output; test one-byte under each cap and idempotent round-trip.
 * RU: Сверить поля/опции, байты пути и канонический вывод;
 * проверить лимиты минус байт, повторную запись. */
static int roundtrip(void)
{
    modelio_mtl_library *lib = NULL, *again = NULL;
    const modelio_mtl_map_options *o;
    modelio_mtl_span path;
    size_t budget, n = 0, m = 0;
    void *bytes = NULL, *second = NULL;
    CHECK(modelio_mtl_decode(input, sizeof(input) - 1, 8192, &lib) == MODELIO_MTL_OK);
    CHECK(lib->material_count == 2);
    o = &lib->materials[0].map_options[MODELIO_MTL_MAP_DIFFUSE];
    CHECK(o->present == (MODELIO_MTL_OPT_OFFSET | MODELIO_MTL_OPT_SCALE | MODELIO_MTL_OPT_TURBULENCE |
        MODELIO_MTL_OPT_MM | MODELIO_MTL_OPT_CLAMP | MODELIO_MTL_OPT_BLENDU |
        MODELIO_MTL_OPT_BLENDV | MODELIO_MTL_OPT_CC | MODELIO_MTL_OPT_RESOLUTION));
    CHECK(o->offset[0] == -1 && o->offset[1] == 2 && o->offset[2] == 0);
    CHECK(o->scale[0] == 2 && o->scale[1] == .5f && o->scale[2] == 1);
    CHECK(o->turbulence[0] == .125f && o->turbulence[1] == 0 && o->turbulence[2] == 0);
    CHECK(o->base_gain[0] == -.25f && o->base_gain[1] == 1.5f && o->resolution == 512);
    CHECK(o->switches == (MODELIO_MTL_OPT_CLAMP | MODELIO_MTL_OPT_BLENDV));
    path = lib->materials[0].maps[MODELIO_MTL_MAP_DIFFUSE];
    CHECK(path.size == 15 && memcmp(lib->text + path.offset, "stone tiles.png", path.size) == 0);
    o = &lib->materials[0].map_options[MODELIO_MTL_MAP_BUMP];
    CHECK(o->present == (MODELIO_MTL_OPT_OFFSET | MODELIO_MTL_OPT_BUMP | MODELIO_MTL_OPT_CHANNEL));
    CHECK(o->bump_multiplier == -.5f && o->channel == 'z');
    CHECK(o->offset[0] == 3 && o->offset[1] == 4 && o->offset[2] == 5);
    CHECK(!lib->materials[0].map_options[MODELIO_MTL_MAP_OPACITY].present);
    CHECK(!lib->materials[1].map_options[MODELIO_MTL_MAP_DIFFUSE].present);
    budget = sizeof(*lib) + lib->material_count * sizeof(*lib->materials) + lib->text_size;
    again = lib;
    CHECK(modelio_mtl_decode(input, sizeof(input) - 1, budget - 1, &again) == MODELIO_MTL_LIMIT && again == lib);
    CHECK(modelio_mtl_decode(input, sizeof(input) - 1, budget, &again) == MODELIO_MTL_OK && again != lib);
    modelio_mtl_free(again);
    CHECK(modelio_mtl_encode(lib, sizeof(canonical) - 1, &bytes, &n) == MODELIO_MTL_OK);
    CHECK(n == sizeof(canonical) - 1 && memcmp(bytes, canonical, n) == 0);
    second = bytes;
    m = n;
    CHECK(modelio_mtl_encode(lib, n - 1, &second, &m) == MODELIO_MTL_LIMIT && second == bytes && m == n);
    CHECK(modelio_mtl_decode(bytes, n, budget, &again) == MODELIO_MTL_OK);
    CHECK(modelio_mtl_encode(again, n, &second, &m) == MODELIO_MTL_OK && second != bytes && m == n);
    CHECK(memcmp(second, bytes, n) == 0);
    free(second);
    free(bytes);
    modelio_mtl_free(again);
    modelio_mtl_free(lib);
    return 1;
}


/* EN: Reject malformed/unsupported statements without changing a live output.
 * RU: Отклонить неверные/неподдержанные строки, сохраняя живой результат. */
static int rejects(void)
{
    static const struct {
        const char *source; /* Invalid MTL / Неверный MTL. */
        modelio_mtl_status status; /* Expected result / Эталон. */
    } cases[] = {
        {"newmtl x\nmap_Kd -o", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -o 1", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -s nan file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -s 1e99 file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -mm 1 file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -mm 1 -2", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -o 1 -o 2 file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -cc true file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -clamp on -clamp off file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -imfchan a file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -imfchan rg file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -texres 0 file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -texres -2 file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -texres 999999999999999999999999999 file", MODELIO_MTL_MALFORMED},
        {"newmtl x\nmap_Kd -bm 1 file", MODELIO_MTL_UNSUPPORTED},
        {"newmtl x\nmap_Kd -boost 1 file", MODELIO_MTL_UNSUPPORTED},
        {"newmtl x\nmap_Kd -s 1 -weird file", MODELIO_MTL_UNSUPPORTED},
        {"newmtl x\nmap_Kd -s 1 a\nmap_Kd -o 2 b", MODELIO_MTL_MALFORMED}
    };
    modelio_mtl_library *lib = NULL, *out;
    size_t i;
    CHECK(modelio_mtl_decode(input, sizeof(input) - 1, 8192, &lib) == MODELIO_MTL_OK);
    out = lib;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        CHECK(modelio_mtl_decode(cases[i].source, strlen(cases[i].source), 8192, &out) == cases[i].status && out == lib);
    }
    modelio_mtl_free(lib);
    return 1;
}


/* EN: Reject forged option flags/values on stable lib, preserving out.
 * RU: Отклонить поддельные флаги/значения lib, сохраняя out. */
static int writer_rejects(void)
{
    modelio_mtl_library *lib = NULL;
    modelio_mtl_map_options *o, saved;
    char sentinel;
    void *out = &sentinel;
    size_t size = 123;
    CHECK(modelio_mtl_decode(input, sizeof(input) - 1, 8192, &lib) == MODELIO_MTL_OK);
    o = &lib->materials[0].map_options[MODELIO_MTL_MAP_DIFFUSE];
    saved = *o;
    o->present |= 1u << 15;
    CHECK(modelio_mtl_encode(lib, 8192, &out, &size) == MODELIO_MTL_UNSUPPORTED && out == &sentinel && size == 123);
    *o = saved;
    o->present |= MODELIO_MTL_OPT_BUMP;
    CHECK(modelio_mtl_encode(lib, 8192, &out, &size) == MODELIO_MTL_UNSUPPORTED && out == &sentinel && size == 123);
    *o = saved;
    o->scale[2] = INFINITY;
    CHECK(modelio_mtl_encode(lib, 8192, &out, &size) == MODELIO_MTL_MALFORMED && out == &sentinel && size == 123);
    *o = saved;
    o->resolution = 0;
    CHECK(modelio_mtl_encode(lib, 8192, &out, &size) == MODELIO_MTL_MALFORMED && out == &sentinel && size == 123);
    *o = saved;
    o->present |= MODELIO_MTL_OPT_CHANNEL;
    o->channel = 'a';
    CHECK(modelio_mtl_encode(lib, 8192, &out, &size) == MODELIO_MTL_MALFORMED && out == &sentinel && size == 123);
    *o = saved;
    lib->materials[0].maps[MODELIO_MTL_MAP_DIFFUSE].size = 0;
    CHECK(modelio_mtl_encode(lib, 8192, &out, &size) == MODELIO_MTL_MALFORMED && out == &sentinel && size == 123);
    modelio_mtl_free(lib);
    return 1;
}


/* EN: Exercise independent read/write and rollback fixtures.
 * RU: Выполнить независимые проверки чтения, записи и отката. */
int main(void)
{
    if (!roundtrip() || !rejects() || !writer_rejects()) {
        return 1;
    }
    puts("MTL map options, canonical bytes, retained/output caps and rollback: PASS");
    return 0;
}
