/* Copyright (c) 2026 bhgv
 * EN: Record native AS3 namespace declarations and lower E4X selectors.
 * RU: Хранить объявления пространств AS3 и понижать выборки E4X.
 */


/* EN: A package or class declaration, independent of method-local SSA numbering.
 * RU: Объявление пакета или класса, независимое от SSA-нумерации метода. */
typedef struct SourceXmlNamespace
{
    char name[FIR_TEXT]; /* Authored identifier. / Идентификатор из исходника. */
    char uri[FIR_TEXT];  /* Quoted URI with the compiler's string escapes. / URI в кавычках. */
    int in_class;       /* True for a class declaration. / Объявление внутри класса. */
} SourceXmlNamespace;

static int xml_namespace_uri[256]; /* URI's SSA index plus one, indexed by source binding. */
static int open_xml_uris[FIR_AS_ARGUMENTS - 2]; /* Lexically opened URI SSA values in declaration order. */
static unsigned open_xml_count; /* Number of active entries in open_xml_uris. */
static SourceXmlNamespace scoped_xml[256]; /* Declarations in the current source unit. */
static unsigned scoped_xml_count; /* Number of initialized declarations in scoped_xml. */
static const SourceXmlNamespace *open_scoped_xml[FIR_AS_ARGUMENTS - 2]; /* Borrowed lexical namespaces. */
static unsigned open_scoped_count; /* Number of initialized entries in open_scoped_xml. */
static unsigned open_scope_floor[65]; /* Open scoped namespace count before each source block. */


/* EN: Save the namespace prefix at the entered lexical depth.
 * RU: Сохранить число пространств на входе в лексический блок. */
static void source_abc_namespace_enter(int depth)
{
    open_scope_floor[depth] = open_scoped_count;
}


/* EN: Restore the enclosing namespace prefix on leaving a lexical block.
 * RU: Восстановить набор пространств внешней области при выходе из блока. */
static void source_abc_namespace_leave(int depth)
{
    open_scoped_count = open_scope_floor[depth];
}


/* EN: Return the current namespace prefix length for entering a method.
 * RU: Вернуть длину набора пространств при входе в метод. */
static unsigned source_abc_namespace_extent(void)
{
    return open_scoped_count;
}


/* EN: Restore the checked prefix saved before compiling a method.
 * RU: Восстановить набор пространств, сохранённый перед компиляцией метода. */
static void source_abc_namespace_restore(unsigned count)
{
    open_scoped_count = count;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_reset_namespaces(void)
{
    memset(xml_namespace_uri, 0, sizeof(xml_namespace_uri));
    open_xml_count = 0;
    scoped_xml_count = 0;
    open_scoped_count = 0;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_namespace(int name, int uri)
{
    if (failed || scope_depth || source_project_document() || source_project_function())
    {
        reject("namespace declaration requires the outer native AS3 entry script");
        return;
    }
    const int constructor = source_abc_builtin_constructor("Namespace");
    const int value = source_abc_construct(constructor, &uri, 1);
    source_abc_binding(name, value, 1, T_VOID);
    xml_namespace_uri[name] = uri + 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_use_namespace(int name)
{
    if (failed)
    {
        return;
    }
    if (source_project_document() || source_project_function())
    {
        source_abc_open_namespace(names[name], source_project_document() != FIR_ABC_NO_BASE);
        return;
    }
    if (scope_depth || !xml_namespace_uri[name])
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


/* EN: Find name in the exact requested declaration scope, or return NULL.
 * RU: Найти name в указанной области объявления, иначе вернуть NULL. */
static const SourceXmlNamespace *source_xml_find(const char *name, int in_class)
{
    for (unsigned i = 0; i < scoped_xml_count; ++i)
    {
        if (scoped_xml[i].in_class == in_class && !strcmp(scoped_xml[i].name, name))
        {
            return &scoped_xml[i];
        }
    }
    return NULL;
}


/* EN: Resolve name in the class first when in_class is set, then in the package.
 * RU: При in_class искать name сначала в классе, затем в пакете. */
static const SourceXmlNamespace *source_xml_visible(const char *name, int in_class)
{
    const SourceXmlNamespace *local = in_class ? source_xml_find(name, 1) : NULL;
    return local ? local : source_xml_find(name, 0);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_scoped_namespace(const char *name, int in_class)
{
    if (failed || source_xml_find(name, in_class) || scoped_xml_count == sizeof(scoped_xml) / sizeof(*scoped_xml))
    {
        reject("duplicate or excessive AS3 namespace declaration");
        return;
    }
    SourceXmlNamespace *declaration = &scoped_xml[scoped_xml_count++];
    strcpy(declaration->name, name);
    strcpy(declaration->uri, token);
    declaration->in_class = in_class;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_qualify_member(char *member, const char *qualifier)
{
    if (!*qualifier || failed)
    {
        return;
    }
    const SourceXmlNamespace *declaration = source_xml_visible(qualifier, 1);
    if (!declaration)
    {
        reject("AS3 member qualifier needs a declared namespace");
        return;
    }
    char uri[FIR_TEXT];
    const size_t size = fir_unquote(declaration->uri, uri);
    const size_t used = strlen(member);
    if (size && (used + strlen(declaration->uri) + 1 >= FIR_TEXT))
    {
        reject("qualified AS3 member exceeds the FIR name limit");
        return;
    }
    if (size)
    {
        member[used] = FIR_ABC_MEMBER_NAMESPACE;
        memcpy(member + used + 1, uri, size + 1);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_open_namespace(const char *name, int in_class)
{
    const SourceXmlNamespace *declaration = source_xml_visible(name, in_class);
    if (!declaration)
    {
        reject("use namespace requires an earlier declaration in this class or package");
        return;
    }
    for (unsigned i = 0; i < open_scoped_count; ++i)
    {
        if (!strcmp(open_scoped_xml[i]->uri, declaration->uri))
        {
            return;
        }
    }
    if (open_scoped_count == FIR_AS_ARGUMENTS - 2)
    {
        reject("too many open E4X namespaces in the native source profile");
        return;
    }
    open_scoped_xml[open_scoped_count++] = declaration;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_open_member(char *name)
{
    if (failed || !open_scoped_count || !fir_abc_member_name(name))
    {
        return;
    }
    FirAbcOpenSet set = {0};
    for (unsigned i = 0; i < open_scoped_count; ++i)
    {
        char uri[FIR_TEXT];
        if (!fir_unquote(open_scoped_xml[i]->uri, uri))
        {
            continue; /* Public lookup already participates. / Public уже участвует в поиске. */
        }
        unsigned j = 0;
        while (j < set.count && strcmp(set.uris[j], uri))
        {
            ++j;
        }
        if (j == set.count)
        {
            strcpy(set.uris[set.count++], uri);
        }
    }
    const unsigned index = source_class_open_set(&set, location);
    if (index)
    {
        const FirAbcMember *native = fir_abc_source_member(name, source_project_document());
        char operand[FIR_TEXT];
        const int length = snprintf(operand, sizeof(operand), "%c%u:%s", FIR_ABC_OPEN_REFERENCE, index,
            native ? native->name : name);
        if (length < 0 || (size_t)length + 2U >= sizeof(operand))
        {
            reject("AS3 member with an open namespace exceeds the FIR name limit");
            return;
        }
        strcpy(name, operand);
    }
}


/* EN: Emit a fresh URI constant for a borrowed declaration in the current FIR body.
 * RU: Выпустить новую константу URI из объявления в текущем теле FIR. */
static int source_xml_uri(const SourceXmlNamespace *declaration)
{
    const int value = table_value(T_STRING);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: string = const.string %s\n", value, declaration->uri);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_xml_namespace(const char *name)
{
    const int binding = source_name();
    const SourceXmlNamespace *declaration = source_xml_visible(name, source_project_document());
    if (!declaration || bindings[binding] >= 0)
    {
        return source_read(binding);
    }
    const int constructor = source_abc_builtin_constructor("Namespace");
    const int uri = source_xml_uri(declaration);
    return source_abc_construct(constructor, &uri, 1);
}


/* EN: Append the open namespace URI operands following the initialized arguments.
 * RU: Добавить операнды URI открытых пространств после подготовленных аргументов. */
static unsigned source_abc_open_xml(int *arguments, unsigned used)
{
    for (unsigned i = 0; i < open_xml_count; ++i)
    {
        arguments[used++] = open_xml_uris[i];
    }
    for (unsigned i = 0; i < open_scoped_count; ++i)
    {
        arguments[used++] = source_xml_uri(open_scoped_xml[i]);
    }
    return used;
}


/* EN: Lower a read or a write through the chosen namespace and operands in source order.
 * RU: Понизить чтение или запись через выбранное пространство и вычисленные операнды. */
static int source_xml_access(int receiver, int key, int space, int value, unsigned flags, const char *operation)
{
    int arguments[FIR_AS_ARGUMENTS] = {key};
    unsigned count = 1;
    if (value >= 0)
    {
        arguments[count++] = value;
    }
    if (space >= 0)
    {
        flags |= FIR_ABC_XML_QUALIFIED;
        arguments[count++] = space;
    }
    else if (!(flags & FIR_ABC_XML_ANY_NAMESPACE))
    {
        count = source_abc_open_xml(arguments, count);
    }
    char operand[sizeof(FIR_ABC_XML_SELECT_OPERAND) + 1];
    snprintf(operand, sizeof(operand), "%s%c", operation, FIR_ABC_XML_FLAG_DIGITS[flags]);
    return source_abc_public_call(receiver, operand, arguments, count);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_xml_select(int receiver, int key, int space, unsigned flags)
{
    return source_xml_access(receiver, key, space, -1, flags, FIR_ABC_XML_SELECT_OPERAND);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_xml_write(int receiver, int key, int space, int value, unsigned flags)
{
    source_xml_access(receiver, key, space, value, flags, FIR_ABC_XML_PUT_OPERAND);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_xml_delete(int receiver, int key, int space, unsigned flags)
{
    return source_xml_access(receiver, key, space, -1, flags, FIR_ABC_XML_DELETE_OPERAND);
}
