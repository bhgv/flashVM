/* Copyright (c) 2026 bhgv
 * EN: Check standalone scene linking and path bounds without either VM.
 * RU: Проверить линковку сцен и рамки контуров без обеих VM.
 */
#include "swl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>


/* EN: Capture the sole complete callback for comparison.
 * RU: Скопировать единый результат для последующего сравнения. */
typedef struct
{
    unsigned char *data; /* Owned copy. / Собственные байты. */
    size_t size;         /* Exact SWF byte count. / Число байтов SWF. */
} Result;


/* EN: Copy borrowed data into the caller's empty test Result.
 * RU: Скопировать заимствованные данные в пустой Result. */
static int copy(void *user, const unsigned char *data, size_t size)
{
    Result *result = user;
    if (result->data)
    {
        return 0;
    }
    result->data = malloc(size);
    if (!result->data)
    {
        return 0;
    }
    result->size = size;
    memcpy(result->data, data, size);
    return 1;
}


/* EN: Inflate the CWS body and compare it byte for byte with the FWS body.
 * RU: Распаковать тело CWS и сравнить побайтно с FWS. */
static int same_movie(const Result *fws, const Result *cws)
{
    if (fws->size < 9 || cws->size < 9 || memcmp(fws->data, "FWS\010", 4) ||
        memcmp(cws->data, "CWS\010", 4) || memcmp(fws->data + 4, cws->data + 4, 4))
    {
        return 0;
    }
    unsigned char body[4096];
    uLongf amount = sizeof(body);
    return uncompress(body, &amount, cws->data + 8, (uLong)(cws->size - 8)) == Z_OK &&
        amount == fws->size - 8 && !memcmp(body, fws->data + 8, amount);
}


/* EN: Compare a fractional brush-like contour with its absolute twip grid.
 * The bounding extrema are already on the grid in both inputs.
 * RU: Сравнить дробный контур мазка с контуром на сетке абсолютных твипов.
 * Крайние координаты рамки лежат на сетке в обоих вариантах. */
static int stable_contour(void)
{
    const char fractional[] =
        "SWLP1 24 1 S 1 2382532 255 -1 -1 255 0 "
        "M 10 10 L 15.027 10.026 L 30.074 10.002 Q 50.019 10.024 60.006 25.028 "
        "C 70 40 56 56 40 56 L 40.028 48.027 Q 62.02 49.974 60 40 "
        "L 15.027 18.026 L 10 18 Z ; P 1 1 1 0 0 1 0 0 ink F E";
    const char rounded[] =
        "SWLP1 24 1 S 1 2382532 255 -1 -1 255 0 "
        "M 10 10 L 15.05 10.05 L 30.05 10 Q 50 10 60 25.05 "
        "C 70 40 56 56 40 56 L 40.05 48.05 Q 62 49.95 60 40 "
        "L 15.05 18.05 L 10 18 Z ; P 1 1 1 0 0 1 0 0 ink F E";
    Result original = {0};
    Result snapped = {0};
    int ok = swl_link_scene(fractional, sizeof(fractional) - 1, 0, copy, &original, NULL, 0) &&
        swl_link_scene(rounded, sizeof(rounded) - 1, 0, copy, &snapped, NULL, 0) &&
        original.size == snapped.size && !memcmp(original.data, snapped.data, original.size);
    if (!ok)
    {
        fprintf(stderr, "fractional contour drifted away from the absolute twip grid\n");
    }
    free(original.data);
    free(snapped.data);
    return ok;
}


/* EN: Cover strokes, gradient, quadratic and cubic paths, sprite, button,
 * named placement and label, then reject invalid input before the callback.
 * RU: Проверить обводку, градиент, обе кривые, спрайт, кнопку, имя и метку;
 * неверный вход должен завершиться до вызова записи. */
int main(void)
{
    const char plan[] =
        "SWLP1 24 2\n"
        "S 1 16711680 128 65280 128 255 2 M -10.25 0 Q 20 30 40 0 C 25 -15 5 -10 -10.25 0 Z ;\n"
        "T 2 1 P 1 1 1 0 0 1 0 0 colored-child F E\n"
        "X 1 2 Clip.One\n"
        "H 3 2 1 -1\n"
        "P 3 1 1 0 0 1 20 30 button.one L Frame.One A 0700 F\n"
        "D 1 F E\n";
    const char malformed[] = "SWLP1 24 2 T 4 1 T 5 1 E E";
    const char path[] = "M 3.25 -2 Q 8 10 5 4 C -4 5 2 7 11 3 Z ;";
    char error[128] = {0};
    Result plain = {0};
    Result compressed = {0};
    Result rejected = {0};
    double box[4] = {0};
    int ok = swl_link_scene(plan, sizeof(plan) - 1, 0, copy, &plain, error, sizeof(error)) &&
        swl_link_scene(plan, sizeof(plan) - 1, 1, copy, &compressed, error, sizeof(error)) &&
        same_movie(&plain, &compressed) &&
        swl_scene_bounds(path, sizeof(path) - 1, box) &&
        box[0] == -4 && box[1] == -2 && box[2] == 11 && box[3] == 10;
    if (!ok)
    {
        fprintf(stderr, "scene layout or compression mismatch: %s\n", error);
    }
    if (swl_link_scene(malformed, sizeof(malformed) - 1, 0, copy, &rejected, error, sizeof(error)) ||
        rejected.data || swl_scene_bounds(path, sizeof(path) - 2, box) || box[0] != -4)
    {
        fprintf(stderr, "malformed scene reached the writer or changed bounds\n");
        ok = 0;
    }
    free(plain.data);
    free(compressed.data);
    free(rejected.data);
    return stable_contour() && ok ? 0 : 1;
}
