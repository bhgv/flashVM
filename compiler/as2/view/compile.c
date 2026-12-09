/* Copyright (c) 2026 bhgv
 * EN: Validate a source unit with its own dialect before shared AVM1 lowering.
 * RU: Проверить исходник синтаксическим анализатором его диалекта перед понижением в AVM1.
 */
#include <string.h>
#include "frontend.h"
#include "backend.h"

#ifdef AVM1_VIEW_AS1
typedef As1Diagnostic ViewSyntaxDiagnostic; /* AS1 frontend diagnostic. */
#define view_check as1_check /* AS1 syntax-only validation. */
#define VIEW_EMIT_AS1 1 /* Mark FIR as AS1. */
#else
typedef As2Diagnostic ViewSyntaxDiagnostic; /* AS2 frontend diagnostic. */
#define view_check as2_check /* AS2 syntax-only validation. */
#define VIEW_EMIT_AS1 0 /* Mark FIR as AS2. */
#endif


/* EN: Validate borrowed bytes/size and compile to output/capacity. Set written or
 * the optional diagnostic. Return 0 on failure without publishing partial FIR.
 * Calls must be serialized with the dialect frontend and the shared AVM1 emitter.
 * RU: Проверить bytes/size и скомпилировать в output/capacity. Заполнить written
 * или необязательную diagnostic. При ошибке вернуть 0 без публикации части FIR.
 * Вызовы сериализуются с анализатором диалекта и общим генератором AVM1. */
static int compile(const void *bytes, size_t size, unsigned char *output,
                   size_t capacity, size_t *written, Avm1ViewDiagnostic *diagnostic, int debug)
{
    ViewSyntaxDiagnostic syntax;
    if (written)
    {
        *written = 0;
    }
    if (diagnostic)
    {
        memset(diagnostic, 0, sizeof(*diagnostic));
    }
    if (!bytes || !output || !written || !size || size > AVM1_VIEW_SOURCE_MAX)
    {
        return 0;
    }
    if (!view_check(bytes, size, &syntax))
    {
        if (diagnostic)
        {
            diagnostic->code = syntax.code;
            diagnostic->line = syntax.line;
            diagnostic->column = syntax.column;
            diagnostic->offset = syntax.offset;
        }
        return 0;
    }
    return avm1_view_emit(VIEW_EMIT_AS1, bytes, size, output, capacity, written, diagnostic, debug);
}


/* EN/RU: See the dialect View header. / См. заголовок View соответствующего диалекта. */
int AVM1_VIEW_COMPILE(const void *bytes, size_t size, unsigned char *output,
                     size_t capacity, size_t *written, Avm1ViewDiagnostic *diagnostic)
{
    return compile(bytes, size, output, capacity, written, diagnostic, 0);
}

#ifndef AVM1_VIEW_AS1


/* EN/RU: See view.h. / См. view.h. */
int as2_view_compile_debug(const void *bytes, size_t size, unsigned char *output,
                          size_t capacity, size_t *written, As2ViewDiagnostic *diagnostic)
{
    return compile(bytes, size, output, capacity, written, diagnostic, 1);
}


/* EN/RU: See backend.h. / См. backend.h. */
int as2_view_compile_trace(const void *bytes, size_t size, unsigned char *output,
                          size_t capacity, size_t *written, As2ViewDiagnostic *diagnostic, int entry_only)
{
    return compile(bytes, size, output, capacity, written, diagnostic, entry_only ? 3 : 2);
}
#endif
