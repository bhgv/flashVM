/* Copyright (c) 2026 bhgv
 * EN: Capture source tokens and lower lexical reads and writes.
 * RU: Сохранять токены и понижать чтение и запись привязок.
 */

/* Scanner bridge rejects complete oversized tokens before any spelling copy. */
void source_token(const char *text, int line, long offset, size_t length, int oversized)
{
    source_line = line;
    location.line = line;
    location.offset = offset;
    location.length = length;
    if (oversized)
    {
        reject("token exceeds 255 bytes");
        token[0] = 0;
    }
    else
    {
        strcpy(token, text);
    }
}


/* A source binding names its current SSA value; assignment never redefines SSA. */
int source_name(void)
{
    int i;
    if (profile == FIR_LIMBO && (!strcmp(token, "real") || !strcmp(token, "type")))
    {
        reject("Limbo type keyword is not a binding name");
        return 0;
    }
    if (profile == FIR_LIMBO)
    {
        unsigned int alias;
        for (alias = 0; alias < alias_count; alias++)
        {
            if (!strcmp(token, aliases[alias].name))
            {
                reject("source-profile local cannot shadow a type alias");
                return 0;
            }
        }
    }
    for (i = name_count - 1; i >= 0; --i)
    {
        if (active[i] && !strcmp(names[i], token))
        {
            return i;
        }
    }
    if (name_count == 256)
    {
        reject("variable limit exceeded");
        return 0;
    }
    strcpy(names[name_count], token);
    bindings[name_count] = -1;
    immutable[name_count] = 0;
    binding_scope[name_count] = scope_depth;
    active[name_count] = 1;
    return name_count++;
}


/* [GC:] Select a private retained cell for one copied source payload type.
 * Return T_VOID for scalar/unsupported inputs. No runtime object is read or
 * retained here; generated Dis MOVP instructions establish actual ownership. */
static FirType source_reference_cell(FirType type)
{
    switch (type)
    {
    case T_STRING:
        return T_STRING_CELL;
    case T_TABLE_BIG:
        return T_TABLE_CELL;
    case T_KEYS:
        return T_KEYS_CELL;
    case T_TABLE_KEY:
        return T_KEY_CELL;
    default:
        return T_VOID;
    }
}


#include "lower_implicit_slot.inc"


/* Resolve borrowed binding name to its current SSA value or promoted typed-cell
 * load. Return zero on a sticky initialization/resource error. This emits staged
 * FIR/debug records only; it never reads runtime variables or acquires owners.
 * An unreadable counted-for step operand records a deferred all-edge obligation;
 * the staged load is published only when every incoming body/continue path proves it. */
int source_read(int name)
{
    int value;
    source_task_access(name);
    if (bindings[name] < 0)
    {
        if (table_cells[name] < 0 && (source_class_instance_initializer() || implicit_slot(name)))
        {
            char member[FIR_TEXT];
            implicit_path(name, member);
            return source_abc_read(member);
        }
        if (for_step_context >= 0 && name < for_contexts[for_step_context].names && table_cells[name] >= 0)
        {
            SourceForContext *context = &for_contexts[for_step_context];
            if (!context->required[name])
            {
                context->origin[name] = location;
            }
            context->required[name] = 1;
        }
        else
        {
            reject("read before initialized declaration");
            return 0;
        }
    }
    value = bindings[name];
    if (!failed && table_cells[name] >= 0)
    {
        if (source_reference_cell(table_bindings[name]) != T_VOID)
        {
            value = table_operation(table_bindings[name], "ref.load", table_cells[name], -1);
        }
        else if (table_bindings[name] == T_F64)
        {
            value = table_operation(T_F64, "f64.load", table_cells[name], -1);
        }
        else if (table_bindings[name] == T_I32 && !source_table_profile())
        {
            value = table_operation(T_I32, "i32.load", table_cells[name], -1);
        }
        else if (table_bindings[name] == T_BOOL)
        {
            value = table_operation(T_BOOL, "bool.load", table_cells[name], -1);
        }
        else if (table_bindings[name] == T_ANY && source_project_active())
        {
            value = table_operation(T_ANY, "as.load", table_cells[name], -1);
        }
        else
        {
            value = table_operation(T_I64, "big.load", table_cells[name], -1);
            if (table_bindings[name] == T_I32)
            {
                value = source_table_convert(value, 2);
            }
        }
    }
    if (!failed)
    {
        source_debug_access(
            "read", value, names[name], debug_scopes[binding_scope[name]], binding_scope[name], name + 1, location);
    }
    return value;
}


/* EN/RU: See lower.h. / См. lower.h. */
int source_scalar_read(int name)
{
    if (source_as3_profile())
    {
        if (!strcmp(names[name], "true"))
        {
            return table_operation(T_BOOL, "const.bool true", -1, -1);
        }
        if (!strcmp(names[name], "false"))
        {
            return table_operation(T_BOOL, "const.bool false", -1, -1);
        }
    }
    if (!failed && source_project_active() &&
        (!strcmp(names[name], "null") || (bindings[name] < 0 && !strcmp(names[name], "undefined"))))
    {
        const int value = table_value(T_ANY);
        if (!failed)
        {
            fprintf(destination, "    %%v%d: any = abc.nullish \"%s\"\n", value, names[name]);
        }
        return value;
    }
    if (!failed && source_project_active() && source_abc_static_candidate(name))
    {
        FirAbcType type = {0};
        if (source_project_value_class(names[name], &type, location))
        {
            return source_abc_class_value(type.name);
        }
    }
    return source_read(name);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_local_value_named(const char *spelling)
{
    for (int i = name_count - 1; i >= 0; --i)
    {
        if (active[i] && !strcmp(names[i], spelling))
        {
            return bindings[i] >= 0 || table_cells[i] >= 0;
        }
    }
    return 0;
}


/* Allocate a local shadow after its initializer has resolved the outer binding.
 * name is a translation-local identity. Return the local identity, or the original
 * on a sticky resource error. Names and static types remain compiler-owned. */
static int local_shadow(int name, int forced)
{
    if (!forced && binding_scope[name] == scope_depth)
    {
        return name;
    }
    if (name_count == 256)
    {
        reject("variable limit exceeded");
        return name;
    }
    memcpy(names[name_count], names[name], sizeof(names[name_count]));
    name = name_count++;
    bindings[name] = -1;
    immutable[name] = 0;
    table_bindings[name] = T_VOID;
    table_cells[name] = -1;
    binding_scope[name] = scope_depth;
    active[name] = 1;
    return name;
}


/* EN: Return name itself or the shadow required by a Limbo declaration.
 * RU: Вернуть name или новый идентификатор для затеняющего объявления Limbo. */
static int local_declaration(int name)
{
    if (profile == FIR_LIMBO || source_task_capture_name(name))
    {
        return local_shadow(name, profile == FIR_AS3);
    }
    return name;
}


/* EN: Test whether a declared local type uses a boxed AS3 frame cell.
 * RU: Проверить, хранится ли объявленный тип в управляемой ячейке AS3. */
static int fir_abc_boxed_local(FirType type)
{
    return type == T_STRING || type == T_ANY || type == T_I32 || type == T_ABC_UINT || type == T_ABC_CLASS;
}


/* EN: Borrow the exact ABC QName of a supported typed local annotation.
 * RU: Заимствовать точное имя ABC поддерживаемого типа локальной переменной. */
static const char *source_abc_local_type(const FirAbcType *annotation)
{
    const FirType type = annotation->kind;
    return type == T_ABC_CLASS ? annotation->name :
        type == T_STRING ? "String" : type == T_I32 ? "int" : type == T_F64 ? "Number" :
        type == T_BOOL ? "Boolean" : "uint";
}


/* EN: Emit exact coercion for a boxed local's declared type. Borrow an SSA ID.
 * RU: Привести значение к объявленному типу управляемой переменной по индексу SSA. */
static int source_abc_local_value(int value, const FirAbcType *annotation)
{
    const FirType type = annotation->kind;
    if (failed || type == T_ANY || type == T_VOID || (type == T_STRING && table_values[value] == T_STRING))
    {
        return value;
    }
    const char *name = source_abc_local_type(annotation);
    const int converted = table_value(type == T_STRING ? T_STRING : T_ANY);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: %s = abc.coerce \"%s\", %%v%d\n", converted,
            type == T_STRING ? "string" : "any", name, value);
    }
    return converted;
}


/* EN/RU: See source_abc_call.h. / См. source_abc_call.h. */
int source_abc_integer_conversion(const int *arguments, unsigned count, FirType kind)
{
    if (count != 1)
    {
        const SourceMark at = source_mark();
        source_error(FIR_DIAG_SEMANTIC, 0, at.offset, at.length, kind == T_ABC_UINT ?
                     "uint conversion requires exactly one argument" : "int conversion requires exactly one argument");
        return 0;
    }
    const FirAbcType type = {kind, ""};
    return source_abc_local_value(arguments[0], &type);
}


/* EN: Attach a source name to a borrowed frame cell once its initialization is emitted.
 * RU: Привязать имя исходника к заимствованной ячейке после выпуска инициализатора. */
static void source_abc_debug_cell(int name)
{
    const char *spelling = names[name];
    if (!failed && strlen(spelling) + 2 < FIR_TEXT)
    {
        fprintf(destination, "    abc.debug_local \"%s\", %%v%d\n", spelling, table_cells[name]);
    }
}


/* EN: Initialize the boxed binding name from SSA value with its declared type.
 * already_typed indicates a value checked by ABC before this block.
 * RU: Инициализировать управляемую переменную name значением value и типом.
 * already_typed означает, что тип уже проверен при входе в блок ABC. */
static void source_abc_bind_box(int name, int value, int constant, const FirAbcType *type, int already_typed)
{
    if (failed)
    {
        return;
    }
    if (bindings[name] >= 0)
    {
        reject("duplicate declaration");
        return;
    }
    if (!already_typed)
    {
        value = source_abc_local_value(value, type);
    }
    bindings[name] = value;
    table_bindings[name] = T_ANY;
    abc_local_types[name] = *type;
    immutable[name] = constant;
    if (!constant || fir_source_debug_locals())
    {
        table_cells[name] = table_operation(T_AS_SLOT, "as.local", value, -1);
        source_abc_debug_cell(name);
    }
    if (!failed)
    {
        source_debug_access("declare", value, names[name], debug_scopes[binding_scope[name]],
            binding_scope[name], name + 1, location);
    }
}


/* EN: Declare a boxed local in the current lexical scope using the supplied binding and SSA value.
 * RU: Объявить управляемую переменную в текущей области видимости по имени и значению SSA. */
static void source_abc_declare_box(int name, int value, int constant, const FirAbcType *type, int already_typed)
{
    if (failed)
    {
        return;
    }
    if (for_step_context >= 0 || !strcmp(names[name], "true") || !strcmp(names[name], "false"))
    {
        reject("invalid boxed AS3 binding name or for step declaration");
        return;
    }
    source_abc_bind_box(local_declaration(name), value, constant, type, already_typed);
}


#include "lower_local_refs.inc"


/* Bind declarations in their lexical owner; initialization reads the outer binding.
 * Nondeclaration writes keep targeting the nearest active outer binding. */
void source_bind(int name, int value, int declaration)
{
    if (declaration && for_step_context >= 0)
    {
        reject("for step cannot declare bindings");
        return;
    }
    if (!declaration)
    {
        source_task_access(name);
        if (implicit_slot(name))
        {
            char member[FIR_TEXT];
            implicit_path(name, member);
            source_abc_write(member, value);
            return;
        }
    }

    const int boolean_local = source_as3_profile() &&
        (declaration ? table_values[value] == T_BOOL : table_bindings[name] == T_BOOL);
    if (boolean_local && table_values[value] != T_BOOL)
    {
        value = source_table_truth(value).value;
    }
    const int boxed_local = source_project_active() &&
        (declaration ? table_values[value] == T_ANY : table_bindings[name] == T_ANY);
    if (boxed_local && !fir_abc_accepts(0, 0, table_values[value]))
    {
        reject("AS3 local requires a value");
    }
    if (boxed_local && !declaration)
    {
        value = source_abc_local_value(value, &abc_local_types[name]);
    }
    if (!boolean_local && !boxed_local && !source_table_profile())
    {
        value = source_abc_number_value(value);
    }
    if (declaration)
    {
        name = local_declaration(name);
    }
    if (declaration && bindings[name] >= 0)
    {
        reject("duplicate declaration");
    }
    if (!declaration && immutable[name])
    {
        reject("assignment to const binding");
    }
    if (!declaration && bindings[name] < 0 && table_bindings[name] == T_VOID)
    {
        reject("assignment before declaration");
    }
    bindings[name] = value;
    if (!failed && !source_table_profile())
    {
        table_bindings[name] = boxed_local ? T_ANY : table_values[value];
        const int debug_scalar = declaration && source_project_active() && fir_source_debug_locals() &&
            (table_bindings[name] == T_BOOL || table_bindings[name] == T_F64);
        if (boxed_local && declaration)
        {
            table_cells[name] = table_operation(T_AS_SLOT, "as.local", value, -1);
            source_abc_debug_cell(name);
        }
        else if (debug_scalar)
        {
            table_cells[name] = boolean_local ? table_operation(T_BOOL_SLOT, "bool.local", -1, -1) :
                table_operation(T_F64_SLOT, "f64.local", -1, -1);
        }
        if (!failed && table_cells[name] >= 0 && !(boxed_local && declaration))
        {
            fprintf(destination,
                    "    %s.store %%v%d, %%v%d\n",
                    boxed_local ? "as" : table_bindings[name] == T_BOOL ? "bool" : table_bindings[name] == T_F64 ? "f64" : "i32",
                    table_cells[name],
                    value);
        }
        if (debug_scalar)
        {
            source_abc_debug_cell(name);
        }
    }
    if (!failed)
    {
        source_debug_access(declaration ? "declare" : "assign",
                            value,
                            names[name],
                            debug_scopes[binding_scope[name]],
                            binding_scope[name],
                            name + 1,
                            location);
    }
}


/* EN/RU: See lower.h. / См. lower.h. */
FirType source_annotation(void)
{
    if (profile == 1)
    {
        reject("AS1 does not support type annotations");
    }
    if (source_as3_profile() && !strcmp(token, "Boolean"))
    {
        return T_BOOL;
    }
    if (strcmp(token, "Number"))
    {
        reject("only Number annotations are supported");
    }
    return T_F64;
}


/* Emit the tutorial observable only while the translation remains valid. */
void source_trace(int value)
{
    if (!failed)
    {
        fprintf(destination, "    trace %%v%d\n", value);
        source_debug_event("trace", value, "", debug_scopes[scope_depth], scope_depth, location);
    }
}
