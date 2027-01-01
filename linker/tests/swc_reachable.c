/* Copyright (c) 2026 bhgv
 * EN: Verify exact and transitive SWC block selection, assets and reflective fallback.
 * RU: Сверить прямые и транзитивные блоки SWC, ресурсы и полный режим при рефлексии.
 */
#include "swl_swc.h"
#include "../src/swc_tags.h"
#include <stdio.h>
#include <string.h>
#include <zlib.h>

#define ABC_HEADER 16, 0, 46, 0, 1, 1, 1 /* Version and numeric pools. / Версия и числовые пулы. */
#define ABC_TABLES 0, 0, 0, 0, 0 /* Empty program tables. / Пустые таблицы программы. */

static const unsigned char empty[] = {ABC_HEADER, 1, 1, 1, 1, ABC_TABLES}; /* No references. / Без ссылок. */
static const unsigned char needs_a[] = {
    ABC_HEADER, 3, 1, 'p', 1, 'A', 2, 0x16, 1, 1, 2, 0x07, 1, 2, ABC_TABLES
}; /* QName p.A. */
static const unsigned char needs_b[] = {
    ABC_HEADER, 3, 1, 'p', 1, 'B', 2, 0x16, 1, 2, 1, 1, 2, 0x09, 2, 1, ABC_TABLES
}; /* Multiname B with the set {p}. / Имя B с набором {p}. */
static const unsigned char needs_d[] = {
    ABC_HEADER, 3, 1, 'p', 1, 'D', 2, 0x16, 1, 1, 2, 0x07, 1, 2, ABC_TABLES
}; /* QName p.D, reflective library dependency. / Зависимость библиотеки с рефлексией. */
static const unsigned char reflective[] = {
    ABC_HEADER, 2, 19, 'g', 'e', 't', 'D', 'e', 'f', 'i', 'n', 'i', 't', 'i', 'o', 'n', 'B', 'y', 'N', 'a', 'm', 'e',
    1, 1, 1, ABC_TABLES
}; /* Reflective lookup name. / Имя поиска через рефлексию. */
static const unsigned char computed[] = {
    ABC_HEADER, 1, 2, 0x16, 0, 2, 1, 1, 2, 0x1b, 1, ABC_TABLES
}; /* MultinameL with the public namespace. / Вычисляемое открытое имя. */

typedef struct
{
    const char *names;   /* Expected one-letter block names in order. / Имена блоков по порядку. */
    int with_symbol;    /* Nonzero when an asset binding is required. / Нужна привязка. */
    unsigned version;   /* Exact selected version. / Точная выбранная версия. */
    int compressed;     /* Expect CWS rather than FWS. / Ожидать CWS. */
    unsigned calls;     /* Writer calls. / Вызовы writer. */
} Output;


/* EN: Inspect code names and the relocated asset in the borrowed final FWS.
 * RU: Сверить имена ABC и перенумерованный ресурс в готовом FWS. */
static int inspect(void *user, const unsigned char *data, size_t size)
{
    Output *output = user;
    ++output->calls;
    const char *expected = output->names;
    size_t cursor;
    unsigned char decoded[2048];
    const unsigned char *body;
    size_t length;
    if (size < 8 || data[0] != (output->compressed ? 'C' : 'F') ||
        memcmp(data + 1, "WS", 2) || data[3] != output->version)
    {
        return 0;
    }
    body = data + 8;
    length = size - 8;
    if (output->compressed)
    {
        uLongf amount = sizeof(decoded);
        if (uncompress(decoded, &amount, body, (uLong)length) != Z_OK)
        {
            return 0;
        }
        body = decoded;
        length = amount;
    }
    if (!swl_wire_start(body, length, &cursor))
    {
        return 0;
    }
    SwlWireTag record;
    int binding = 0;
    while (swl_wire_tag(body, length, &cursor, &record))
    {
        if (record.code == WireAbc)
        {
            if (!*expected || record.size < 6 || (unsigned char)*expected++ != record.data[4] || record.data[5])
            {
                return 0;
            }
        }
        if (record.code == WireSymbolClass && record.size == 8)
        {
            const unsigned char linked[] = {1, 0, 1, 0, 'p', '.', 'C', 0}; /* Relocated binding. / Новая привязка. */
            binding = !memcmp(record.data, linked, sizeof(linked));
        }
    }
    return !*expected && binding == output->with_symbol && cursor == length;
}


/* EN: Verify the final container header on the relocated ZWS route.
 * The independent raw decoder is covered by the linker CLI test.
 * RU: Сверить заголовок ZWS после переноса словаря.
 * Независимая распаковка проверяется CLI-тестом линкера. */
static int inspect_zws(void *user, const unsigned char *data, size_t size)
{
    unsigned *calls = user;
    ++*calls;
    return size > 17 && !memcmp(data, "ZWS\015", 4) &&
        (data[4] | (uint32_t)data[5] << 8 | (uint32_t)data[6] << 16 | (uint32_t)data[7] << 24) > 8 &&
        (size_t)(data[8] | (uint32_t)data[9] << 8 | (uint32_t)data[10] << 16 | (uint32_t)data[11] << 24) == size - 17;
}


/* EN: Run the linker with a borrowed entry pool and optionally a named sprite.
 * RU: Запустить линкер с пулом точки входа и необязательным именованным спрайтом. */
static int verify(const unsigned char *entry, size_t size, const char *expected, int with_symbol)
{
    unsigned char storage[] = {
        8, 0, 0, 24, 1, 0, /* RECT, rate, frames. / RECT, частота, кадры. */
        0xc6, 9, 7, 0, 0, 0, 0, 0, /* DefineSprite, ID 7, no frames. / Пустой спрайт. */
        8, 19, 1, 0, 7, 0, 'p', '.', 'C', 0, /* SymbolClass for ID 7. / Привязка класса. */
        0x40, 0, 0, 0 /* ShowFrame, End. / Кадр и конец. */
    };
    SwlAbcBlock blocks[] = {
        {empty, sizeof(empty), "B", 1},
        {needs_b, sizeof(needs_b), "A", 1},
        {empty, sizeof(empty), "C", 1},
        {reflective, sizeof(reflective), "D", 1}
    };
    SwlSwcDefinition definitions[] = {
        {(const unsigned char *)"p", (const unsigned char *)"B", 1, 1, 0, 0, 0, 0, 1, 0},
        {(const unsigned char *)"p", (const unsigned char *)"A", 1, 1, 0, 0, 0, 0, 1, 1},
        {(const unsigned char *)"p", (const unsigned char *)"C", 1, 1, 0, 0, 0, 0, 1, 2},
        {(const unsigned char *)"p", (const unsigned char *)"D", 1, 1, 0, 0, 0, 0, 1, 3}
    };
    unsigned char retained[4] = {0};
    SwlSwc library = {storage, sizeof(storage), blocks, 4, definitions, 4, with_symbol, retained};
    const SwlAbcBlock authored = {entry, size, "E", 0};
    const SwlAbcProject project = {&authored, 1, &library, 1, NULL, NULL, 0};
    char error[128] = {0};
    Output output = {expected, with_symbol, 9, 0, 0};
    if (!swl_link_swc_reachable(NULL, &project, 0, inspect, &output, error, sizeof(error)) || output.calls != 1)
    {
        fprintf(stderr, "SWC reachability expected ABC order %s: %s\n", expected, error);
        return 0;
    }
    /* EN: Relocate the same dictionary and select blocks for every target.
     * RU: Перенумеровать тот же словарь и отобрать блоки для всех версий. */
    for (unsigned version = 9; version <= 51; ++version)
    {
        const int air = swl_is_air_target(version);
        if (version > 43 && !air)
        {
            continue;
        }
        for (int compressed = 0; compressed <= 1; ++compressed)
        {
            Output selected = {expected, with_symbol, version, compressed, 0};
            Output whole = {"BACDE", with_symbol, version, compressed, 0};
            const SwlAbcEncoding encoding = air ?
                (compressed ? SWL_ABC_AIR_CWS : SWL_ABC_AIR_FWS) :
                (compressed ? SWL_ABC_CWS : SWL_ABC_FWS);
            if (!swl_link_swc_reachable_ex(NULL, &project, version, encoding,
                    inspect, &selected, error, sizeof(error)) || selected.calls != 1 ||
                !swl_link_swc_project_ex(NULL, &project, version, encoding,
                    inspect, &whole, error, sizeof(error)) || whole.calls != 1)
            {
                fprintf(stderr, "SWC target %u encoding %d: %s\n", version, compressed, error);
                return 0;
            }
        }
    }
    const int available = swl_zws_available();
    unsigned selected_calls = 0, whole_calls = 0;
    if (swl_link_swc_reachable_ex(NULL, &project, 13, SWL_ABC_ZWS,
            inspect_zws, &selected_calls, error, sizeof(error)) != available ||
        swl_link_swc_project_ex(NULL, &project, 13, SWL_ABC_ZWS,
            inspect_zws, &whole_calls, error, sizeof(error)) != available ||
        selected_calls != (unsigned)available || whole_calls != (unsigned)available)
    {
        fprintf(stderr, "SWC ZWS target: %s\n", error);
        return 0;
    }
    return 1;
}


/* EN: Verify filtered, empty and whole-archive outputs. / RU: Сверить отбор, пустой и полный набор. */
int main(void)
{
    const int ok = verify(needs_a, sizeof(needs_a), "BAE", 0) &&
        verify(needs_a, sizeof(needs_a), "BACE", 1) &&
        verify(needs_d, sizeof(needs_d), "BACDE", 0) &&
        verify(empty, sizeof(empty), "E", 0) &&
        verify(reflective, sizeof(reflective), "BACDE", 0) &&
        verify(computed, sizeof(computed), "BACDE", 0);
    if (ok)
    {
        puts("SWL exact SWC target and relocated dictionary with whole/reachable blocks: PASS");
    }
    return ok ? 0 : 1;
}
