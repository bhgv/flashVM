/* Copyright (c) 2026 bhgv
 * EN: Serialize a lowered ABC method body and its exception table.
 * RU: Записывать тело метода ABC и его таблицу исключений.
 */


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_body(FirAbcBuffer *file, unsigned method, unsigned stack, unsigned locals,
    unsigned outer, unsigned scope, const unsigned char *code, size_t size, const FirAbcExceptions *exceptions)
{
    fir_abc_uint(file, method);
    fir_abc_uint(file, stack);
    fir_abc_uint(file, locals);
    fir_abc_uint(file, outer);
    fir_abc_uint(file, scope);
    fir_abc_uint(file, (uint32_t)size);
    fir_abc_bytes(file, code, size);
    const unsigned count = exceptions ? exceptions->count : 0;
    fir_abc_uint(file, count);
    for (unsigned i = 0; i < count; ++i)
    {
        const FirAbcException *item = &exceptions->items[i];
        fir_abc_uint(file, item->from + exceptions->prefix);
        fir_abc_uint(file, item->to + exceptions->prefix);
        fir_abc_uint(file, item->target + exceptions->prefix);
        fir_abc_uint(file, item->type);
        fir_abc_byte(file, 0); /* Catch value is stored directly in a local. */
    }
    fir_abc_byte(file, 0); /* No method body traits. */
}


/* EN: Append signatures, the optional method trait and the owned script bodies.
 * RU: Дописать сигнатуры, необязательный член метода и тела скрипта. */
static void script(FirAbcBuffer *file, const FirAbcProgram *program, const FirModule *module)
{
    const int function = program->exported != 0;
    const unsigned char initializer[] = {0, 0, 0, (unsigned char)(function ? 0 : program->body_flags)};
    fir_abc_byte(file, function ? 2 : 1);
    fir_abc_bytes(file, initializer, sizeof(initializer));
    if (function)
    {
        fir_abc_uint(file, program->parameters);
        fir_abc_uint(file, program->root_result);
        for (unsigned i = 0; i < program->parameters; ++i)
        {
            fir_abc_uint(file, program->root_parameters[i]);
        }
        fir_abc_uint(file, program->label);
        fir_abc_method_options(file, &program->root_defaults, program->body_flags);
    }
    const unsigned char header[] = {0, 0, 1, 0}; /* No metadata/classes, one script. */
    fir_abc_bytes(file, header, sizeof(header));
    fir_abc_byte(file, function ? 1 : 0);
    if (function)
    {
        fir_abc_uint(file, program->exported);
        const unsigned char method_trait[] = {1, 0, 1}; /* Method trait, auto dispatch id, method 1. */
        fir_abc_bytes(file, method_trait, sizeof(method_trait));
    }
    fir_abc_byte(file, function ? 2 : 1);
    if (function)
    {
        const unsigned char ready[] = {0x47}; /* The trait supplies the method. / Метод задан членом. */
        fir_abc_body(file, 0, 0, 1, 0, 0, ready, sizeof(ready), NULL);
    }
    fir_abc_body(file, function ? 1 : 0, program->stack, fir_abc_local_start(program) + (unsigned)module->value_count,
        function ? 1 : 0, 1, program->code.data, program->code.size, &program->exceptions);
}
