/* Copyright (c) 2026 bhgv
 * EN: Lower source declarations and scalar relations.
 * RU: Понижать объявления и скалярные сравнения.
 */

/* Reject a parsed source family that disagrees with the requested profile. */
void source_language(int limbo)
{
    if ((profile == FIR_LIMBO) != limbo)
    {
        reject("source does not match selected language");
    }
}


/* EN/RU: See lower.h. / См. lower.h. */
int source_as3_profile(void)
{
    return profile == FIR_AS3;
}


/* Unary minus is multiplication by -1: unlike 0-x this preserves AS -0. */
int source_negate(int value)
{
    int minus = serial++;
    if (serial > 1000)
    {
        reject("expression size limit exceeded");
    }
    if (!failed)
    {
        table_values[minus] = integer_mode ? T_I32 : T_F64;
        fprintf(destination,
                "    %%v%d: %s = const.%s -1\n",
                minus,
                integer_mode ? "i32" : "f64",
                integer_mode ? "i32" : "f64");
        source_debug_event("constant", minus, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return source_binary(value, minus, '*');
}


/* EN/RU: See lower.h. / См. lower.h. */
void source_declare(int name, int value, int constant, FirType annotation)
{
    if (profile == FIR_AS3 && scope_depth)
    {
        reject("declare scalar AS3 bindings before entering an if or while body");
        return;
    }
    if (constant && profile != 3)
    {
        reject("const declaration requires AS3 profile");
    }
    if (source_as3_profile())
    {
        if (!strcmp(names[name], "true") || !strcmp(names[name], "false"))
        {
            reject("cannot declare a Boolean literal");
        }
        if (annotation == T_BOOL)
        {
            value = source_table_truth(value).value;
        }
        else if (annotation == T_F64)
        {
            value = source_abc_number_value(value);
        }
    }
    if (source_task_capture_name(name))
    {
        name = local_declaration(name);
    }
    source_bind(name, value, 1);
    if (!failed && source_project_active() && !constant && (annotation == T_F64 || annotation == T_BOOL))
    {
        abc_local_types[name].kind = annotation;
        if (table_cells[name] < 0)
        {
            const int boolean = annotation == T_BOOL;
            table_cells[name] = table_operation(boolean ? T_BOOL_SLOT : T_F64_SLOT,
                boolean ? "bool.local" : "f64.local", -1, -1);
            if (!failed)
            {
                fprintf(destination, "    %s.store %%v%d, %%v%d\n", boolean ? "bool" : "f64",
                    table_cells[name], bindings[name]);
            }
        }
    }
    immutable[name] = constant;
}


/* Lower a captured local update. name/value are compiler IDs, op is zero for a
 * plain assignment, operation is the authored operator span. Keep read/write sites
 * at the saved target and arithmetic at its operator. No runtime RPC is issued. */
void source_assign_at(int name, int value, int op, SourceMark operation)
{
    SourceMark target = location;
    if (op)
    {
        int left = source_read(name);
        source_restore(operation);
        value = source_binary(left, value, op);
    }
    source_restore(target);
    source_bind(name, value, 0);
}


/* EN/RU: See lower.h. / См. lower.h. */
int source_numeric_increment(int name, int direction, SourceMark operation, int postfix)
{
    SourceMark target = location;
    int previous = source_read(name);
    int value;
    int one;
    source_restore(operation);
    if (!failed && source_project_active() && (table_bindings[name] == T_ANY || implicit_slot(name)))
    {
        previous = source_abc_number_value(previous);
    }
    one = table_operation(integer_mode ? T_I32 : T_F64, integer_mode ? "const.i32 1" : "const.f64 1", -1, -1);
    value = source_binary(previous, one, direction > 0 ? '+' : '-');
    source_restore(target);
    source_bind(name, value, 0);
    return postfix ? previous : value;
}


/* Preserve the existing unmarked AS caller contract; target location is borrowed. */
void source_assign(int name, int value, int op)
{
    source_assign_at(name, value, op, location);
}


/* Keep native Limbo comments from silently changing AS lexical coverage. */
void source_hash_comment(void)
{
    if (profile != FIR_LIMBO)
    {
        reject("# comments require Limbo profile");
    }
}


/* Enter one bounded lexical scope independently of parser recursion depth.
 * No arguments/ownership transfer. A sticky failure freezes scope state until
 * source_config resets it, so recovery cannot index an unadmitted scope. */
void source_enter_scope(void)
{
    if (failed)
    {
        return;
    }
    if (scope_depth >= 64)
    {
        reject("lexical scope nesting limit exceeded");
        return;
    }
    ++scope_depth;
    alias_floor[scope_depth] = alias_count;
    source_abc_namespace_enter(scope_depth);
    alias_scope = 2 + scope_depth;
    debug_scopes[scope_depth] = ++debug_scope_serial;
    source_debug_event("scope-enter", -1, "", debug_scopes[scope_depth], scope_depth, location);
}


/* Retire only current-scope names; outer writes remain current. No arguments
 * or owned streams. Freeze after failure, since recovery may close a scope whose
 * opener was rejected. The next source_config resets the bounded scope state. */
void source_leave_scope(void)
{
    int i;
    if (failed)
    {
        return;
    }
    if (scope_depth <= 0)
    {
        reject("cannot leave root lexical scope");
        return;
    }
    for (i = 0; i < name_count; ++i)
    {
        if (active[i] && binding_scope[i] == scope_depth)
        {
            active[i] = 0;
        }
    }
    source_debug_event("scope-leave", -1, "", debug_scopes[scope_depth], scope_depth, location);
    alias_count = alias_floor[scope_depth];
    source_abc_namespace_leave(scope_depth);
    --scope_depth;
    alias_scope = 2 + scope_depth;
}


/* Consume over-budget block openers without recursive descent or recovery loops. */
void source_scope_limit(void)
{
    reject("block/group/unary nesting limit exceeded");
}


/* Return a copied token span, independent of later scanner/token mutations. */
SourceMark source_mark(void)
{
    return location;
}


/* Attribute target-side errors to the identifier rather than the final RHS. */
void source_restore(SourceMark mark)
{
    location = mark;
    source_line = mark.line;
}


/* Release owned step streams/deferred origins after every translation, including
 * failure; retire the borrowed root output without closing the caller stream. */
static void release_body_streams(void)
{
    int context;
    for (context = 0; context < 64; context++)
    {
        if (for_contexts[context].step)
        {
            fclose(for_contexts[context].step);
            for_contexts[context].step = NULL;
        }
    }
    for_step_context = -1;
    source_cleanup_release();
    source_debug_defer_release();
}


/* EN: Release the active body and any method parked during parser recovery.
 * RU: Освободить текущее тело и возможный отложенный при ошибке метод. */
void source_release(void)
{
    release_body_streams();
    source_task_release();
    destination = NULL;
}


/* Lower one admitted Limbo relation to exact int/big or ordered real comparison.
 * Operands/relation are parser values. Return owns no storage; source errors remain sticky.
 * The current restored source mark identifies the comparison operator, not a later operand. */
SourceCondition source_compare(int left, int right, SourceRelation relation)
{
    SourceCondition condition;
    int swap = relation == SOURCE_GREATER || relation == SOURCE_LESS_EQUAL;
    int equality = relation == SOURCE_EQUAL || relation == SOURCE_NOT_EQUAL;
    const int real = result_real == 1 || profile == FIR_AS3;
    condition.value = serial++;
    condition.invert =
        relation == SOURCE_NOT_EQUAL || relation == SOURCE_LESS_EQUAL || relation == SOURCE_GREATER_EQUAL;
    if ((profile != FIR_LIMBO && profile != FIR_AS3) || serial > 1000)
    {
        reject("terminal comparisons require a bounded Limbo numeric profile");
    }
    if (result_real == 2 && !failed)
    {
        if (table_values[left] != T_I64 || table_values[right] != T_I64)
        {
            reject("terminal big comparison requires two big operands");
        }
        else
        {
            table_values[condition.value] = T_BOOL;
        }
    }
    if (real)
    {
        /* Inverting < for >= would accept unordered values. Keep <= explicit,
         * swap only already evaluated operands, and invert equality only for !=. */
        swap = relation == SOURCE_GREATER || relation == SOURCE_GREATER_EQUAL;
        condition.invert = relation == SOURCE_NOT_EQUAL;
    }
    if (!failed)
    {
        table_values[condition.value] = T_BOOL;
        fprintf(destination,
                "    %%v%d: bool = %s.%s %%v%d, %%v%d\n",
                condition.value,
                result_real == 2   ? "big"
                : real             ? "f64"
                                   : "i32",
                equality           ? "eq"
                : real             ? (relation == SOURCE_LESS_EQUAL || relation == SOURCE_GREATER_EQUAL ? "le" : "lt")
                                   : "lt.signed",
                swap ? right : left,
                swap ? left : right);
        source_debug_event("compare", condition.value, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return condition;
}


/* Compare typed intermediates in homogeneous numeric Limbo expressions.
 * left/right/relation are copied parser values. Return normalized bool SSA,
 * retaining relation origin and evaluating neither operand again. Bool accepts
 * equality only; numeric operands must retain the declared homogeneous kind. */
int source_numeric_relation(int left, int right, SourceRelation relation)
{
    int equality = relation == SOURCE_EQUAL || relation == SOURCE_NOT_EQUAL;
    if (failed)
    {
        return 0;
    }
    if ((profile != FIR_LIMBO && profile != FIR_AS3) || source_table_profile())
    {
        reject("numeric condition expressions require the Limbo int/real profile");
        return 0;
    }
    if (relation == SOURCE_STRICT_EQUAL || relation == SOURCE_STRICT_NOT_EQUAL)
    {
        int result;
        if (!source_project_active())
        {
            reject("strict equality requires an AS3 project");
            return 0;
        }
        result = table_operation(T_BOOL, "as.strict_eq", left, right);
        return relation == SOURCE_STRICT_NOT_EQUAL ? source_table_not(result) : result;
    }
    if (source_project_active() &&
        (table_values[left] == T_ANY || table_values[right] == T_ANY ||
            table_values[left] == T_STRING || table_values[right] == T_STRING))
    {
        const char *op = equality ? "as.eq" : relation == SOURCE_LESS ? "as.lt" :
            relation == SOURCE_GREATER ? "as.gt" : relation == SOURCE_LESS_EQUAL ? "as.le" : "as.ge";
        const int result = table_operation(T_BOOL, op, left, right);
        return relation == SOURCE_NOT_EQUAL ? source_table_not(result) : result;
    }
    if (table_values[left] == T_BOOL && table_values[right] == T_BOOL && equality)
    {
        int value = table_operation(T_BOOL, "bool.eq", left, right);
        return relation == SOURCE_NOT_EQUAL ? source_table_not(value) : value;
    }
    source_numeric_identity(left);
    source_numeric_identity(right);
    if (failed)
    {
        return 0;
    }
    return source_condition_value(source_compare(left, right, relation));
}


/* Materialize a copied terminal condition for lazy composition. The parser restores
 * the authored relation span before calling. Return a normalized scalar SSA identity;
 * inversion emits bool.not once. Sticky failures return zero without ownership. */
int source_condition_value(SourceCondition condition)
{
    if (failed)
    {
        return 0;
    }
    return condition.invert ? source_table_not(condition.value) : condition.value;
}
