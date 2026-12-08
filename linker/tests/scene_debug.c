/* Copyright (c) 2026 bhgv
 * EN: Verify the linker-produced FWS/SWD association and export a local-player fixture.
 * RU: Проверить соответствие FWS и SWD линкера и выдать данные для локального плеера.
 */
#include "swl.h"
#include <stdio.h>
#include <string.h>


/* EN: Keep the output stream and count callbacks, including on an invalid manifest.
 * RU: Хранить поток вывода и число вызовов, в том числе для неверного списка. */
typedef struct
{
    FILE *stream;     /* Optional borrowed stream for concatenated FWS and SWD bytes. */
    unsigned written; /* Count of completed and validated output callbacks. */
    int mismatched;   /* Exercise rejection when a marker has no matching source. */
} Fixture;


/* EN: Read a fixture's aligned or unaligned UI32 field. Caller checks its extent.
 * RU: Прочитать UI32 из данных теста. Границу проверяет вызывающая сторона. */
static uint32_t number(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}


/* EN: Verify source rows and DebugID in the borrowed pair, optionally exporting bytes.
 * RU: Проверить строки и DebugID в заимствованной паре, при необходимости вывести байты. */
static int check_pair(void *user, const unsigned char *movie, size_t size, const unsigned char *swd, size_t count)
{
    Fixture *fixture = user;
    const unsigned char marker[] = {0x96, 0x0c, 0x00, 0x00, 0x1e, 'f', 'v', 'l', ':'};
    const char labels[] = "Stage/frame-1.as\0stop();\ntrace('GUEST');";
    const size_t lines = 24 + 12 + sizeof(labels);
    if (fixture->mismatched || size < 26 || !swd || count != lines + 36 ||
        memcmp(movie, "FWS", 3) || number(movie + 4) != size ||
        memcmp(swd, "FWD\x08", 4) || number(swd + 4) != 3 ||
        memcmp(movie + size - 18, swd + 8, 16) ||
        number(swd + 24) != 0 || number(swd + 28) != 1 ||
        memcmp(swd + 36, labels, sizeof(labels)) || number(swd + count - 4) != UINT32_MAX)
    {
        return 0;
    }
    for (unsigned i = 0; i < 2; ++i)
    {
        const unsigned char *row = swd + lines + i * 16;
        size_t offset = number(row + 12);
        if (number(row) != 1 || number(row + 4) != 1 || number(row + 8) != i + 1 ||
            offset > size - sizeof(marker) || memcmp(movie + offset, marker, sizeof(marker)))
        {
            return 0;
        }
    }
    ++fixture->written;
    return !fixture->stream || (fwrite(movie, 1, size, fixture->stream) == size &&
        fwrite(swd, 1, count, fixture->stream) == count);
}


/* EN: Build symbols for the borrowed authored movie and exercise unmatched-unit rejection.
 * RU: Собрать символы заимствованного ролика и проверить отказ при отсутствии модуля. */
static int build_pair(void *user, const unsigned char *movie, size_t size)
{
    Fixture *fixture = user;
    const char text[] = "1 73746f7028293b0a74726163652827475545535427293b";
    const char wrong[] = "2 61";
    char error[128] = {0};
    int ok = swl_build_swd(movie, size, text, sizeof(text) - 1, check_pair, fixture, error, sizeof(error));
    fixture->mismatched = 1;
    if (ok && fixture->written == 1 &&
        !swl_build_swd(movie, size, wrong, sizeof(wrong) - 1, check_pair, fixture, error, sizeof(error)) &&
        fixture->written == 1 && strstr(error, "map scene"))
    {
        return 1;
    }
    fprintf(stderr, "scene debug pair or source rejection failed: %s\n", error);
    return 0;
}


/* EN: Link one fixture; argv[1], when present, receives the verified pair.
 * RU: Собрать тестовый ролик. При наличии argv[1] сохранить в него проверенную пару. */
int main(int argc, char **argv)
{
    const char plan[] = "SWLP1 24 1 A 960c00001e66766c3a313a313a31001707"
                        "960c00001e66766c3a313a323a320017960700004755455354002600 F E";
    char error[128] = {0};
    Fixture fixture = {NULL, 0, 0};
    if (argc > 2 || (argc == 2 && !(fixture.stream = fopen(argv[1], "wb"))))
    {
        fprintf(stderr, "could not open output for scene debug fixture\n");
        return 1;
    }
    int ok = swl_link_scene(plan, sizeof(plan) - 1, 0, build_pair, &fixture, error, sizeof(error));
    if (fixture.stream && fclose(fixture.stream))
    {
        ok = 0;
    }
    if (!ok)
    {
        fprintf(stderr, "scene debug fixture failed: %s\n", error);
    }
    return ok ? 0 : 1;
}
