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
FirType source_abc_binding_type(void)
{
    return source_project_active() && !strcmp(token, "String") ? T_STRING : source_annotation();
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_binding(int name, int value, int constant, FirType annotation)
{
    const FirType type = table_values[value];
    if (annotation == T_STRING && (!constant || type != T_STRING))
    {
        reject("AS3 String annotation requires a const with a String initializer");
        return;
    }
    if (!source_project_active() || !constant || (annotation != T_VOID && annotation != T_STRING) ||
        (type != T_ANY && type != T_STRING))
    {
        source_declare(name, value, constant, annotation);
        return;
    }
    if (failed || scope_depth || bindings[name] >= 0)
    {
        reject("AS3 object or string const requires a new binding in the outer scope");
        return;
    }
    bindings[name] = value;
    table_bindings[name] = type;
    immutable[name] = 1;
    source_debug_access("declare", value, names[name], debug_scopes[binding_scope[name]],
                        binding_scope[name], name + 1, location);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_computed_write(int receiver, int key, int value)
{
    if (open_xml_count || open_scoped_count)
    {
        int arguments[FIR_AS_ARGUMENTS] = {key, value};
        const unsigned count = source_abc_open_xml(arguments, 2);
        source_abc_public_call(receiver, FIR_ABC_XML_PUT_OPERAND, arguments, count);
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
    const int constructor = source_abc_constructor("XML");
    const int discarded = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = as.member_call %%v%d, \"%s\", %%v%d\n", discarded, constructor,
                FIR_ABC_XML_DEFAULT_OPERAND, value);
    }
}
