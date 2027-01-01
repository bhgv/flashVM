/* Copyright (c) 2026 bhgv
 * EN: Lower native AS3 named calls and primitive conversions.
 * RU: Понижать именные вызовы и преобразования простых типов AS3.
 */


/* EN/RU: See source_abc_call.h. / См. source_abc_call.h. */
unsigned source_abc_bare_flags(int name)
{
    if (bindings[name] >= 0 || !source_class_active() || source_project_callable(names[name]))
    {
        return 0;
    }
    const FirAbcDisplayBase base = source_project_document();
    const FirAbcMember *member = fir_abc_source_member(names[name], base);
    return fir_abc_allows(member, base, FIR_ABC_INVOKE) ? member->flags : 0;
}


/* EN: Resolve a name index to an unshadowed project-owned function spelling.
 * RU: Разрешить индекс имени в незатенённое имя функции проекта. */
static const char *source_abc_target(int name)
{
    if (bindings[name] >= 0)
    {
        reject("local binding shadows the imported AS3 function");
        return NULL;
    }
    return source_project_target(names[name], location);
}


/* EN: Spell one admitted managed scalar type for staged FIR.
 * RU: Записать имя поддерживаемого скалярного типа для FIR. */
static const char *source_abc_type_spelling(FirType type)
{
    switch (type)
    {
    case T_F64:
        return "f64";
    case T_BOOL:
        return "bool";
    case T_STRING:
        return "string";
    default:
        return "any";
    }
}


/* EN: Emit a typed call with borrowed target and evaluated operands.
 * RU: Выпустить типизированный вызов по имени цели и готовым операндам. */
static int source_abc_emit_call(const char *operation, const char *target,
    const int *arguments, unsigned count, int discard)
{
    if (!target || failed)
    {
        return 0;
    }
    const int chain = source_abc_chain(arguments, count, 0);
    const int value = discard ? -1 : table_value(T_ANY);
    if (!failed)
    {
        fputs("    ", destination);
        if (!discard)
        {
            fprintf(destination, "%%v%d: any = ", value);
        }
        fprintf(destination, "%s ", operation);
        fir_quote(destination, target);
        if (chain >= 0)
        {
            fprintf(destination, ", %%v%d", chain);
        }
        fputc('\n', destination);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_call(int name, const int *arguments, unsigned count, int discard)
{
    const char *spelling = names[name];
    const char *operation = discard ? "abc.call_void" : "abc.call";
    if (bindings[name] < 0 && !source_project_callable(spelling))
    {
        if (!strcmp(spelling, "uint"))
        {
            return source_abc_integer_conversion(arguments, count, T_ABC_UINT);
        }
        if (fir_abc_primitive_call(spelling))
        {
            if (count != 1)
            {
                const SourceMark at = source_mark();
                source_error(FIR_DIAG_SEMANTIC, 0, at.offset, at.length,
                             "AS3 primitive conversion requires exactly one argument");
                return 0;
            }
            return source_abc_emit_call(operation, spelling, arguments, count, discard);
        }
        if (source_class_active() && !source_class_instance_initializer())
        {
            /* EN: A later declaration is resolved by the same linker as an
             * explicit this call. Keep imports and local callables first.
             * RU: Позднее объявление разрешит тот же компоновщик, что и для
             * this. Импорт и локальные функции сохраняют приоритет. */
            char path[FIR_TEXT];
            implicit_path(name, path);
            if (discard)
            {
                const int receiver = source_abc_receiver(path);
                source_abc_invoke(path, receiver, arguments, count);
                return -1;
            }
            return source_abc_method(path, arguments, count);
        }
    }
    return source_abc_emit_call(operation, source_abc_target(name), arguments, count, discard);
}
