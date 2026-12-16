/* Copyright (c) 2026 bhgv
 * EN: Stage the instance receiver and qualified base operands in source FIR.
 * RU: Подготовить получателя экземпляра и операнды базового класса в FIR.
 */


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_self(void)
{
    if (!source_class_use_receiver())
    {
        reject("this requires an AS3 instance method");
        return 0;
    }
    return table_operation(T_ANY, "abc.get \"" FIR_ABC_THIS_OPERAND "\"", -1, -1);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_base_path(char *path, const char *member)
{
    const FirAbcMember *native = fir_abc_source_member(member, source_project_document());
    const char *name = native ? native->name : member;
    const int size = snprintf(path, FIR_TEXT, "%c%s", FIR_ABC_BASE_REFERENCE, name);
    if (size < 0 || size >= FIR_TEXT)
    {
        reject("AS3 base member name is too long");
    }
}


/* EN: Preserve explicit lexical dispatch and open namespace operands in staged FIR.
 * RU: Сохранить явный поиск от базы и открытые пространства имён в FIR. */
static const char *source_abc_instance_operand(const char *path, const FirAbcMember *native)
{
    return native && *path != FIR_ABC_OPEN_REFERENCE && *path != FIR_ABC_BASE_REFERENCE ? native->name : path;
}
