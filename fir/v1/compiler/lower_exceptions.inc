/* Copyright (c) 2026 bhgv
 * EN: Lower one protected AS3 block and its lexical handler to checked FIR.
 * RU: Понижать защищённый блок AS3 с лексическим обработчиком в проверяемый FIR.
 */

/* EN: Return the borrowed ABC name of type, or the empty name for the wildcard.
 * RU: Вернуть заимствованное имя ABC типа type или пустую строку для звёздочки. */
static const char *catch_type(const FirAbcType *type)
{
    switch (type->kind)
    {
    case T_ANY: return "";
    case T_STRING: return "String";
    case T_I32: return "int";
    case T_ABC_UINT: return "uint";
    case T_F64: return "Number";
    case T_BOOL: return "Boolean";
    case T_ABC_CLASS: return type->name;
    default: return NULL;
    }
}


/* EN/RU: See source_abc_flow.h. / См. source_abc_flow.h. */
int source_abc_catch(int id, int clause, int name, const FirAbcType *type)
{
    const int closed = path_closed;
    const char *qualified = catch_type(type);
    if (!failed && (!qualified || !strcmp(names[name], "true") || !strcmp(names[name], "false")))
    {
        reject("invalid AS3 catch declaration");
    }
    if (!failed)
    {
        name = local_shadow(name, 0);
    }
    if (!failed)
    {
        const int required = clause ? 1 : 2;
        if (blocks_used > FIR_BLOCKS - required)
        {
            reject("exception handler block limit exceeded");
        }
        else
        {
            blocks_used += required;
        }
    }
    const int value = table_value(T_ANY);
    if (!failed)
    {
        if (!closed)
        {
            fprintf(destination, "    jump ^try%d_join\n", id);
        }
        fprintf(destination, "^try%d_catch%d:\n    %%v%d: any = abc.catch ", id, clause, value);
        fir_quote(destination, qualified);
        if (clause)
        {
            fprintf(destination, ", ^try%d_catch0", id);
        }
        fputc('\n', destination);
        fir_source_statement_line(location.line);
        source_abc_bind_box(name, value, 0, type, 1);
    }
    path_closed = 0;
    return closed;
}


/* EN: Join the typed arms of id when at least one branch can continue.
 * RU: Соединить ветви id, если хотя бы одна из них может продолжиться. */
static void join_catches(int id, int all_closed)
{
    const int closed = all_closed && path_closed;
    if (!failed && !closed)
    {
        if (blocks_used >= FIR_BLOCKS)
        {
            reject("exception join block limit exceeded");
            return;
        }
        ++blocks_used;
        if (!path_closed)
        {
            fprintf(destination, "    jump ^try%d_join\n", id);
        }
        fprintf(destination, "^try%d_join:\n", id);
    }
    path_closed = closed;
}


/* EN/RU: See source_abc_flow.h. / См. source_abc_flow.h. */
void source_abc_throw(int value)
{
    if (!failed)
    {
        fprintf(destination, "    abc.throw %%v%d\n", value);
    }
    path_closed = 1;
}


/* EN/RU: See source_abc_flow.h. / См. source_abc_flow.h. */
void source_abc_void_end(void)
{
    terminal = path_closed;
}
