/* Copyright (c) 2026 bhgv
 * EN: Keep the declarations and dependency closure of an AS3 project.
 * RU: Хранить объявления и замыкание зависимостей проекта AS3.
 */
#ifndef DVM_ABC_SOURCES_H
#define DVM_ABC_SOURCES_H
#include "compiler_engine.h"
#include "fir_abc_class.h"
#include "abc_libraries.h"

typedef struct
{
    FirAbcSourceUnit units[DVM_AS3_MAX_UNITS];  /* Copied package declarations. / Объявления. */
    FirAbcClassSource classes[DVM_AS3_MAX_UNITS]; /* Owned class bodies. / Тела классов. */
    DvmCompileOutput errors[DVM_AS3_MAX_UNITS]; /* Deferred diagnostics for unopened dependencies. */
    unsigned char selected[DVM_AS3_MAX_UNITS]; /* Reachable units. / Достижимые единицы. */
} DvmAbcSources;

/* EN: Attach a borrowed diagnostic span and optional dependency path to output.
 * RU: Перенести координаты и необязательный путь зависимости в output. */
void dvm_abc_location(DvmCompileOutput *output, const FirSourceDiagnostic *point, const char *path);

/* EN: Stage an exact name into the next index. Return 0 for absence, 1 for
 * a staged declaration, or -1 with a populated diagnostic.
 * RU: Подготовить объявление по точному имени в следующей ячейке. Вернуть 0
 * при отсутствии, 1 при успехе или -1 с заполненной диагностикой. */
typedef int (*DvmAbcDiscover)(void *user, const char *name, size_t index, DvmCompileOutput *output);

/* EN: Select dependencies, update the source count and bind the selected hierarchy.
 * RU: Выбрать зависимости, обновить число исходников и связать выбранную иерархию. */
int dvm_abc_select_sources(DvmAbcSources *project, DvmAbcLibraries *libraries, const DvmAs3Input *sources,
    size_t *count, unsigned profile, DvmAbcDiscover discover, void *user, DvmCompileOutput *output);
#endif
