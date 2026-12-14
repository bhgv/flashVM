/* Copyright (c) 2026 bhgv
 * EN: Lower bounded AS3 constructor expressions and public members into FIR values.
 * RU: Понижать ограниченный набор конструкторов AS3 и открытых членов в значения FIR.
 */


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_constructor(const char *name)
{
    const int value = table_value(T_ANY);
    if (strcmp(name, "XML") && strcmp(name, "XMLList") && strcmp(name, "QName") &&
        strcmp(name, "Namespace") && strcmp(name, "Object"))
    {
        reject("AS3 constructor is outside the native source profile");
    }
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = as.global_get \"%s\"\n", value, name);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_construct(int constructor, const int *arguments, unsigned count)
{
    const int chain = source_abc_chain(arguments, count, FIR_ABC_NATIVE_VALUES);
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = as.construct %%v%d", value, constructor);
        if (chain >= 0)
        {
            fprintf(destination, ", %%v%d", chain);
        }
        fputc('\n', destination);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_computed_read(int receiver, int key)
{
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = as.member_get %%v%d, %%v%d\n", value, receiver, key);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_public_read(int receiver, const char *name)
{
    const int key = table_value(T_STRING);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: string = const.string \"%s\"\n", key, name);
    }
    return source_abc_computed_read(receiver, key);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_public_call(int receiver, const char *name, const int *arguments, unsigned count)
{
    const int chain = source_abc_chain(arguments, count, FIR_ABC_NATIVE_VALUES);
    const int value = table_value(T_ANY);
    if (!failed)
    {
        if (chain < 0)
        {
            fprintf(destination, "    %%v%d: any = as.member_call %%v%d, \"%s\"\n", value, receiver, name);
        }
        else
        {
            fprintf(destination, "    %%v%d: any = as.member_call_args %%v%d, \"%s\", %%v%d\n", value, receiver, name, chain);
        }
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_binding(int name, int value, int constant, FirType annotation)
{
    if (!source_project_active() || !constant || annotation != T_VOID || table_values[value] != T_ANY)
    {
        source_declare(name, value, constant, annotation);
        return;
    }
    if (failed || scope_depth || bindings[name] >= 0)
    {
        reject("AS3 managed const requires a new binding in the outer scope");
        return;
    }
    bindings[name] = value;
    table_bindings[name] = T_ANY;
    immutable[name] = 1;
    source_debug_access("declare", value, names[name], debug_scopes[binding_scope[name]],
                        binding_scope[name], name + 1, location);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_computed_write(int receiver, int key, int value)
{
    const int arguments[] = {value, key};
    const int chain = source_abc_chain(arguments, 2, FIR_ABC_NATIVE_VALUES);
    if (!failed)
    {
        fprintf(destination, "    as.member_put %%v%d, %%v%d\n", receiver, chain);
    }
}
