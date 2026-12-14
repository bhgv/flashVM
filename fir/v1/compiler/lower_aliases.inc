/* Copyright (c) 2026 bhgv
 * EN: Resolve declared Limbo aliases and checked casts.
 * RU: Разрешать псевдонимы Limbo и проверяемые приведения.
 */

/* Require implement and module declarations to use the same spelling. */
void source_module(int first)
{
    if (first)
    {
        strcpy(module_name, token);
    }
    else if (strcmp(token, module_name))
    {
        reject("module name mismatch");
    }
}


/* Save a header before its RHS captures another scanner token; owner-only. */
void source_alias_header(void)
{
    strcpy(alias_header, token);
    alias_target[0] = 0;
    alias_origin = location;
}


/* Require a real module header even when the alias-prefix repetition is empty. */
void source_alias_module(int found)
{
    if (!found)
    {
        reject("source module declaration required");
    }
}


/* Select the file/module prefix; source_alias_body later establishes lexical scopes. */
void source_alias_scope(int module)
{
    alias_header[0] = 0;
    alias_scope = module != 0;
}


/* Find a borrowed name in the active lexical prefix; return -1 on a miss.
 * Search declaration identities only. No allocation, source scanning or mutation. */
static int source_alias_find(const char *name, int scope)
{
    unsigned int index = alias_count;
    while (index)
    {
        index--;
        if (aliases[index].scope <= scope && !strcmp(aliases[index].name, name))
        {
            return (int)index;
        }
    }
    return -1;
}


/* Resolve index through declaration-scoped edges without recursive C frames.
 * Return canonical type or T_VOID with a sticky diagnostic at the failing RHS.
 * Cache only successful paths; fixed work holds at most the bounded catalog size. */
static FirType source_alias_resolve(int index)
{
    unsigned int path[SOURCE_ALIAS_MAX]; /* Borrowed catalog identities on this path. */
    unsigned int count = 0;
    unsigned int prior;
    FirType type;
    while (aliases[index].type == T_VOID)
    {
        source_restore(aliases[index].origin);
        for (prior = 0; prior < count; prior++)
        {
            if (path[prior] == (unsigned int)index)
            {
                reject("cyclic source type alias");
                return T_VOID;
            }
        }
        if (count == SOURCE_ALIAS_MAX)
        {
            reject("source type alias resolution limit");
            return T_VOID;
        }
        path[count++] = (unsigned int)index;
        index = source_alias_find(aliases[index].target, aliases[index].scope);
        if (index < 0)
        {
            reject("unknown source type alias target");
            return T_VOID;
        }
    }
    type = aliases[index].type;
    while (count)
    {
        aliases[path[--count]].type = type;
    }
    return type;
}


/* Capture a named RHS edge before later scanner tokens replace it. Return T_VOID
 * as an unresolved marker, not an error. The complete prefix is validated later. */
FirType source_alias_target(void)
{
    strcpy(alias_target, token);
    alias_target_origin = location;
    return T_VOID;
}


/* Validate every declaration before body emission, including unused aliases.
 * Restore the caller's mark on success; failing RHS locations remain authoritative. */
void source_alias_validate(void)
{
    unsigned int index;
    SourceMark mark = location;
    for (index = 0; index < alias_count && !failed; index++)
    {
        source_alias_resolve((int)index);
    }
    if (!failed)
    {
        source_restore(mark);
    }
}


/* Query a copied scanner identifier for cast disambiguation. name is borrowed;
 * return boolean without consuming input, emitting IR or reporting a diagnostic. */
int source_alias_named(const char *name)
{
    return profile == FIR_LIMBO && source_alias_find(name, alias_scope) >= 0;
}


/* Resolve the current consumed type token; report a miss at that use site.
 * Successful queries preserve that authored token mark for lowering/debug records. */
FirType source_alias_type(void)
{
    SourceMark mark = location;
    FirType type;
    int index = source_alias_find(token, alias_scope);
    if (profile != FIR_LIMBO || index < 0)
    {
        reject("unknown source type alias");
        return T_VOID;
    }
    type = source_alias_resolve(index);
    if (!failed)
    {
        source_restore(mark);
    }
    return type;
}


/* Publish a canonical alias only after RHS success; duplicate/limit errors keep old bindings. */
void source_alias_declare(FirType type)
{
    unsigned int index;
    source_restore(alias_origin);
    if (failed)
    {
        alias_header[0] = 0;
        return;
    }
    if (!alias_scope && !strcmp(alias_header, module_name))
    {
        reject("file type alias conflicts with implementing module");
        alias_header[0] = 0;
        return;
    }
    for (index = 0; index < alias_count; index++)
    {
        if (aliases[index].scope == alias_scope && !strcmp(aliases[index].name, alias_header))
        {
            reject("duplicate source type alias");
            alias_header[0] = 0;
            return;
        }
    }
    if (alias_total == SOURCE_ALIAS_MAX)
    {
        reject("source type alias limit");
        alias_header[0] = 0;
        return;
    }
    strcpy(aliases[alias_count].name, alias_header);
    aliases[alias_count].type = type;
    strcpy(aliases[alias_count].target, alias_target);
    aliases[alias_count].origin = alias_target[0] ? alias_target_origin : alias_origin;
    aliases[alias_count++].scope = alias_scope;
    alias_total++;
    alias_header[0] = 0;
}


/* Enter the function's type environment after matching both result annotations.
 * No parameters or result. Keep prefix aliases alive; body declarations are sequential. */
void source_alias_body(void)
{
    alias_scope = 2;
    alias_floor[0] = alias_count;
}


/* Intern a pending statement head only after grammar distinguishes value from type.
 * Return the existing value-name ID; preserve the parser's current token and mark.
 * All names remain compiler-owned and sticky errors prevent staged publication. */
int source_alias_value_name(void)
{
    char current[256];
    SourceMark mark = location;
    int name;
    strcpy(current, token);
    strcpy(token, alias_header);
    source_restore(alias_origin);
    name = source_name();
    alias_header[0] = 0;
    strcpy(token, current);
    source_restore(mark);
    return name;
}


/* Declare a body-local alias at the current header. type is the parsed target;
 * allowed excludes for-header clauses. Resolve immediately so no local forward edge
 * escapes its lexical lifetime. Reject reserved spellings and same-scope values.
 * Return nothing; failure retains the exact header/RHS diagnostic and staged output. */
void source_alias_local(FirType type, int allowed)
{
    unsigned int before = alias_count;
    int name;
    source_restore(alias_origin);
    if (!allowed || alias_scope < 2)
    {
        reject("local type alias requires a body statement, not a for clause");
        return;
    }
    if (!strcmp(alias_header, "real") || !strcmp(alias_header, "type") || !strcmp(alias_header, "value"))
    {
        reject("source-profile type alias requires an ordinary identifier");
        return;
    }
    for (name = 0; name < name_count; name++)
    {
        if (active[name] && binding_scope[name] == scope_depth && !strcmp(names[name], alias_header))
        {
            reject("local type alias conflicts with a value in this scope");
            return;
        }
    }
    source_alias_declare(type);
    if (!failed && alias_count > before)
    {
        source_alias_resolve((int)before);
        if (!failed)
        {
            source_restore(alias_origin);
        }
    }
}


/* Resolve and map only executable tutorial result types; no new backend semantics. */
void source_result_alias(int declaration)
{
    FirType type = source_alias_type();
    if (type == T_I32 || type == T_F64 || type == T_I64)
    {
        source_result_type(type == T_I32 ? 0 : type == T_F64 ? 1 : 2, declaration);
    }
    else if (!failed)
    {
        reject("source result alias requires int, real or big");
    }
}


/* Preserve homogeneous local typing after alias canonicalization. */
void source_binding_alias(void)
{
    FirType type = source_alias_type();
    if (type == T_I32 || type == T_F64)
    {
        source_binding_type(type == T_F64);
    }
    else if (!failed)
    {
        reject("numeric local alias requires int or real");
    }
}


/* Admit only already implemented table-profile annotation kinds. */
FirType source_table_alias(void)
{
    FirType type = source_alias_type();
    if (type != T_I32 && type != T_I64 && type != T_STRING && type != T_TABLE_BIG && !failed)
    {
        reject("unsupported table-profile type alias");
        return T_VOID;
    }
    return type;
}


/* Lower a cast whose target was resolved before its operand. value is an SSA ID,
 * target is canonical and copied by the parser. Return an SSA ID or sticky error.
 * Numeric profiles admit identity casts only; table profiles reuse checked existing
 * int/big/string conversions. No object cloning, runtime RPC or new FIR operation. */
int source_alias_cast(int value, FirType target)
{
    if (source_table_profile())
    {
        if (target == T_I32 || target == T_I64 || target == T_STRING)
        {
            return source_table_convert(value, target == T_I32 ? 2 : target == T_STRING ? 1 : 0);
        }
        reject("source alias cast requires int, big or string in table profile");
    }
    else if (target != (integer_mode ? T_I32 : T_F64) || (!failed && table_values[value] != target))
    {
        reject("numeric alias cast must match homogeneous result profile");
    }
    return value;
}
