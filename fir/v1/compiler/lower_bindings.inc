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


/* Resolve borrowed binding name to its current SSA value or promoted typed-cell
 * load. Return zero on a sticky initialization/resource error. This emits staged
 * FIR/debug records only; it never reads runtime variables or acquires owners.
 * An unreadable counted-for step operand records a deferred all-edge obligation;
 * the staged load is published only when every incoming body/continue path proves it. */
int source_read(int name)
{
    int value;
    if (bindings[name] < 0)
    {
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
    return source_read(name);
}


/* Allocate a local shadow after its initializer has resolved the outer binding.
 * name is a translation-local identity. Return the local identity, or the original
 * on a sticky resource error. Names and static types remain compiler-owned. */
static int local_declaration(int name)
{
    if (profile == FIR_LIMBO && binding_scope[name] < scope_depth)
    {
        if (name_count == 256)
        {
            reject("variable limit exceeded");
            return name;
        }
        memmove(names[name_count], names[name], sizeof(names[name_count]));
        name = name_count++;
        bindings[name] = -1;
        immutable[name] = 0;
        table_bindings[name] = T_VOID;
        table_cells[name] = -1;
        binding_scope[name] = scope_depth;
        active[name] = 1;
    }
    return name;
}


/* Bind declarations in their lexical owner; initialization reads the outer binding.
 * Nondeclaration writes keep targeting the nearest active outer binding. */
void source_bind(int name, int value, int declaration)
{
    if (declaration && for_step_context >= 0)
    {
        reject("for step cannot declare bindings");
        return;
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
        if (boxed_local && declaration)
        {
            table_cells[name] = table_operation(T_AS_SLOT, "as.local", value, -1);
        }
        if (!failed && table_cells[name] >= 0 && !(boxed_local && declaration))
        {
            fprintf(destination,
                    "    %s.store %%v%d, %%v%d\n",
                    boxed_local ? "as" : table_bindings[name] == T_BOOL ? "bool" : table_bindings[name] == T_F64 ? "f64" : "i32",
                    table_cells[name],
                    value);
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
