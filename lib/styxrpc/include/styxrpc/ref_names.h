/* Copyright (c) 2026 bhgv
 * EN: Shared, read-only metadata for named fields in positional Styx RPC calls.
 * RU: Общие метаданные имён полей в позиционных вызовах Styx RPC.
 */
#ifndef STYXRPC_REF_NAMES_H
#define STYXRPC_REF_NAMES_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_REF_NAMES_FILE ".ref-names" /* Optional module metadata file. */
#define STYXRPC_REF_NAMES_MAGIC "RN1\n"      /* Version of the file and compiler section. */
#define STYXRPC_REF_NAMES_LIMIT 32768U       /* Maximum complete file size in bytes. */
#define STYXRPC_REF_NAMES_RESULT 128U        /* Result shape offset base. */
#define STYXRPC_REF_NAMES_NONE 256U          /* A position without a metadata source. */
#define STYXRPC_REF_NAMES_FIELDS 8U          /* Maximum declared fields at one site. */
#define STYXRPC_REF_NAMES_KEY 63U            /* Maximum UTF-8 bytes in one field name. */


typedef struct StyxRpcRefNames
{
    const unsigned char *bytes; /* Borrowed bytes, or NULL for an empty view. */
    size_t size;                /* Exact number of bytes in the view. */
} StyxRpcRefNames;


typedef struct StyxRpcRefNamesEntry
{
    const char *name;          /* Borrowed NUL-terminated compiled export name. */
    uint32_t signature;        /* Exact compiled signature. */
    StyxRpcRefNames sites;     /* Borrowed positions and field names. */
    StyxRpcRefNames record;    /* Borrowed complete entry, without the file marker. */
} StyxRpcRefNamesEntry;


/* EN: Open the records of a bounded metadata file into cursor without copying.
 * RU: Открыть записи ограниченного файла в cursor без копирования. */
int styxrpc_ref_names_open(StyxRpcRefNames file, StyxRpcRefNames *cursor);


/* EN: Read the next checked record from cursor. Return 1, 0 at EOF, or -1 on error.
 * RU: Прочитать проверенную запись из cursor. Вернуть 1, 0 на EOF либо -1 при ошибке. */
int styxrpc_ref_names_next(StyxRpcRefNames *cursor, StyxRpcRefNamesEntry *entry);


/* EN: Verify positions for every ref and optional value-ADT sites with exact
 * arity against two already validated shape strings. Retains neither string.
 * RU: Сверить позиции всех ref и необязательных ADT-значений с точным числом
 * полей по двум проверенным схемам. Строки остаются у вызывающего. */
int styxrpc_ref_names_shape(StyxRpcRefNames sites, const char *arguments, const char *result);


/* EN: Check the entire file against immutable .interface bytes. Return zero on
 * malformed records, duplicate exports or a signature or shape mismatch.
 * RU: Сверить весь файл с неизменяемой .interface. Ноль при повреждении, повторе
 * экспорта или несовпадении сигнатуры либо схемы. */
int styxrpc_ref_names_profile(StyxRpcRefNames file, const void *profile, size_t size);


/* EN: Borrow the sites for exact name and signature from a checked file, or an
 * empty view. The view stays valid while the caller retains the file bytes.
 * RU: Заимствовать позиции по точному имени и сигнатуре либо пустое представление.
 * Оно действительно, пока вызывающий удерживает проверенные байты файла. */
StyxRpcRefNames styxrpc_ref_names_method(StyxRpcRefNames file, const char *name, uint32_t signature);


/* EN: Borrow up to eight field names at an exact shape position into fields.
 * Return their count or zero. The caller retains the validated sites bytes.
 * RU: Заимствовать до восьми имён точной позиции в fields. Вернуть число или ноль.
 * Вызывающий удерживает проверенные байты positions. */
unsigned styxrpc_ref_names_site(StyxRpcRefNames sites, unsigned position,
    const char *fields[STYXRPC_REF_NAMES_FIELDS]);


/* EN: Compare the name layouts of two occurrences with the same type shape.
 * width is the byte length of that type token, including any nested types.
 * RU: Сравнить имена двух вхождений одного типа. width задаёт длину токена
 * в байтах вместе со вложенными типами. */
int styxrpc_ref_names_same(StyxRpcRefNames sites, unsigned first, unsigned second, size_t width);

#ifdef __cplusplus
}
#endif
#endif
