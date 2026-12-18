/* Copyright (c) 2026 bhgv
 * EN: Store source trait annotations independently of constant-pool indices.
 * RU: Хранить аннотации членов исходника независимо от индексов пула констант.
 */
#ifndef FIR_ABC_METADATA_H
#define FIR_ABC_METADATA_H

#define FIR_ABC_METADATA_ENTRIES 32U /* Maximum annotations in one source unit. */
#define FIR_ABC_METADATA_VALUES 96U  /* Maximum arguments shared by those annotations. */
#define FIR_ABC_METADATA_TEXT 8192U  /* Byte budget for annotation names and values. */


/* EN: Consecutive annotation IDs on one ABC trait.
 * RU: Последовательные идентификаторы аннотаций одного члена ABC. */
typedef struct
{
    unsigned first; /* First metadata table entry, numbered from zero. */
    unsigned count; /* Number of annotations attached to the trait. */
} FirAbcMetadataRange;


/* EN: One annotation and its ordered argument range.
 * RU: Одна аннотация и упорядоченный диапазон её аргументов. */
typedef struct
{
    unsigned name;      /* Byte offset of the annotation name. */
    unsigned name_size; /* Size in UTF-8 bytes. */
    unsigned first;     /* Index of the first argument. */
    unsigned count;     /* Number of arguments. */
} FirAbcMetadataEntry;


/* EN: A positional or named argument in source order.
 * RU: Позиционный или именной аргумент в порядке исходника. */
typedef struct
{
    unsigned key;        /* Key byte offset, ignored for positional arguments. */
    unsigned key_size;   /* Zero for positional arguments. */
    unsigned value;      /* Value byte offset. */
    unsigned value_size; /* Counted value spelling. */
} FirAbcMetadataValue;


/* EN: Caller-owned source metadata accompanying one ABC block.
 * RU: Метаданные одного блока ABC, принадлежащие владельцу исходника. */
typedef struct
{
    FirAbcMetadataRange exported;                      /* Annotations on the exported trait. */
    FirAbcMetadataEntry entries[FIR_ABC_METADATA_ENTRIES]; /* Initialized prefix of entries. */
    FirAbcMetadataValue values[FIR_ABC_METADATA_VALUES];    /* Initialized prefix of arguments. */
    char text[FIR_ABC_METADATA_TEXT];                   /* Packed source strings. */
    unsigned count;                                    /* Number of annotations. */
    unsigned value_count;                              /* Number of arguments. */
    unsigned used;                                     /* Number of used bytes in text. */
} FirAbcMetadata;
#endif
