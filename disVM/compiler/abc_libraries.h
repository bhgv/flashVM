/* Copyright (c) 2026 bhgv
 * EN: Borrow declared SWC snapshots and expose their public Number functions.
 * RU: Принимать снимки SWC и находить их публичные функции Number.
 */
#ifndef DVM_ABC_LIBRARIES_H
#define DVM_ABC_LIBRARIES_H
#include "compiler_engine.h"
#include "fir_abc_class.h"
#include "swl_swc.h"

typedef struct
{
    SwlSwc items[DVM_AS3_MAX_UNITS - 1U]; /* Owned libraries in snapshot order. */
    size_t count;                       /* Initialized libraries. / Число библиотек. */
    FirAbcSourceUnit *providers;         /* Reused declarations for one consumer. */
    struct DvmAbcBinary *binary;         /* Owned cached superclass metadata. / Метаданные предков SWC. */
    size_t binary_count;                /* Number of cached declarations. / Число деклараций SWC. */
} DvmAbcLibraries;

/* EN: Match the named binary snapshots admitted by compileproject.
 * RU: Найти именованные двоичные снимки для compileproject. */
int dvm_abc_is_swc(const char *path);

/* EN: Read libraries once and allocate per-consumer import metadata.
 * RU: Прочитать библиотеки и выделить общую память под импорты единицы. */
int dvm_abc_read_libraries(DvmAbcLibraries *, const DvmAs3Input *, size_t, DvmCompileOutput *);

/* EN: Append this unit's SWC declarations or identify a conflicting import.
 * RU: Дописать объявления SWC для единицы либо указать конфликт импорта. */
int dvm_abc_library_providers(DvmAbcLibraries *, const FirAbcSourceUnit *, size_t, size_t,
    size_t *, FirSourceDiagnostic *, char *, size_t);

/* EN: Find an exact export and borrow its owning library when supplied.
 * RU: Найти точный экспорт и при необходимости заимствовать его библиотеку. */
size_t dvm_abc_find_library(const DvmAbcLibraries *set, const char *name,
    const SwlSwcDefinition **found, const SwlSwc **owner);

/* EN: Resolve one binary parent and cache its ancestry. Return a diagnostic on failure.
 * RU: Разрешить предка из SWC и сохранить его цепочку. При ошибке вернуть диагностику. */
const char *dvm_abc_binary_parent(DvmAbcLibraries *set, const char *name,
    FirAbcDisplayBase *base, const FirAbcClassSource **parent);

/* EN: Release owned binary ancestor signatures. / RU: Освободить метаданные предков SWC. */
void dvm_abc_dispose_binary(DvmAbcLibraries *set);

/* EN: Release the libraries and the temporary declarations.
 * RU: Освободить библиотеки и временные объявления. */
void dvm_abc_dispose_libraries(DvmAbcLibraries *);
#endif
