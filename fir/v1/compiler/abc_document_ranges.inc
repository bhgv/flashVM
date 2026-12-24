/* Copyright (c) 2026 bhgv
 * EN: Assemble several authored source regions in a generated document.
 * RU: Собрать несколько областей исходника в сгенерированном документе.
 */

/* EN/RU: See fir_abc_class.h. / См. fir_abc_class.h. */
int fir_abc_document_ranges(FILE *output, FirModule *entry, const FirAbcSourceUnit *unit,
    const FirAbcClassSource *declarations, const FirAbcSourceUnit *providers, size_t count,
    const FirAbcSourceRange *ranges, size_t range_count,
    FirSourceDiagnostic *diagnostic, char *error, size_t capacity)
{
    const FirAbcDocumentLink link = {declarations, providers, count, 0, diagnostic, 0, 0, ranges, range_count};
    if (diagnostic)
    {
        memset(diagnostic, 0, sizeof(*diagnostic));
    }
    return assemble(output, entry, unit, &link, NULL, error, capacity);
}
