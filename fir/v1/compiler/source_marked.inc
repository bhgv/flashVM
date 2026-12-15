/* Copyright (c) 2026 bhgv
 * EN: Emit reserved debug temporaries in the serial source lowerer.
 * RU: Выпускать служебные временные значения в последовательном трансляторе.
 */
#include "source_marked.h"
#include "../../../common/debug/avm1_source.h"

static int marked_source; /* Set only during the explicitly marked compiler entry. */
static int marked_locals; /* Reserve stable cells during the AS3 Debug entry. */
static FILE *mark_output; /* Borrowed parser staging stream, cleared before it is closed. */
static unsigned marker_id; /* Unique per compiled module. */


/* EN/RU: See source_marked.h. / См. source_marked.h. */
void fir_source_statement_line(int line)
{
    if (mark_output && line > 0 && (unsigned)line <= FVM_AVM1_SOURCE_LINE_MAX)
    {
        fprintf(mark_output, "    %s%u: string = const.string \"%d\"\n", FVM_FIR_SOURCE_VALUE, marker_id++, line);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void fir_source_body_marks(FILE *body)
{
    mark_output = marked_source ? body : NULL;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int fir_source_debug_locals(void)
{
    return marked_locals;
}


/* EN/RU: See source_marked.h. / См. source_marked.h. */
int fir_source_marked(FILE *input, FILE *output, FirLanguage language, const char *name,
    char *error, size_t capacity, FirSourceDiagnostic *diagnostic)
{
    marked_source = 1;
    marker_id = 0;
    int ok = fir_source_debug(input, output, language, name, error, capacity, diagnostic, NULL);
    marked_source = 0;
    return ok;
}
