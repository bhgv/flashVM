/* Copyright (c) 2026 bhgv
 * EN: Evaluate and invoke local callables with the existing ABC task runtime.
 * RU: Вычислять и вызывать локальные функции через существующий runtime задач ABC.
 */


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_call_receiver(int name)
{
    source_task_access(name);
    return bindings[name] >= 0 || implicit_slot(name) ? source_read(name) : -1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_apply(int receiver, const int *arguments, unsigned count)
{
    const int chain = source_abc_chain(arguments, count, 0);
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = abc.apply %%v%d", value, receiver);
        if (chain >= 0)
        {
            fprintf(destination, ", %%v%d", chain);
        }
        fputc('\n', destination);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_launch_entry(int name)
{
    source_task_access(name);
    return bindings[name] >= 0 ? source_read(name) : source_abc_function(name);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_launch(int entry, const int *arguments, unsigned count, int statement, SourceMark at)
{
    if (count >= FIR_AS_ARGUMENTS)
    {
        source_error(FIR_DIAG_SEMANTIC, 0, at.offset, at.length, "asinc forwards up to seven arguments");
        return 0;
    }
    if (!failed)
    {
        const int engine = source_abc_class_value("flashvm.Async");
        if (statement)
        {
            int list = -1;
            for (unsigned i = 0; i < count; ++i)
            {
                list = source_abc_literal_item(list, arguments[i]);
            }
            const int values[] = {entry, source_abc_literal_value(list, -1, 1)};
            return source_abc_public_call(engine, "_call", values, 2);
        }
        int values[FIR_AS_ARGUMENTS] = {entry};
        if (count)
        {
            memcpy(values + 1, arguments, count * sizeof(*values));
        }
        return source_abc_public_call(engine, "run", values, count + 1U);
    }
    return 0;
}
