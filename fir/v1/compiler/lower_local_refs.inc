/* Copyright (c) 2026 bhgv
 * EN: Expose AS3 frame cells to lexical closures and explicit Ref expressions.
 * RU: Открывать ячейки кадров AS3 замыканиям и явным выражениям Ref.
 */


/* EN: Share the borrowed local cell. For an internal closure a native reference
 * type can use a private wildcard cell because authored writes still coerce values.
 * RU: Сделать заимствованную ячейку общей. Для внутреннего замыкания нативная
 * ссылочная переменная может храниться в закрытой ячейке *, так как записи приводятся. */
static int local_ref(int name, SourceMark mark, int closure)
{
    source_restore(mark);
    source_task_access(name);
    if (failed)
    {
        return 0;
    }
    if (name < 0 || name >= name_count || bindings[name] < 0 || immutable[name] || table_cells[name] < 0)
    {
        reject("ref requires a mutable local with a supported type");
        return 0;
    }
    const FirAbcType *type = &abc_local_types[name];
    const int native = type->kind == T_ABC_CLASS && fir_abc_platform_class(type->name);
    if (type->kind == T_VOID || (native && !closure))
    {
        reject("ref requires a mutable local with a supported type");
        return 0;
    }
    if (type->kind == T_ANY || native)
    {
        return table_operation(T_ANY, "abc.local_ref", table_cells[name], -1);
    }
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = abc.typed_local_ref \"%s\", %%v%d\n",
            value, source_abc_local_type(type), table_cells[name]);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_local_ref(int name, SourceMark mark)
{
    return local_ref(name, mark, 0);
}
