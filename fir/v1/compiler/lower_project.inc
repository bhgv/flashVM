/* Copyright (c) 2026 bhgv
 * EN: Adapt private scalar cells and ordered arguments to the ABC project IR.
 * RU: Связать скалярные ячейки и упорядоченные аргументы с FIR для ABC.
 */
#include "fir_abc_display.h"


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


/* EN: Verify ordered operands before building the internal argument chain.
 * Borrow arguments and return its SSA head, or -1 for an empty list.
 * RU: Проверить аргументы до построения цепочки. Заимствовать вектор
 * и вернуть её первый индекс SSA либо -1 для пустого списка. */
static int source_abc_chain(const int *arguments, unsigned count, unsigned flags)
{
    for (unsigned i = 0; i < count && !failed; ++i)
    {
        if (!fir_abc_accepts(flags, i, table_values[arguments[i]]))
        {
            reject("argument type does not match the AS3 signature");
        }
    }
    int chain = -1;
    while (count && !failed)
    {
        const int argument = arguments[--count];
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
    return chain;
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


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_call(int name, const int *arguments, unsigned count)
{
    const char *target = source_abc_target(name);
    if (!target || failed)
    {
        return 0;
    }
    const int chain = source_abc_chain(arguments, count, 0);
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


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_frame_scripts(const char *path)
{
    const FirAbcMember *member = fir_abc_member(path);
    return member && (member->flags & FIR_ABC_FRAME_SCRIPTS);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_function(int name)
{
    const char *target = source_abc_target(name);
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = abc.function \"%s\"\n", value, target);
    }
    return value;
}


/* EN: Return a checked member signature or report the unsupported authored path.
 * RU: Вернуть проверенную сигнатуру или сообщить о неподдерживаемом пути. */
static const FirAbcMember *source_abc_member(const char *path, unsigned operation)
{
    const FirAbcMember *member = fir_abc_member(path);
    if (!fir_abc_allows(member, source_project_document(), operation))
    {
        reject("AS3 document member is unavailable on the declared base");
        return NULL;
    }
    return member;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_read(const char *path)
{
    const FirAbcMember *member = source_abc_member(path, FIR_ABC_READ);
    if (member && member->result != T_F64)
    {
        reject("numeric expression requires a Number property");
    }
    const int value = table_value(T_F64);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: f64 = abc.get \"%s\"\n", value, path);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_write(const char *path, int value)
{
    source_abc_member(path, FIR_ABC_WRITE);
    source_numeric_identity(value);
    if (!failed)
    {
        fprintf(destination, "    abc.set \"%s\", %%v%d\n", path, value);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_receiver(const char *path)
{
    const FirAbcMember *member = source_abc_member(path, FIR_ABC_INVOKE);
    if (failed || !(member->flags & FIR_ABC_GRAPHICS))
    {
        return -1;
    }
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = abc.get \"graphics\"\n", value);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_invoke(const char *path, int receiver, const int *arguments, unsigned count)
{
    const FirAbcMember *member = source_abc_member(path, FIR_ABC_INVOKE);
    if (failed)
    {
        return;
    }
    if (!fir_abc_arity(member, count))
    {
        reject("wrong argument count for AS3 document method");
        return;
    }
    const int chain = source_abc_chain(arguments, count, member->flags);
    if (!failed)
    {
        fputs("    abc.invoke ", destination);
        if (receiver >= 0)
        {
            fprintf(destination, "%%v%d, ", receiver);
        }
        fprintf(destination, "\"%s\"", path);
        if (chain >= 0)
        {
            fprintf(destination, ", %%v%d", chain);
        }
        fputc('\n', destination);
    }
}
