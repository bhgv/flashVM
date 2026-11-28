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
#define STYXRPC_DIS_TABLE_MAGIC "STYX64!\n" /* Hosted Dis type table marker. */
#define STYXRPC_DIS_TABLE_MAGIC_SIZE 8U      /* Byte length before the shape tables. */
#define STYXRPC_DIS_INFO_FOOTER "DISMETA1"   /* Footer marker of a packed metadata section. */
#define STYXRPC_DIS_INFO_TAIL 12U            /* Four length bytes followed by the footer. */
#define STYXRPC_DIS_INFO_LIMIT (256UL * 1024UL) /* Maximum description extent in bytes. */
#define STYXRPC_DIS_NAMES_LIMIT 32768U       /* Maximum expanded field-name data. */
#define STYXRPC_DIS_METADATA_HEADER 8U       /* Two expanded lengths before the zlib stream. */
#define STYXRPC_DIS_METADATA_LIMIT (STYXRPC_DIS_INFO_LIMIT + STYXRPC_DIS_NAMES_LIMIT + 4096U) /* Stored bound. */
#define STYXRPC_DIS_INFO_HEADER 10U          /* Marker, source length and module-name length. */
#define STYXRPC_DIS_SYMBOL_HEADER 20U        /* Entry kind, type, name length and four words. */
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
    uint32_t signature;        /* Compiled Dis signature for kind f, otherwise zero. */
} StyxRpcDisSymbol;


/* EN: Read a complete image footer. Return 1 with its size, 0 if absent,
 * or -1 for a recognized out-of-range extent. output is written only on success.
 * RU: Прочитать конец образа. Вернуть 1 и размер, 0 при отсутствии или -1 при
 * недопустимом размере обнаруженной секции. Записать выход только при успехе. */
int styxrpc_dis_info_tail(const void *tail, size_t size, size_t *extent);


/* EN: Validate a complete description and borrow the views in out.
 * RU: Проверить полное описание и записать заимствованные области в out. */
int styxrpc_dis_info_parse(const void *bytes, size_t size, StyxRpcDisInfo *out);


/* EN: Read the public description into owned bytes for free. Return 1 on presence,
 * 0 and an empty view when absent, or -1 without changing out on failure.
 * RU: Прочитать описание в собственный буфер для free. Вернуть 1 при наличии,
 * 0 и пустой результат при отсутствии или -1 без изменения out при отказе. */
int styxrpc_dis_info_image(const void *image, size_t size, StyxRpcDisBytes *out);


/* EN: Compress borrowed fields and description together. Output owns bytes for free.
 * RU: Сжать заимствованные поля и описание вместе. Выход владеет байтами для free. */
int styxrpc_dis_metadata_pack(StyxRpcDisBytes fields, StyxRpcDisBytes info, StyxRpcDisBytes *out);


/* EN: Expand one bounded section to an owned buffer. fields receives the prefix size.
 * RU: Распаковать одну ограниченную секцию. fields получает длину префикса полей. */
int styxrpc_dis_metadata_unpack(const void *data, size_t size, StyxRpcDisBytes *out, size_t *fields);


/* EN: Decode and retain just the optional public description from a borrowed section.
 * RU: Декодировать и удержать только описание из заимствованной секции. */
int styxrpc_dis_info_section(const void *data, size_t size, StyxRpcDisBytes *out);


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
