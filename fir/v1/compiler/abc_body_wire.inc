/* Copyright (c) 2026 bhgv
 * EN: Serialize a lowered ABC method body, exceptions and activation traits.
 * RU: Записывать тело метода ABC, его исключения и слоты активации.
 */


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_body(FirAbcBuffer *file, unsigned method, unsigned stack, unsigned locals,
    unsigned outer, unsigned scope, const unsigned char *code, size_t size, const FirAbcBodyTables *exceptions)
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
    fir_abc_uint(file, exceptions ? exceptions->trait_count : 0);
    if (exceptions && exceptions->trait_count)
    {
        fir_abc_bytes(file, exceptions->traits.data, exceptions->traits.size);
    }
}


/* EN: Release the owned tables of a body, including partially written traits.
 * RU: Освободить собственные таблицы тела, включая частично записанные слоты. */
static void release_body_tables(FirAbcBodyTables *tables)
{
    free(tables->items);
    free(tables->traits.data);
}


enum
{
    ABC_PACKAGE_EXPORT = 1U, /* Public package method. / Открытый метод пакета. */
    ABC_PACKAGE_WORKER = 2U /* Closure body of a task. / Тело замыкания задачи. */
};


/* EN: Write the exported signature or its closed worker signature using the same fixed types.
 * RU: Записать сигнатуру экспорта либо закрытого тела с теми же фиксированными типами. */
static void package_signature(FirAbcBuffer *file, const FirAbcProgram *program, int worker)
{
    const unsigned packed = worker ? program->package_rest : 0U;
    fir_abc_uint(file, program->parameters + (packed != 0));
    fir_abc_uint(file, program->package_task && !worker ? program->package_task : program->root_result);
    for (unsigned i = 0; i < program->parameters; ++i)
    {
        fir_abc_uint(file, program->root_parameters[i]);
    }
    if (packed)
    {
        fir_abc_uint(file, packed);
    }
    fir_abc_uint(file, program->label);
    if (worker)
    {
        fir_abc_byte(file, program->body_flags & ~ABC_METHOD_NEED_REST);
    }
    else
    {
        fir_abc_method_options(file, &program->root_defaults,
            program->package_task ? program->root.flags : program->body_flags);
    }
}


/* EN: Append signatures, the optional method trait and the owned script bodies.
 * RU: Дописать сигнатуры, необязательный член метода и тела скрипта. */
static void script(FirAbcBuffer *file, const FirAbcProgram *program, const FirModule *module)
{
    const int function = program->exported != 0;
    const int asynchronous = program->package_task != 0;
    const unsigned methods = 1U + function + asynchronous;
    const unsigned char initializer[] = {0, 0, 0, (unsigned char)(function ? 0 : program->body_flags)};
    fir_abc_byte(file, methods);
    fir_abc_bytes(file, initializer, sizeof(initializer));
    if (function)
    {
        package_signature(file, program, 0);
    }
    if (asynchronous)
    {
        package_signature(file, program, 1);
    }
    fir_abc_write_metadata(file, program);
    const unsigned char header[] = {0, 1, 0}; /* No classes, one script. / Скрипт без классов. */
    fir_abc_bytes(file, header, sizeof(header));
    fir_abc_byte(file, function ? 1 : 0);
    if (function)
    {
        fir_abc_uint(file, program->exported);
        const FirAbcMetadataRange metadata = program->metadata ? program->metadata->exported : (FirAbcMetadataRange){0};
        const unsigned char method_trait[] = {(unsigned char)(1U | (metadata.count ? ABC_TRAIT_METADATA : 0U)),
                                              0, ABC_PACKAGE_EXPORT}; /* Method trait and auto dispatch id. */
        fir_abc_bytes(file, method_trait, sizeof(method_trait));
        fir_abc_write_trait_metadata(file, metadata);
    }
    fir_abc_byte(file, methods);
    if (function)
    {
        const unsigned char ready[] = {0x47}; /* The trait supplies the method. / Метод задан членом. */
        fir_abc_body(file, 0, 0, 1, 0, 0, ready, sizeof(ready), NULL);
    }
    if (asynchronous)
    {
        const FirAbcBody *launcher = &program->root;
        fir_abc_body(file, ABC_PACKAGE_EXPORT, launcher->stack, launcher->locals, 1, 1,
            launcher->code.data, launcher->code.size, NULL);
    }
    const unsigned body = asynchronous ? ABC_PACKAGE_WORKER : function ? ABC_PACKAGE_EXPORT : 0;
    const unsigned locals = fir_abc_local_start(program) + (unsigned)module->value_count;
    fir_abc_body(file, body, program->stack, locals + (program->tables.trait_count != 0),
        function ? 1 : 0, 1, program->code.data, program->code.size, &program->tables);
}


/* EN: Stage the async package export in the script's lexical scope.
 * RU: Подготовить асинхронный экспорт в лексической области скрипта. */
static int package_launcher(FirAbcProgram *program)
{
    const unsigned forwarded = program->parameters + program->rest_parameter;
    if (forwarded >= FIR_AS_ARGUMENTS)
    {
        return 0;
    }
    program->package_task = fir_abc_qname(program, "flashvm.Task");
    if (program->rest_parameter)
    {
        program->package_rest = fir_abc_qname(program, "Array");
    }
    FirAbcBody *launcher = &program->root;
    launcher->stack = forwarded + 2U;
    launcher->locals = forwarded + 1U;
    launcher->flags = program->rest_parameter ? ABC_METHOD_NEED_REST : 0U;
    fir_abc_operand(&launcher->code, ABC_GET_LEX, fir_abc_qname(program, "flashvm.Async"));
    fir_abc_operand(&launcher->code, ABC_NEW_FUNCTION, ABC_PACKAGE_WORKER);
    for (unsigned i = 1; i <= forwarded; ++i)
    {
        fir_abc_operand(&launcher->code, ABC_LOAD, i);
    }
    fir_abc_operand(&launcher->code, ABC_CALL_PROPERTY, fir_abc_qname(program, "run"));
    fir_abc_uint(&launcher->code, forwarded + 1U);
    fir_abc_byte(&launcher->code, ABC_RETURN_VALUE);
    return !launcher->code.failed;
}
