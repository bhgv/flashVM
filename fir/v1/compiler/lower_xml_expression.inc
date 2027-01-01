/* Copyright (c) 2026 bhgv
 * EN: Lower bounded AS3 constructor expressions and public members into FIR values.
 * RU: Понижать ограниченный набор конструкторов AS3 и открытых членов в значения FIR.
 */


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_constructor(const char *name)
{
    FirAbcType annotation = {0};
    source_project_class_type(name, &annotation, location, 1);
    return source_abc_class_value(annotation.name);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_vector_constructor(const char *name, const char *element)
{
    const char *factory = "__AS3__.vec.Vector";
    const char *resolved = source_project_default_owner(name);
    FirAbcType type = {0};
    if (!resolved || (strcmp(resolved, "Vector") && strcmp(resolved, factory)))
    {
        source_error(FIR_DIAG_SYNTAX, 0, location.offset, location.length,
            "a parameterized constructor requires Vector");
        return 0;
    }
    /* EN: An implicit Vector has the same SWF10 gate as its explicit import.
     * RU: Неявная фабрика Vector требует SWF10 так же, как её явный импорт. */
    if (!strcmp(resolved, "Vector") || !strcmp(name, factory))
    {
        source_project_class_type(factory, &type, location, 0);
    }
    const int wildcard = !strcmp(element, "*");
    if (!wildcard && strcmp(element, "int") && strcmp(element, "uint"))
    {
        source_project_class_type(element, &type, location, 0);
        element = type.name;
    }
    const int base = source_abc_class_value(factory);
    const int parameter = wildcard ? table_operation(T_ANY, "abc.nullish \"null\"", -1, -1) :
        source_abc_class_value(element);
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = abc.apply_type %%v%d, %%v%d\n", value, base, parameter);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_class_value(const char *name)
{
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = as.global_get ", value);
        fir_quote(destination, name);
        fputc('\n', destination);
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
int source_abc_literal_item(int list, int value)
{
    const int item = table_value(T_AS_ARGS);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: as.args = as.arg %%v%d", item, value);
        if (list >= 0)
        {
            fprintf(destination, ", %%v%d", list);
        }
        fputc('\n', destination);
    }
    return item;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_array_elision(int list, int *holes, unsigned index)
{
    const int key = table_value(T_F64);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: f64 = const.f64 %u\n", key, index);
    }
    *holes = source_abc_literal_item(*holes, key);
    /* EN: The temporary element is deleted before publishing the array.
     * RU: Временный элемент удаляется до передачи массива вызывающему. */
    return source_abc_literal_item(list, key);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_literal_value(int list, int holes, int array)
{
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = abc.%s_literal (", value, array ? "array" : "object");
        if (list >= 0)
        {
            fprintf(destination, "%%v%d", list);
        }
        if (holes >= 0)
        {
            fprintf(destination, ", %%v%d", holes);
        }
        fputs(")\n", destination);
    }
    return value;
}


#include "lower_xml_namespace.inc"


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_computed_read(int receiver, int key)
{
    if (open_xml_count || open_scoped_count)
    {
        return source_abc_xml_select(receiver, key, -1, 0);
    }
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
void source_abc_typed_binding(int name, int value, int constant, const FirAbcType *annotation)
{
    if (source_project_active() && fir_abc_boxed_local(annotation->kind))
    {
        source_abc_declare_box(name, value, constant, annotation, 0);
        return;
    }
    if (source_project_active() && annotation->kind == T_VOID && table_values[value] == T_STRING)
    {
        const FirAbcType any = {T_ANY, ""};
        source_abc_declare_box(name, value, constant, &any, 1);
        return;
    }
    source_declare(name, value, constant, annotation->kind);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_binding(int name, int value, int constant, FirType annotation)
{
    const FirAbcType type = {annotation, ""};
    source_abc_typed_binding(name, value, constant, &type);
}

/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_computed_write(int receiver, int key, int value)
{
    if (open_xml_count || open_scoped_count)
    {
        source_abc_xml_write(receiver, key, -1, value, 0);
        return;
    }
    const int arguments[] = {value, key};
    const int chain = source_abc_chain(arguments, 2, FIR_ABC_NATIVE_VALUES);
    if (!failed)
    {
        fprintf(destination, "    as.member_put %%v%d, %%v%d\n", receiver, chain);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_xml_text(const char *text, size_t size)
{
    const int value = table_value(T_STRING);
    if (failed)
    {
        return value;
    }
    fprintf(destination, "    %%v%d: string = const.string \"", value);
    for (size_t i = 0; i < size; ++i)
    {
        const char byte = text[i];
        if (byte == '\n' || byte == '\r' || byte == '\t')
        {
            fputc('\\', destination);
            fputc(byte == '\n' ? 'n' : byte == '\r' ? 'r' : 't', destination);
        }
        else
        {
            if (byte == '\\' || byte == '"')
            {
                fputc('\\', destination);
            }
            fputc((unsigned char)byte, destination);
        }
    }
    fputs("\"\n", destination);
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_xml_join(int left, int right)
{
    return left < 0 ? right : table_operation(T_ANY, "as.add", left, right);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_xml_escape(int constructor, int value, int attribute)
{
    const int escaped = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = as.member_call %%v%d, \"%s\", %%v%d\n", escaped, constructor,
                attribute ? FIR_ABC_XML_ATTRIBUTE_OPERAND : FIR_ABC_XML_CONTENT_OPERAND, value);
    }
    return escaped;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_default_xml(int value)
{
    const int constructor = source_abc_class_value("XML");
    const int discarded = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = as.member_call %%v%d, \"%s\", %%v%d\n", discarded, constructor,
                FIR_ABC_XML_DEFAULT_OPERAND, value);
    }
}
