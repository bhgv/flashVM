/* Copyright (c) 2026 bhgv
 * EN: Verify exact and transitive SWC block selection, assets and reflective fallback.
 * RU: Сверить прямые и транзитивные блоки SWC, ресурсы и полный режим при рефлексии.
 */
#include "swl_swc.h"
#include "../src/swc_tags.h"
#include <stdio.h>
#include <string.h>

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
} Output;


/* EN: Inspect code names and the relocated asset in the borrowed final FWS.
 * RU: Сверить имена ABC и перенумерованный ресурс в готовом FWS. */
static int inspect(void *user, const unsigned char *data, size_t size)
{
    const Output *output = user;
    const char *expected = output->names;
    size_t cursor;
    if (size < 8 || memcmp(data, "FWS\x09", 4) || !swl_wire_start(data + 8, size - 8, &cursor))
    {
        return 0;
    }
    SwlWireTag record;
    int binding = 0;
    while (swl_wire_tag(data + 8, size - 8, &cursor, &record))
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
    return !*expected && binding == output->with_symbol && cursor == size - 8;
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
    Output output = {expected, with_symbol};
    const int ok = swl_link_swc_reachable(NULL, &project, 0, inspect, &output, error, sizeof(error));
    if (!ok)
    {
        fprintf(stderr, "SWC reachability expected ABC order %s: %s\n", expected, error);
    }
    return ok;
}


/* EN: Verify filtered, empty and whole-archive outputs. / RU: Сверить отбор, пустой и полный набор. */
int main(void)
{
    return verify(needs_a, sizeof(needs_a), "BAE", 0) &&
        verify(needs_a, sizeof(needs_a), "BACE", 1) &&
        verify(needs_d, sizeof(needs_d), "BACDE", 0) &&
        verify(empty, sizeof(empty), "E", 0) &&
        verify(reflective, sizeof(reflective), "BACDE", 0) &&
        verify(computed, sizeof(computed), "BACDE", 0) ? 0 : 1;
}
