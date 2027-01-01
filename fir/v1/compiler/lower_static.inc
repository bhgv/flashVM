/* Copyright (c) 2026 bhgv
 * EN: Stage class-qualified AS3 expressions and effects in authored order.
 * RU: Подготовить обращения к членам классов AS3 в исходном порядке.
 */


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_static_candidate(int name)
{
    source_task_access(name);
    return bindings[name] < 0 && table_cells[name] < 0 && !implicit_slot(name);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_path_start(int name, char *path)
{
    snprintf(path, FIR_TEXT, "%s", names[name]);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_static_receiver(char *path, SourceMark at)
{
    char *separator = strrchr(path, '.');
    if (!separator)
    {
        reject("AS3 static access needs a class and member name");
        return 0;
    }
    *separator = 0;
    FirAbcType type = {0};
    source_project_class_type(path, &type, at, 0);
    memmove(path, separator + 1U, strlen(separator + 1U) + 1U);
    return source_abc_class_value(type.name);
}


/* EN: Write one class operand prefix and its validated member spelling.
 * RU: Записать начало операции с классом и проверенное имя члена. */
static void static_operand(const char *op, int receiver, const char *member)
{
    fprintf(destination, "%s %%v%d, ", op, receiver);
    fir_quote(destination, member);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_static_read(int receiver, const char *member)
{
    const int result = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = ", result);
        static_operand("abc.static_get", receiver, member);
        fputc('\n', destination);
    }
    return result;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_static_write(int receiver, const char *member, int value)
{
    if (!failed)
    {
        fputs("    ", destination);
        static_operand("abc.static_set", receiver, member);
        fprintf(destination, ", %%v%d\n", value);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_static_call(int receiver, const char *member, const int *arguments, unsigned count, int discard)
{
    const int chain = source_abc_chain(arguments, count, 0);
    const int result = discard ? -1 : table_value(T_ANY);
    if (!failed)
    {
        fputs("    ", destination);
        if (!discard)
        {
            fprintf(destination, "%%v%d: any = ", result);
        }
        static_operand(discard ? "abc.static_void" : "abc.static_call", receiver, member);
        if (chain >= 0)
        {
            fprintf(destination, ", %%v%d", chain);
        }
        fputc('\n', destination);
    }
    return result;
}
