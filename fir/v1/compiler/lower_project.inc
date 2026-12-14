/* Copyright (c) 2026 bhgv
 * EN: Adapt private scalar cells and ordered arguments to the ABC project IR.
 * RU: Связать скалярные ячейки и упорядоченные аргументы с FIR для ABC.
 */
#include "fir_abc_display.h"
#include "fir_abc_names.h"


/* EN/RU: See source_project.h. / См. source_project.h. */
FILE *source_abc_body_begin(FILE *body)
{
    FILE *entry = destination;
    source_config(body, FIR_AS3);
    fputs("FIR 1.0\nmodule @project\nsource_language as3\nsource_semantics abc_project\n"
          "func @main() -> void {\n^entry:\n", body);
    fir_source_body_marks(body);
    return entry;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_body_end(FILE *entry, FirType result)
{
    if (result == T_F64)
    {
        source_flow_finish();
    }
    else
    {
        terminal = path_closed;
    }
    if (entry)
    {
        source_finish();
        if (fflush(destination) || ferror(destination))
        {
            reject("AS3 method staging failed");
        }
        source_config(entry, FIR_AS3);
        fir_source_body_marks(entry);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_slot_default(FirAbcClassMember *slot, int negative)
{
    if (slot)
    {
        slot->has_default = 1;
        slot->default_number = source_real_literal(token, negative);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_method_result(void)
{
    FirAbcClassMember *method = source_class_method();
    if (method && !strcmp(token, "Number"))
    {
        method->type = T_F64;
    }
    else if (strcmp(token, "void"))
    {
        reject("AS3 document methods return Number or void");
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_return(int value)
{
    const int numeric = source_project_function();
    if (numeric != (value >= 0))
    {
        reject(numeric ? "Number method requires a return value" : "void method cannot return a value");
        return;
    }
    if (numeric)
    {
        source_flow_return(value);
        return;
    }
    if (!failed)
    {
        fputs("    return\n", destination);
    }
    path_closed = 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_parameter(int name, FirType type)
{
    const unsigned slot = source_project_parameter(type, location);
    if (!slot || failed || source_class_interface_parameter(name, slot, location))
    {
        return;
    }
    const int value = table_value(type);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: %s = abc.param %u\n", value, type == T_ANY ? "any" : "f64", slot);
        source_declare(name, value, 0, type);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_parameter_default(int present, int negative, SourceMark at)
{
    if (!failed)
    {
        source_project_default(present, present ? source_real_literal(token, negative) : 0, at);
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


/* EN: Emit an ordered Number call with borrowed IR opcode and target spellings.
 * RU: Выпустить вызов Number с заимствованными именами операции и цели. */
static int source_abc_numeric_call(const char *operation, const char *target,
    const int *arguments, unsigned count)
{
    if (!target || failed)
    {
        return 0;
    }
    const int chain = source_abc_chain(arguments, count, 0);
    const int value = table_value(T_F64);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: f64 = %s \"%s\"", value, operation, target);
        if (chain >= 0)
        {
            fprintf(destination, ", %%v%d", chain);
        }
        fputc('\n', destination);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_call(int name, const int *arguments, unsigned count)
{
    return source_abc_numeric_call("abc.call", source_abc_target(name), arguments, count);
}


/* EN: Check an authored spelling before deferring signature resolution to the linker.
 * RU: Проверить имя члена до разрешения его сигнатуры компоновщиком. */
static int source_abc_authored(const char *name)
{
    if (!source_class_active() || !fir_abc_member_name(name) || fir_abc_source_member(name, source_project_document()))
    {
        reject("expected an authored AS3 document method");
        return 0;
    }
    return 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_method(const char *name, const int *arguments, unsigned count)
{
    return source_abc_authored(name) ? source_abc_numeric_call("abc.method", name, arguments, count) : 0;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_bound(const char *name)
{
    if (!source_abc_authored(name))
    {
        return 0;
    }
    const int value = table_value(T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: any = abc.bound \"%s\"\n", value, name);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
unsigned source_abc_argument_flags(const char *path)
{
    const FirAbcMember *member = fir_abc_member(path);
    return member ? member->flags : 0;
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
    const FirAbcMember *member = fir_abc_source_member(path, source_project_document());
    if (!member && source_class_active() && fir_abc_member_name(path))
    {
        return NULL;
    }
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
    const FirType type = member ? member->result : T_F64;
    const char *spelling = "f64";
    if (type == T_BOOL)
    {
        spelling = "bool";
    }
    else if (type == T_STRING)
    {
        spelling = "string";
    }
    else if (member && (member->flags & FIR_ABC_BUTTON_STATE))
    {
        spelling = "any";
    }
    else if (type != T_F64)
    {
        reject("scalar expression requires a Number, Boolean or String property");
    }
    const int value = table_value(type);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: %s = abc.get \"%s\"\n", value, spelling, member ? member->name : path);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_write(const char *path, int value)
{
    const FirAbcMember *member = source_abc_member(path, FIR_ABC_WRITE);
    if (!failed && member && (member->flags & FIR_ABC_BUTTON_STATE))
    {
        if (table_values[value] != T_ANY)
        {
            reject("assignment requires a button state object");
        }
    }
    else if (!failed && member && member->result == T_BOOL)
    {
        if (table_values[value] != T_BOOL)
        {
            reject("assignment requires a Boolean value");
        }
    }
    else if (!failed && member && member->result == T_STRING)
    {
        if (table_values[value] != T_STRING)
        {
            reject("assignment requires a String value");
        }
    }
    else
    {
        source_numeric_identity(value);
    }
    if (!failed)
    {
        fprintf(destination, "    abc.set \"%s\", %%v%d\n", member ? member->name : path, value);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_receiver(const char *path)
{
    const FirAbcMember *member = source_abc_member(path, FIR_ABC_INVOKE);
    if (failed || !member || !(member->flags & FIR_ABC_GRAPHICS))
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
    if (member && !fir_abc_arity(member, count))
    {
        reject("wrong argument count for AS3 document method");
        return;
    }
    const int chain = source_abc_chain(arguments, count, member ? member->flags : 0);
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


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_super(const int *arguments, unsigned count)
{
    if (!count || failed)
    {
        return;
    }
    const int chain = source_abc_chain(arguments, count, 0);
    if (!failed)
    {
        fprintf(destination, "    abc.invoke \"%s\", %%v%d\n", FIR_ABC_SUPER_OPERAND, chain);
    }
}

#include "fir_abc_e4x.h"
#include "lower_xml_expression.inc"
