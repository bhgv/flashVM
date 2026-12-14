/* Copyright (c) 2026 bhgv
 * EN: Record namespaces declared in the native AS3 entry script and lower E4X selectors.
 * RU: Хранить пространства входного скрипта AS3 и понижать выборки E4X.
 */

static int xml_namespace_uri[256]; /* URI's SSA index plus one, indexed by source binding. */
static int open_xml_uris[FIR_AS_ARGUMENTS - 2]; /* Lexically opened URI SSA values in declaration order. */
static unsigned open_xml_count; /* Number of active entries in open_xml_uris. */


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_reset_namespaces(void)
{
    memset(xml_namespace_uri, 0, sizeof(xml_namespace_uri));
    open_xml_count = 0;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_namespace(int name, int uri)
{
    if (failed || scope_depth || source_project_document() || source_project_function())
    {
        reject("namespace declaration requires the outer native AS3 entry script");
        return;
    }
    const int constructor = source_abc_constructor("Namespace");
    const int value = source_abc_construct(constructor, &uri, 1);
    source_abc_binding(name, value, 1, T_VOID);
    xml_namespace_uri[name] = uri + 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_use_namespace(int name)
{
    if (failed || scope_depth || source_project_document() || source_project_function() || !xml_namespace_uri[name])
    {
        reject("use namespace requires an earlier namespace in the outer AS3 entry script");
        return;
    }
    const int uri = xml_namespace_uri[name] - 1;
    for (unsigned i = 0; i < open_xml_count; ++i)
    {
        if (open_xml_uris[i] == uri)
        {
            return;
        }
    }
    if (open_xml_count == FIR_AS_ARGUMENTS - 2)
    {
        reject("too many open E4X namespaces in the native source profile");
        return;
    }
    open_xml_uris[open_xml_count++] = uri;
}


/* EN: Append the open namespace URI operands following the initialized arguments.
 * RU: Добавить операнды URI открытых пространств после подготовленных аргументов. */
static unsigned source_abc_open_xml(int *arguments, unsigned used)
{
    for (unsigned i = 0; i < open_xml_count; ++i)
    {
        arguments[used++] = open_xml_uris[i];
    }
    return used;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_xml_select(int receiver, int key, int space, unsigned flags)
{
    int arguments[FIR_AS_ARGUMENTS] = {key, space};
    const unsigned count = space >= 0 ? 2 : source_abc_open_xml(arguments, 1);
    char operand[] = FIR_ABC_XML_SELECT_OPERAND "0";
    if (space >= 0)
    {
        flags |= FIR_ABC_XML_QUALIFIED;
    }
    operand[sizeof(operand) - 2] += (char)flags;
    return source_abc_public_call(receiver, operand, arguments, count);
}
