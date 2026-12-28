/* Copyright (c) 2026 bhgv
 * EN: Canonical MTL wire oracle, binary32 round-trip, input mutations and caps.
 * RU: Эталон записи MTL, round-trip binary32, изменения входа и лимиты.
 */
#include "modelio/mtl.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "MTL write:%d: %s\n", __LINE__, #expr); return 0; } } while (0)

/* EN: Input independent of output order, alias and inverse opacity.
 * RU: Вход независим от порядка вывода, псевдонима и обратной непрозрачности. */
static const char input[] = "newmtl x\nmap_bump a b.png\nTr .25\nillum 10\n"
    "Tf 1 0 2\nKa 0 .5 1\nKd 1 0 .25\nKs .125 .5 2\nKe 0 0 .5\n"
    "Ni 1.5\nNs 1000\nmap_Ka a\nmap_Kd b\nmap_Ks c\nmap_Ke d\n"
    "map_Ns e\nmap_d f\ndisp h\ndecal i\nnewmtl x\n";

/* EN: Independent expected canonical wire bytes.
 * RU: Независимые ожидаемые канонические байты. */
static const char expected[] = "# ModelIO MTL\nnewmtl x\n"
    "Ka 0.000000000e+00 5.000000000e-01 1.000000000e+00\n"
    "Kd 1.000000000e+00 0.000000000e+00 2.500000000e-01\n"
    "Ks 1.250000000e-01 5.000000000e-01 2.000000000e+00\n"
    "Ke 0.000000000e+00 0.000000000e+00 5.000000000e-01\n"
    "Tf 1.000000000e+00 0.000000000e+00 2.000000000e+00\n"
    "Ns 1.000000000e+03\nNi 1.500000000e+00\nd 7.500000000e-01\nillum 10\n"
    "map_Ka a\nmap_Kd b\nmap_Ks c\nmap_Ke d\nmap_Ns e\nmap_d f\n"
    "bump a b.png\ndisp h\ndecal i\nnewmtl x\n";


/* EN: Check exact bytes, output cap and repeat encoding after decode.
 * RU: Точные байты, лимит вывода и повторная запись после чтения. */
static int canonical(void)
{
    modelio_mtl_library *lib = NULL;
    modelio_mtl_library *again = NULL;
    void *bytes = NULL;
    void *second = NULL;
    size_t count = 0, size2 = 0, index = 57;
    CHECK(modelio_mtl_decode(input, sizeof(input) - 1, 8192, &lib) == MODELIO_MTL_OK);
    CHECK(modelio_mtl_encode(lib, sizeof(expected) - 1, &bytes, &count) == MODELIO_MTL_OK);
    CHECK(count == sizeof(expected) - 1 && memcmp(bytes, expected, count) == 0);
    second = bytes;
    size2 = count;
    CHECK(modelio_mtl_encode(lib, count - 1, &second, &size2) == MODELIO_MTL_LIMIT);
    CHECK(second == bytes && size2 == count);
    CHECK(modelio_mtl_decode(bytes, count, 8192, &again) == MODELIO_MTL_OK);
    CHECK(modelio_mtl_find(again, "x", 1, &index) == MODELIO_MTL_AMBIGUOUS && index == 57);
    CHECK(again->material_count == 2 && !again->materials[1].present &&
        again->materials[1].opacity == 1 && again->materials[1].optical_density == 1);
    CHECK(modelio_mtl_encode(again, count, &second, &size2) == MODELIO_MTL_OK);
    CHECK(second != bytes && size2 == count && memcmp(second, bytes, count) == 0);
    free(second);
    free(bytes);
    modelio_mtl_free(again);
    modelio_mtl_free(lib);
    return 1;
}


/* EN: Validate all supported extreme scalars and absence semantics.
 * RU: Проверить крайние скаляры и семантику отсутствия свойств. */
static int extremes(void)
{
    modelio_mtl_library *lib = NULL, *again = NULL;
    void *bytes = NULL;
    size_t count = 0;
    float tiny = nextafterf(0.0f, 1.0f);
    CHECK(modelio_mtl_decode("newmtl z", 8, 1024, &lib) == MODELIO_MTL_OK);
    lib->materials[0].present = MODELIO_MTL_KD | MODELIO_MTL_NI | MODELIO_MTL_OPACITY | MODELIO_MTL_ILLUM;
    lib->materials[0].diffuse[0] = FLT_MAX;
    lib->materials[0].diffuse[1] = tiny;
    lib->materials[0].diffuse[2] = -0.0f;
    lib->materials[0].optical_density = tiny;
    lib->materials[0].opacity = 0.0f;
    lib->materials[0].illumination = 0;
    lib->materials[0].shininess = NAN; /* Absent field ignored / Отсутствующее свойство. */
    CHECK(modelio_mtl_encode(lib, 8192, &bytes, &count) == MODELIO_MTL_OK);
    CHECK(modelio_mtl_decode(bytes, count, 1024, &again) == MODELIO_MTL_OK);
    CHECK(again->materials[0].diffuse[0] == FLT_MAX &&
        again->materials[0].diffuse[1] == tiny &&
        signbit(again->materials[0].diffuse[2]) &&
        again->materials[0].optical_density == tiny &&
        again->materials[0].opacity == 0.0f && again->materials[0].illumination == 0 &&
        again->materials[0].present == lib->materials[0].present &&
        again->materials[0].shininess == 0.0f);
    free(bytes);
    modelio_mtl_free(lib);
    modelio_mtl_free(again);
    return 1;
}


/* EN: Exercise a forged record or invalid span with unchanged outputs.
 * RU: Проверить поддельную запись или диапазон с неизменными результатами. */
static int failure(modelio_mtl_library *lib, modelio_mtl_status result)
{
    char sentinel;
    void *out = &sentinel;
    size_t size = 333;
    CHECK(modelio_mtl_encode(lib, 16384, &out, &size) == result);
    CHECK(out == &sentinel && size == 333);
    return 1;
}


/* EN: Cover malformed names, injection characters, map options, all ranges.
 * RU: Некорректные имена, внедрение строк, опции карт и все диапазоны. */
static int invalid(void)
{
    modelio_mtl_library *lib = NULL;
    modelio_mtl_material saved;
    modelio_mtl_material *m;
    unsigned i;
    const unsigned char bad[] = {' ', '\t', '\r', '\n', '\v', 0, '#', 127, '\\'};
    CHECK(modelio_mtl_decode(input, sizeof(input) - 1, 8192, &lib) == MODELIO_MTL_OK);
    m = lib->materials;
    saved = *m;
    m->name.size = 0;
    CHECK(failure(lib, MODELIO_MTL_MALFORMED));
    *m = saved;
    m->name.offset = SIZE_MAX;
    CHECK(failure(lib, MODELIO_MTL_MALFORMED));
    *m = saved;
    m->maps[0].size = SIZE_MAX;
    CHECK(failure(lib, MODELIO_MTL_MALFORMED));
    *m = saved;
    for (i = 0; i < sizeof(bad); ++i) {
        char original = lib->text[m->name.offset];
        lib->text[m->name.offset] = (char)bad[i];
        CHECK(failure(lib, MODELIO_MTL_MALFORMED));
        lib->text[m->name.offset] = original;
    }
    lib->text[m->maps[0].offset] = '-';
    CHECK(failure(lib, MODELIO_MTL_UNSUPPORTED));
    lib->text[m->maps[0].offset] = 'a';
    m->present |= 1u << 20;
    CHECK(failure(lib, MODELIO_MTL_UNSUPPORTED));
    *m = saved;
    m->specular[0] = INFINITY;
    CHECK(failure(lib, MODELIO_MTL_MALFORMED));
    *m = saved;
    m->opacity = -0.1f;
    CHECK(failure(lib, MODELIO_MTL_MALFORMED));
    *m = saved;
    m->opacity = 1.1f;
    CHECK(failure(lib, MODELIO_MTL_MALFORMED));
    *m = saved;
    m->optical_density = 0;
    CHECK(failure(lib, MODELIO_MTL_MALFORMED));
    *m = saved;
    m->shininess = 1001.0f;
    CHECK(failure(lib, MODELIO_MTL_MALFORMED));
    *m = saved;
    m->illumination = 11;
    CHECK(failure(lib, MODELIO_MTL_MALFORMED));
    *m = saved;
    {
        modelio_mtl_library fake = *lib;
        fake.materials = NULL;
        CHECK(failure(&fake, MODELIO_MTL_ARGUMENT));
        fake = *lib;
        fake.material_count = SIZE_MAX;
        CHECK(failure(&fake, MODELIO_MTL_ARGUMENT));
        fake = *lib;
        fake.text = NULL;
        CHECK(failure(&fake, MODELIO_MTL_ARGUMENT));
    }
    CHECK(failure(NULL, MODELIO_MTL_ARGUMENT));
    modelio_mtl_free(lib);
    return 1;
}


/* EN: Empty output is a valid MTL comment with a predictable byte count.
 * RU: Пустая библиотека выводится допустимым комментарием с точной длиной. */
static int empty(void)
{
    modelio_mtl_library lib = {NULL, 0, NULL, 0};
    static const char header[] = "# ModelIO MTL\n";
    void *out = NULL;
    size_t size = 0;
    CHECK(modelio_mtl_encode(&lib, sizeof(header) - 1, &out, &size) == MODELIO_MTL_OK);
    CHECK(size == sizeof(header) - 1 && memcmp(out, header, size) == 0);
    CHECK(modelio_mtl_encode(&lib, sizeof(header) - 2, &out, &size) == MODELIO_MTL_LIMIT);
    CHECK(modelio_mtl_encode(&lib, size, NULL, &size) == MODELIO_MTL_ARGUMENT);
    CHECK(modelio_mtl_encode(&lib, size, &out, NULL) == MODELIO_MTL_ARGUMENT);
    free(out);
    return 1;
}


/* EN/RU: Run independent tests / Выполнить независимые тесты. */
int main(void)
{
    if (!canonical() || !extremes() || !invalid() || !empty()) {
        return 1;
    }
    puts("MTL canonical export, exact caps, binary32 edges and rollback: PASS");
    return 0;
}
