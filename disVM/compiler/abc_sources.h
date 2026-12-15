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

/* EN: Select imports and superclasses, then bind the selected class hierarchy.
 * RU: Выбрать импорты и базовые классы, затем связать выбранную иерархию. */
int dvm_abc_select_sources(DvmAbcSources *project, DvmAbcLibraries *libraries, const DvmAs3Input *sources, size_t count,
    DvmCompileOutput *output);
#endif
