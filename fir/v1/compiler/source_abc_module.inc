/* Copyright (c) 2026 bhgv
 * EN: Stage AS3 project metadata alongside the existing serial FIR source parser.
 * RU: Подготовить метаданные проекта AS3 вместе с последовательным парсером FIR.
 */


/* EN/RU: See fir_abc_project.h. / См. fir_abc_project.h. */
int fir_source_abc_module(FILE *input, FILE *output, FirAbcSourceUnit *unit,
    char *error, size_t capacity, FirSourceDiagnostic *diagnostic)
{
    return fir_source_abc_class(input, output, unit, NULL, error, capacity, diagnostic);
}


/* EN/RU: See fir_abc_class.h. / См. fir_abc_class.h. */
int fir_source_abc_class(FILE *input, FILE *output, FirAbcSourceUnit *unit, FirAbcClassSource *declarations,
    char *error, size_t capacity, FirSourceDiagnostic *diagnostic)
{
    if (!unit)
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "missing AS3 project metadata");
        }
        return 0;
    }
    memset(unit, 0, sizeof(*unit));
    if (declarations)
    {
        memset(declarations, 0, sizeof(*declarations));
    }
    source_project_use(unit);
    source_class_use(declarations);
    const int ok = fir_source_marked(input, output, FIR_AS3, "project", error, capacity, diagnostic);
    source_class_use(NULL);
    source_project_use(NULL);
    if (!ok)
    {
        fir_abc_class_dispose(declarations);
        unit->count = 0;
        unit->parameters = 0;
        unit->variadic = 0;
        unit->base = FIR_ABC_NO_BASE;
        unit->final_class = 0;
        unit->interface_count = 0;
    }
    else if (declarations)
    {
        declarations->qualified_name = unit->exported;
        if (unit->base)
        {
            unit->class_source = declarations;
        }
    }
    return ok;
}


/* EN/RU: See fir_abc_class.h. / См. fir_abc_class.h. */
int fir_source_abc_class_debug(FILE *input, FILE *output, FirAbcSourceUnit *unit, FirAbcClassSource *declarations,
    char *error, size_t capacity, FirSourceDiagnostic *diagnostic)
{
    marked_locals = 1;
    const int ok = fir_source_abc_class(input, output, unit, declarations, error, capacity, diagnostic);
    marked_locals = 0;
    return ok;
}
