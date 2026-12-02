/* Copyright (c) 2026 bhgv
 * EN: Storage shared by the Limbo source and function map decoders.
 * RU: Представление таблицы исходных позиций и функций Limbo.
 */
#ifndef SBLMAP_PRIVATE_MAP_H
#define SBLMAP_PRIVATE_MAP_H
#include "sblmap.h"


/* EN: Own one name and the first PC covered by the function.
 * RU: Сохранить имя функции и первый покрываемый PC. */
typedef struct SblFunction
{
    size_t pc;  /* Inclusive first logical PC. */
    char *name; /* Owned function or qualified method name. */
} SblFunction;


/* EN: Own one immutable map after the decoder publishes it.
 * RU: Неизменяемая карта после передачи вызывающему. */
struct SblMap
{
    char *module;           /* Owned module spelling. */
    char **files;           /* Owned table and individual names. */
    size_t file_count;      /* Declared number of file spellings. */
    SblEntry *entries;      /* Owned expanded PC records. */
    size_t count;           /* Declared PC count. */
    size_t prefix;          /* End of the last source-map prefix line. */
    SblFunction *functions; /* Ordered owned function starts, if decoded. */
    size_t function_count;  /* Number of decoded function starts. */
};


/* EN: Decode a nonnegative Dis integer from the borrowed cursor into out.
 * Return zero and preserve both on an invalid number or overflow.
 * RU: Прочитать неотрицательное целое Dis по заимствованному указателю.
 * При ошибке или переполнении вернуть ноль, сохранив указатель и out. */
int sblmap_number(const char **cursor, uint32_t *out);


/* EN: Read function starts from a NUL-terminated, line-framed .sbl 2.1 tail.
 * tail is borrowed and pcs bounds the starts. Return the owned table and
 * count on success, or NULL for unavailable data or allocation failure.
 * RU: Прочитать входы функций из хвоста .sbl 2.1 с завершающим NUL.
 * tail заимствуется, pcs ограничивает адреса входов. Вернуть собственную
 * таблицу и count либо NULL при отсутствии данных или сбое выделения. */
SblFunction *sblmap_read_functions(const char *tail, size_t pcs, size_t *count);


/* EN: Release the owned table and its count names. NULL is safe.
 * RU: Освободить собственную таблицу и count имён. Допустим NULL. */
void sblmap_free_functions(SblFunction *functions, size_t count);
#endif
