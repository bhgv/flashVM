/* Copyright (c) 2026 bhgv
 * EN: Resolve imports and verify call signatures for separately parsed AS3 units.
 * RU: Разрешать импорты и проверять сигнатуры отдельно разобранных единиц AS3.
 */
#include "fir_abc_project.h"
#include "fir_abc_names.h"
#include "source_line.h"


/* EN: Search borrowed declarations for the already checked unique definition.
 * RU: Найти заранее проверенное уникальное определение в заимствованных декларациях. */
static const FirAbcSourceUnit *provider(const FirAbcSourceUnit *units, size_t count, const char *name)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (!strcmp(units[i].exported, name))
        {
            return units + i;
        }
    }
    return NULL;
}


/* EN: Report one semantic error using the caller's diagnostic and message buffer.
 * RU: Записать семантическую ошибку в диагностику и буфер владельца. */
static int problem(FirSourceDiagnostic *diagnostic, char *error, size_t capacity,
    unsigned line, const FirAbcImport *span, const char *message, const char *name)
{
    diagnostic->kind = FIR_DIAG_SEMANTIC;
    diagnostic->has_location = span || line;
    diagnostic->line = span ? (size_t)span->line : line;
    diagnostic->byte_offset = span ? (size_t)span->offset : 0;
    diagnostic->byte_length = span ? span->length : 0;
    if (error && capacity)
    {
        snprintf(error, capacity, "%s: %s", message, name);
    }
    return 0;
}


/* EN/RU: See fir_abc_project.h. / См. fir_abc_project.h. */
int fir_abc_check_links(const FirModule *module, const FirAbcSourceUnit *unit,
    const FirAbcSourceUnit *providers, size_t count, FirSourceDiagnostic *diagnostic,
    char *error, size_t capacity)
{
    memset(diagnostic, 0, sizeof(*diagnostic));
    for (unsigned i = 0; i < unit->count; ++i)
    {
        const FirAbcImport *item = &unit->imports[i];
        if (!fir_abc_display_base(item->name) && !provider(providers, count, item->name))
        {
            return problem(diagnostic, error, capacity, 0, item, "missing AS3 import", item->name);
        }
    }
    unsigned line = 0;
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *ins = &module->instructions[i];
        if (ins->removed)
        {
            continue;
        }
        fir_source_line(module, ins, &line);
        if (ins->op == O_ABC_CALL || ins->op == O_ABC_FUNCTION)
        {
            const FirAbcSourceUnit *target = provider(providers, count, ins->text);
            const int callback = ins->op == O_ABC_FUNCTION;
            const unsigned arity = callback ? 0 : fir_abc_arguments(module, ins->a, NULL);
            if (!target || target->base || target->parameters != arity)
            {
                return problem(diagnostic, error, capacity, line, NULL,
                    callback ? "frame script needs a package function without parameters" :
                        "no matching Number parameter list for AS3 call", ins->text);
            }
        }
    }
    return 1;
}
