/* Copyright (c) 2026 bhgv
 * EN: Storage shared by the Limbo source and function map decoders.
 * RU: Представление таблицы исходных позиций и функций Limbo.
 */
#ifndef SBLMAP_PRIVATE_MAP_H
#define SBLMAP_PRIVATE_MAP_H
#include "sblmap.h"


/* EN: Own one frame slot name and its declared byte offset.
 * RU: Хранить имя поля кадра и его объявленное смещение в байтах. */
typedef struct SblLocal
{
    uint32_t offset; /* Frame byte offset used by the compiled function. */
    char *name;      /* Owned source identifier. */
    char kind;       /* Leading .sbl type tag. */
    char element;    /* Element tag for an array, otherwise zero. */
    SblType *type;   /* Owned declared layout of the slot. */
} SblLocal;


/* EN: Own the function name and declared frame slots.
 * RU: Хранить имя функции и объявленные поля её кадра. */
typedef struct SblFunction
{
    size_t pc;         /* Inclusive first logical PC. */
    char *name;        /* Owned function or qualified method name. */
    SblLocal *locals;  /* Owned parameters and locals in declaration order. */
    size_t local_count; /* Number of names stored in locals. */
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
    SblType **types;        /* Owned indexed type declarations. */
    size_t type_count;      /* Number of indexed declarations. */
};


/* EN: Decode a nonnegative Dis integer from the borrowed cursor into out.
 * Return zero and preserve both on an invalid number or overflow.
 * RU: Прочитать неотрицательное целое Dis по заимствованному указателю.
 * При ошибке или переполнении вернуть ноль, сохранив указатель и out. */
int sblmap_number(const char **cursor, uint32_t *out);


/* EN: Read function starts from a NUL-terminated, line-framed .sbl 2.1 tail.
 * tail is borrowed. Populate the map only when its optional suffix is valid.
 * RU: Прочитать входы функций из хвоста .sbl 2.1 с завершающим NUL.
 * tail заимствуется. Заполнить карту только при корректном необязательном хвосте. */
void sblmap_read_functions(const char *tail, SblMap *map);


/* EN: Release the owned table and its count names. NULL is safe.
 * RU: Освободить собственную таблицу и count имён. Допустим NULL. */
void sblmap_free_functions(SblFunction *functions, size_t count);
void sblmap_free_types(SblType **types, size_t count);
#endif
