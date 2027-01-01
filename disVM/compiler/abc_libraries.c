/* Copyright (c) 2026 bhgv
 * EN: Adapt SWC declarations to the existing native AS3 link checks.
 * RU: Передать объявления SWC штатной проверке связей AS3.
 */
#include "abc_libraries.h"
#include <stdlib.h>

/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
int dvm_abc_is_swc(const char *path)
{
    const char *extension = strrchr(path, '.');
    return extension && !strcmp(extension, ".swc");
}

/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
int dvm_abc_read_libraries(DvmAbcLibraries *set, const DvmAs3Input *units, size_t count, DvmCompileOutput *output)
{
    for (size_t i = 1; i < count; ++i)
    {
        const DvmAs3Input *input = &units[i];
        if (!dvm_abc_is_swc(input->path))
        {
            continue;
        }
        SwlSwc *library = &set->items[set->count];
        char reason[128];
        if (!swl_read_swc(input->data, input->size, library, reason, sizeof(reason)))
        {
            output->stage = DVM_COMPILE_SOURCE;
            output->kind = FIR_DIAG_SEMANTIC;
            snprintf(output->file, sizeof(output->file), "%s", input->path);
            snprintf(output->note, sizeof(output->note), "%s", reason);
            snprintf(output->message, sizeof(output->message), "%s: %.350s", reason, input->path);
            return 0;
        }
        ++set->count;
    }
    if (set->count)
    {
        set->providers = calloc(DVM_AS3_MAX_UNITS + 2U * FIR_ABC_IMPORT_LIMIT, sizeof(*set->providers));
        if (!set->providers)
        {
            output->stage = DVM_COMPILE_RESOURCE;
            return 0;
        }
    }
    return 1;
}

/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
size_t dvm_abc_find_library(const DvmAbcLibraries *set, const char *name,
    const SwlSwcDefinition **found, const SwlSwc **owner)
{
    const char *dot = strrchr(name, '.');
    const size_t package_size = dot ? (size_t)(dot - name) : 0;
    const char *local = dot ? dot + 1 : name;
    const size_t local_size = strlen(local);
    size_t matches = 0;
    for (size_t i = 0; i < set->count; ++i)
    {
        const SwlSwc *library = &set->items[i];
        for (size_t j = 0; j < library->definition_count; ++j)
        {
            const SwlSwcDefinition *item = &library->definitions[j];
            if (item->package_size == package_size && item->name_size == local_size &&
                !memcmp(item->package, name, package_size) && !memcmp(item->name, local, local_size))
            {
                *found = item;
                if (owner)
                {
                    *owner = library;
                }
                ++matches;
            }
        }
    }
    return matches;
}

/* EN: Locate a link error at an optional import token or declaration.
 * RU: Указать ошибку связывания на токене импорта или объявлении. */
static int report(FirSourceDiagnostic *point, const FirAbcImport *item, const char *name,
    const char *reason, char *message, size_t capacity)
{
    point->kind = FIR_DIAG_SEMANTIC;
    point->has_location = 1;
    point->line = item ? (size_t)item->line : 1;
    point->byte_offset = item ? (size_t)item->offset : 0;
    point->byte_length = item ? item->length : 0;
    snprintf(message, capacity, "%s: %s", reason, name);
    return 0;
}

/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
int dvm_abc_library_providers(DvmAbcLibraries *set, const FirAbcSourceUnit *units, size_t count,
    size_t consumer, size_t *used, FirSourceDiagnostic *point, char *error, size_t capacity)
{
    *used = count;
    if (!set->count)
    {
        return 1;
    }
    memcpy(set->providers, units, count * sizeof(*units));
    const FirAbcSourceUnit *unit = &units[consumer];
    const SwlSwcDefinition *definition = NULL;
    if (unit->exported[0] && dvm_abc_find_library(set, unit->exported, &definition, NULL))
    {
        return report(point, NULL, unit->exported, "AS3 declaration conflicts with SWC", error, capacity);
    }
    const unsigned references = unit->count + unit->type_count;
    for (unsigned i = 0; i < references; ++i)
    {
        const int typed = i >= unit->count;
        const FirAbcImport *item = typed ? &unit->type_references[i - unit->count] : &unit->imports[i];
        if (fir_abc_display_base(item->name) || fir_abc_platform_class(item->name) ||
            (!typed && fir_abc_platform_arity(item->name) >= 0))
        {
            continue;
        }
        const size_t matches = dvm_abc_find_library(set, item->name, &definition, NULL);
        if (!matches)
        {
            continue; /* Existing source import validation reports missing names. */
        }
        if (matches > 1)
        {
            return report(point, item, item->name, "duplicate AS3 SWC import", error, capacity);
        }
        if (!definition->class_definition && (!definition->number_function || typed))
        {
            return report(point, item, item->name,
                typed ? "SWC definition is not an AS3 class type" : "SWC import needs a Number signature",
                error, capacity);
        }
        size_t index = count;
        while (index < *used && strcmp(set->providers[index].exported, item->name))
        {
            ++index;
        }
        if (index != *used)
        {
            continue;
        }
        FirAbcSourceUnit *provider = &set->providers[(*used)++];
        memset(provider, 0, sizeof(*provider));
        strcpy(provider->exported, item->name);
        provider->base = dvm_abc_is_binary_contract(set, item->name) ? FIR_ABC_INTERFACE :
            definition->class_definition ? FIR_ABC_OBJECT : FIR_ABC_NO_BASE;
        provider->parameters = definition->parameters;
        provider->optional_parameters = definition->optional_parameters;
        provider->variadic = definition->variadic;
    }
    return 1;
}

/* EN/RU: See abc_libraries.h. / См. abc_libraries.h. */
void dvm_abc_dispose_libraries(DvmAbcLibraries *set)
{
    dvm_abc_dispose_binary(set);
    for (size_t i = 0; i < set->count; ++i)
    {
        swl_dispose_swc(&set->items[i]);
    }
    free(set->providers);
}
