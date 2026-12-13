/* Copyright (c) 2026 bhgv
 * EN: Adapt private scalar cells and ordered arguments to the ABC project IR.
 * RU: Связать скалярные ячейки и упорядоченные аргументы с FIR для ABC.
 */


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_parameter(int name, FirType type)
{
    const unsigned slot = source_project_parameter(type, location);
    if (!slot || failed)
    {
        return;
    }
    int value = table_value(T_F64);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: f64 = abc.param %u\n", value, slot);
        source_declare(name, value, 0, T_F64);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_call(int name, const int *arguments, unsigned count)
{
    if (bindings[name] >= 0)
    {
        reject("local binding shadows the imported AS3 function");
        return 0;
    }
    const char *target = source_project_target(names[name], location);
    if (!target || failed)
    {
        return 0;
    }
    int chain = -1;
    while (count && !failed)
    {
        const int argument = source_numeric_identity(arguments[--count]);
        const int item = table_value(T_AS_ARGS);
        if (!failed)
        {
            fprintf(destination, "    %%v%d: as.args = as.arg %%v%d", item, argument);
            if (chain >= 0)
            {
                fprintf(destination, ", %%v%d", chain);
            }
            fputc('\n', destination);
            chain = item;
        }
    }
    const int value = table_value(T_F64);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: f64 = abc.call \"%s\"", value, target);
        if (chain >= 0)
        {
            fprintf(destination, ", %%v%d", chain);
        }
        fputc('\n', destination);
    }
    return value;
}
