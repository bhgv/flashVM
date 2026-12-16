/* Copyright (c) 2026 bhgv
 * EN: Native ImportAssets records and the transaction that resolves their libraries.
 * RU: Записи ImportAssets и транзакция разрешения их библиотек.
 */
#ifndef FVM_SWF_IMPORT_ASSETS_HPP
#define FVM_SWF_IMPORT_ASSETS_HPP /* Private dictionary import boundary. */
#include "../details/hash_table.hpp"
#include "../details/vector.hpp"
#include "../details/string.hpp"
#include "flashvm/swf.h"

class FVM_SWFReader;

namespace fvm_swf
{
#define FVM_SWF_IMPORT_LOCATION_MAX 4096U /* Bound a NUL-terminated source reference. */
#define FVM_SWF_IMPORT_MAX_DEPTH 32U /* Bound recursive library dependencies. */
#define FVM_SWF_IMPORT_RESERVED_FIRST 1U /* First ImportAssets2 reserved byte. */
#define FVM_SWF_IMPORT_RESERVED_SECOND 0U /* Second ImportAssets2 reserved byte. */


/* EN: Link one name in an external dictionary to an ID in the current movie.
 * RU: Связать имя во внешнем словаре с ID текущего фильма. */
struct ImportName
{
    unsigned int id;         /* Local dictionary ID, distinct from the source ID. */
    fvm_detail::string name; /* Counted linkage name of the source symbol. */
};


/* EN: Own all names requested from one reference in tag order.
 * RU: Хранить имена, запрошенные одним тегом по внешней ссылке. */
struct ImportBatch
{
    fvm_detail::string reference;        /* URL or path relative to the owning source. */
    fvm_detail::vector<ImportName> names; /* Owned names and local identifiers. */
};


/* [GC:] EN: A view of a resolved definition retained during library construction.
 * RU: Ссылка на определение, удерживаемое при построении словаря. */
struct ImportedSymbol
{
    ImportName local;       /* Requested name and importer-local ID. */
    FVM_Object *definition; /* Borrowed immutable definition in the source library. */
    FVM_Object *library;    /* Borrowed source library with its own scripts and provenance. */
    bool font;              /* Definition is a nonvisual embedded face. */
};


/* EN: Read the import reference and count from reader, borrowing the reference until its bytes expire.
 * RU: Прочитать ссылку и число записей из reader, заимствуя ссылку до освобождения исходных байтов. */
bool read_import_header(FVM_SWFReader &reader, bool extended, const char *&reference,
                        size_t &length, unsigned int &count);


/* EN: Read a nonzero local ID and borrow the nonempty export name from reader.
 * RU: Прочитать ненулевой локальный ID и заимствовать непустое имя экспорта из reader. */
bool read_import_name(FVM_SWFReader &reader, unsigned int &id, const char *&name, size_t &length);


/* EN: Parse one exact ImportAssets tag and register its IDs for later controls.
 * RU: Разобрать тег ImportAssets и зарегистрировать его ID для следующих команд. */
FVM_Result read_imports(const unsigned char *bytes, size_t size, unsigned tag, unsigned version,
    fvm_detail::map<unsigned long, bool> &known, fvm_detail::vector<ImportBatch> &imports);


/* [GC:] EN: Import bytes as an independent movie under an optional explicit source location.
 * When bytes is null, use the canonical movie and size saved by the context.
 * scope supplies visible ABC definitions for a Loader import.
 * RU: Импортировать bytes как отдельный фильм с необязательным путём источника.
 * При нулевом bytes взять канонический фильм и длину из контекста.
 * scope предоставляет Loader видимые определения ABC. */
FVM_Result import_from(FVM_Context *context, const void *bytes, size_t size, const char *name, unsigned long flags,
    const char *location, FVM_Object **out, bool detached_audio = false, FVM_Object *scope = 0);
}
#endif
