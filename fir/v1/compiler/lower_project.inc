/* Copyright (c) 2026 bhgv
 * EN: Adapt private scalar cells and ordered arguments to the ABC project IR.
 * RU: Связать скалярные ячейки и упорядоченные аргументы с FIR для ABC.
 */
#include "fir_abc_display.h"
#include "fir_abc_names.h"
#include "fir_string_literal.h"


static unsigned method_namespace_extent; /* Open namespace count outside the active method. */


/* EN/RU: See source_project.h. / См. source_project.h. */
FILE *source_abc_body_begin(FILE *body)
{
    FILE *entry = destination;
    method_namespace_extent = source_abc_namespace_extent();
    source_config(body, FIR_AS3);
    fputs("FIR 1.0\nmodule @project\nsource_language as3\nsource_semantics abc_project\n"
          "func @main() -> void {\n^entry:\n", body);
    fir_source_body_marks(body);
    return entry;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_body_end(FILE *entry, FirType result)
{
    if (result == T_ANY && !path_closed)
    {
        source_abc_return(-1);
    }
    else if (result != T_VOID && !path_closed)
    {
        reject("method may finish without returning its declared value");
    }
    terminal = path_closed;
    if (entry)
    {
        source_finish();
        if (fflush(destination) || ferror(destination))
        {
            reject("AS3 method staging failed");
        }
        source_abc_namespace_restore(method_namespace_extent);
        source_config(entry, FIR_AS3);
        fir_source_body_marks(entry);
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_method_result(const FirAbcType *type)
{
    FirAbcClassMember *method = source_class_method();
    if (method)
    {
        method->type = *type;
    }
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_return(int value)
{
    const FirType result = source_project_result_kind();
    const int returns_value = result != T_VOID;
    if (result == T_ANY && value < 0)
    {
        value = table_operation(T_ANY, "abc.nullish \"undefined\"", -1, -1);
    }
    if (returns_value != (value >= 0))
    {
        reject(returns_value ? "AS3 method requires a return value" : "void method cannot return a value");
        return;
    }
    if (!failed)
    {
        fputs("    return", destination);
        if (returns_value)
        {
            fprintf(destination, " %%v%d", value);
            source_debug_event(loop_depth ? "loop-return" : "return", value, "",
                debug_scopes[scope_depth], scope_depth, location);
        }
        fputc('\n', destination);
    }
    path_closed = 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_throw(int value)
{
    if (!failed)
    {
        fprintf(destination, "    abc.throw %%v%d\n", value);
    }
    path_closed = 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_void_end(void)
{
    terminal = path_closed;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_type_operation(int value, const FirAbcType *type, int test)
{
    const char *name = NULL;
    switch (type->kind)
    {
    case T_ABC_CLASS:
        name = type->name;
        break;
    case T_STRING:
        name = "String";
        break;
    case T_BOOL:
        name = test ? "Boolean" : NULL;
        break;
    case T_F64:
        name = test ? "Number" : NULL;
        break;
    case T_I32:
        name = test ? "int" : NULL;
        break;
    case T_ABC_UINT:
        name = test ? "uint" : NULL;
        break;
    default:
        break;
    }
    if (!name)
    {
        reject(test ? "AS3 is requires a declared type" : "AS3 as requires a declared reference type");
        return 0;
    }
    const int result = table_value(test ? T_BOOL : T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: %s = abc.%s ", result, test ? "bool" : "any", test ? "is_type" : "as_type");
        fir_quote(destination, name);
        fprintf(destination, ", %%v%d\n", value);
    }
    return result;
}


#include "lower_project_parameters.inc"


/* EN: Verify ordered operands before building the internal argument chain.
 * Borrow arguments and return its SSA head, or -1 for an empty list.
 * RU: Проверить аргументы до построения цепочки. Заимствовать вектор
 * и вернуть её первый индекс SSA либо -1 для пустого списка. */
static int source_abc_chain(const int *arguments, unsigned count, unsigned flags)
{
    int operands[FIR_AS_ARGUMENTS];
    for (unsigned i = 0; i < count && !failed; ++i)
    {
        const int argument = arguments[i];
        operands[i] = argument;
        if (!fir_abc_accepts(flags, i, table_values[argument]))
        {
            if (table_values[argument] == T_ANY && fir_abc_accepts(flags, i, T_F64))
            {
                operands[i] = source_abc_number_value(argument);
            }
            else if (table_values[argument] == T_ANY && fir_abc_accepts(flags, i, T_STRING))
            {
                operands[i] = source_abc_local_value(argument, &(const FirAbcType){T_STRING, ""});
            }
            else if (table_values[argument] == T_ANY && fir_abc_accepts(flags, i, T_BOOL))
            {
                operands[i] = source_table_truth(argument).value;
            }
            else
            {
                reject("argument type does not match the AS3 signature");
            }
        }
    }
    int chain = -1;
    while (count && !failed)
    {
        const int argument = operands[--count];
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


/* EN: Spell one admitted managed scalar type for staged FIR.
 * RU: Записать имя поддерживаемого скалярного типа для FIR. */
static const char *source_abc_type_spelling(FirType type)
{
    switch (type)
    {
    case T_F64:
        return "f64";
    case T_BOOL:
        return "bool";
    case T_STRING:
        return "string";
    default:
        return "any";
    }
}


/* EN: Emit a typed call with borrowed target and evaluated operands.
 * RU: Выпустить типизированный вызов по имени цели и готовым операндам. */
static int source_abc_emit_call(const char *operation, const char *target,
    const int *arguments, unsigned count, int discard)
{
    if (!target || failed)
    {
        return 0;
    }
    const int chain = source_abc_chain(arguments, count, 0);
    const int value = discard ? -1 : table_value(T_ANY);
    if (!failed)
    {
        fputs("    ", destination);
        if (!discard)
        {
            fprintf(destination, "%%v%d: any = ", value);
        }
        fprintf(destination, "%s ", operation);
        fir_quote(destination, target);
        if (chain >= 0)
        {
            fprintf(destination, ", %%v%d", chain);
        }
        fputc('\n', destination);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_call(int name, const int *arguments, unsigned count, int discard)
{
    return source_abc_emit_call(discard ? "abc.call_void" : "abc.call",
        source_abc_target(name), arguments, count, discard);
}


/* EN: Check an authored spelling before deferring signature resolution to the linker.
 * RU: Проверить имя члена до разрешения его сигнатуры компоновщиком. */
static int source_abc_authored(const char *name)
{
    const FirAbcClassMember *method = source_class_method();
    if (method && method->static_member)
    {
        reject("this requires an AS3 instance method");
        return 0;
    }
    if (!source_class_active() ||
        (!fir_abc_member_reference(name) && *name != FIR_ABC_OPEN_REFERENCE) ||
        (*name != FIR_ABC_OPEN_REFERENCE && fir_abc_source_member(name, source_project_document())))
    {
        reject("expected an authored AS3 document method");
        return 0;
    }
    return 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_method(const char *name, const int *arguments, unsigned count)
{
    const FirAbcDisplayBase base = source_project_document();
    const FirAbcMember *native = fir_abc_source_member(name, base);
    if (fir_abc_array_result(native) && fir_abc_allows(native, base, FIR_ABC_INVOKE))
    {
        const FirAbcClassMember *method = source_class_method();
        if ((method && method->static_member) || !fir_abc_arity(native, count))
        {
            reject("invalid receiver or argument count for inherited Array method");
            return 0;
        }
        return source_abc_emit_call("abc.method", native->name, arguments, count, 0);
    }
    return source_abc_authored(name) ? source_abc_emit_call("abc.method", name, arguments, count, 0) : 0;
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
        fprintf(destination, "    %%v%d: any = abc.bound ", value);
        fir_quote(destination, name);
        fputc('\n', destination);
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
    const FirAbcClassMember *method = source_class_method();
    if (method && method->static_member)
    {
        reject("this requires an AS3 instance method");
        return NULL;
    }
    const FirAbcMember *member = fir_abc_source_member(path, source_project_document());
    if (!member && source_class_active() && fir_abc_member_reference(path))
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
    const FirType type = member ? member->result : T_ANY;
    if (!fir_abc_parameter_type(type))
    {
        reject("scalar expression requires an AS3 value property");
    }
    const int value = table_value(type);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: %s = abc.get ", value, source_abc_type_spelling(type));
        fir_quote(destination, member && *path != FIR_ABC_OPEN_REFERENCE ? member->name : path);
        fputc('\n', destination);
    }
    return value;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_write(const char *path, int value)
{
    const FirAbcMember *member = source_abc_member(path, FIR_ABC_WRITE);
    if (failed)
    {
        return;
    }
    if (member && member->result == T_F64)
    {
        value = source_abc_number_value(value);
    }
    if (member && (member->flags & FIR_ABC_BUTTON_STATE))
    {
        if (table_values[value] != T_ANY)
        {
            reject("assignment requires a button state object");
        }
    }
    else if (!failed && member && member->result == T_BOOL)
    {
        if (table_values[value] == T_ANY)
        {
            value = source_table_truth(value).value;
        }
        if (table_values[value] != T_BOOL)
        {
            reject("assignment requires a Boolean value");
        }
    }
    else if (!failed && member && member->result == T_STRING)
    {
        if (table_values[value] == T_ANY)
        {
            value = source_abc_local_value(value, &(const FirAbcType){T_STRING, ""});
        }
        if (table_values[value] != T_STRING)
        {
            reject("assignment requires a String value");
        }
    }
    else if (!member && !fir_abc_accepts(0, 0, table_values[value]))
    {
        reject("authored property assignment requires an AS3 value");
    }
    if (!failed)
    {
        fputs("    abc.set ", destination);
        fir_quote(destination, member && *path != FIR_ABC_OPEN_REFERENCE ? member->name : path);
        fprintf(destination, ", %%v%d\n", value);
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
        fir_quote(destination, member && *path != FIR_ABC_OPEN_REFERENCE ? member->name : path);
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
#include "lower_static.inc"
