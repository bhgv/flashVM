/* Copyright (c) 2026 bhgv
 * EN: Portable description of the public declaration retained in a Dis image.
 * RU: Переносимое описание открытой декларации, сохранённой в образе Dis.
 */
#ifndef STYXRPC_DIS_INTERFACE_H
#define STYXRPC_DIS_INTERFACE_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_DIS_INFO_FILE ".module-info"  /* Optional read-only node of a held module. */
#define STYXRPC_DIS_INFO_MAGIC "DIM1"        /* Module description format version. */
#define STYXRPC_DIS_INFO_FOOTER "DISINFO1"   /* End marker of an image with a description. */
#define STYXRPC_DIS_INFO_TAIL 12U            /* Four length bytes followed by the footer. */
#define STYXRPC_DIS_INFO_LIMIT (256UL * 1024UL) /* Maximum description extent in bytes. */
#define STYXRPC_DIS_INFO_HEADER 10U          /* Marker, source length and module-name length. */
#define STYXRPC_DIS_SYMBOL_HEADER 16U        /* Entry kind, type, name length and three words. */
#define STYXRPC_DIS_INFO_NAME 63U            /* Maximum module name in bytes. */
#define STYXRPC_DIS_SYMBOL_NAME 255U         /* Maximum qualified symbol name in bytes. */
#define STYXRPC_DIS_SYMBOL_LIMIT 1024U      /* Maximum indexed declarations. */



/* EN: An exact slice of immutable bytes.
 * RU: Точная область неизменяемых байтов. */
typedef struct StyxRpcDisBytes
{
    const unsigned char *data; /* Borrowed bytes unless documented by the producer. */
    size_t size;               /* Exact extent in bytes. */
} StyxRpcDisBytes;



/* EN: Validated views of a public module description.
 * RU: Проверенные области открытого описания модуля. */
typedef struct StyxRpcDisInfo
{
    StyxRpcDisBytes name;    /* Borrowed UTF-8 module name. */
    StyxRpcDisBytes source;  /* Public Limbo declaration, including its terminator. */
    StyxRpcDisBytes members; /* Opaque cursor through indexed declarations. */
} StyxRpcDisInfo;



/* EN: One indexed declaration and its optional evaluated value.
 * RU: Одна индексированная декларация с необязательным вычисленным значением. */
typedef struct StyxRpcDisSymbol
{
    char kind;                /* c constant, t type, f method, v variable, e exception. */
    char value_type;          /* i/b/y signed integer or byte, f real, s string, zero if absent. */
    StyxRpcDisBytes name;      /* Borrowed symbol name, optionally qualified by its ADT. */
    StyxRpcDisBytes source;    /* Borrowed declaration inside the module's source. */
    StyxRpcDisBytes value;     /* Raw string or exact numeric text, by value_type. */
} StyxRpcDisSymbol;


/* EN: Read a complete image footer. Return 1 with its size, 0 if absent,
 * or -1 for a recognized out-of-range extent. output is written only on success.
 * RU: Прочитать конец образа. Вернуть 1 и размер, 0 при отсутствии или -1 при
 * недопустимом размере обнаруженной секции. Записать выход только при успехе. */
int styxrpc_dis_info_tail(const void *tail, size_t size, size_t *extent);


/* EN: Validate a complete description and borrow the views in out.
 * RU: Проверить полное описание и записать заимствованные области в out. */
int styxrpc_dis_info_parse(const void *bytes, size_t size, StyxRpcDisInfo *out);


/* EN: Inspect the footer of image, validating the description in place.
 * Return 1 on success, 0 for a legacy image, or -1 for malformed metadata.
 * RU: Проверить описание на месте по концу образа. Вернуть 1 при успехе,
 * 0 для старого образа либо -1 при повреждении метаданных. */
int styxrpc_dis_info_image(const void *image, size_t size, StyxRpcDisInfo *out);


/* EN: Read the next member, advancing cursor. Return 1, 0 at EOF, or -1 on error.
 * Borrow source from its already parsed module. No allocations.
 * RU: Прочитать член и сдвинуть cursor. Вернуть 1, 0 на EOF либо -1 при ошибке.
 * source заимствуется из проверенного модуля. Память не выделяется. */
int styxrpc_dis_info_next(StyxRpcDisBytes *cursor, StyxRpcDisBytes source, StyxRpcDisSymbol *out);


/* EN: Find one declaration by exact name in a previously verified description.
 * RU: Найти декларацию по точному имени в проверенном описании. */
int styxrpc_dis_info_find(const StyxRpcDisInfo *info, const char *name, size_t length, StyxRpcDisSymbol *out);

#ifdef __cplusplus
}
#endif
#endif
