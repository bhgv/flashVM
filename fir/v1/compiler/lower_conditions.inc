/* Copyright (c) 2026 bhgv
 * EN: Stage short-circuit conditions and conditional values.
 * RU: Подготавливать короткие логические и условные выражения.
 */

/* EN: Reserve cells for existing locals before conditional lowering.
 * RU: Выделить ячейки существующих локальных переменных до выпуска ветвей. */
static void source_promote_locals(int include_uninitialized);


/* EN: Merge evaluated left and a lazy right of matching type in a private slot.
 * disjunction chooses the branch direction. AS3 Number uses truthiness only
 * for branching, while the result is the selected operand itself.
 * RU: Объединить вычисленный left и отложенный правый операнд общего типа в
 * закрытой ячейке. disjunction задаёт переход. Для AS3 Number истинность
 * определяет только ветвь, а результатом служит выбранный операнд. */
SourceLogic source_logic_begin(int left, int disjunction)
{
    SourceLogic logic;
    logic.cell = 0;
    logic.choice = ++logic_serial;
    logic.type = T_BOOL;
    if (failed)
    {
        return logic;
    }
    if (source_project_active())
    {
        logic.type = T_ANY;
    }
    else if (source_as3_profile() && table_values[left] == T_F64)
    {
        logic.type = T_F64;
    }
    if (logic.type == T_ANY ? !fir_abc_accepts(0, 0, table_values[left]) : table_values[left] != logic.type)
    {
        reject("logical operator requires bool operands");
    }
    if (blocks_used + 3 > FIR_BLOCKS)
    {
        reject("logical expression block limit exceeded");
    }
    if (!failed)
    {
        blocks_used += 3;
        if (source_as3_profile())
        {
            source_promote_locals(0);
        }
        const int numeric = logic.type == T_F64;
        const int boxed = logic.type == T_ANY;
        const int test = logic.type == T_BOOL ? left : source_table_truth(left).value;
        logic.cell = table_operation(boxed ? T_AS_SLOT : numeric ? T_F64_SLOT : T_BOOL_SLOT,
            boxed ? "as.local" : numeric ? "f64.local" : "bool.local", boxed ? left : -1, -1);
        if (failed)
        {
            return logic;
        }
        if (!boxed)
        {
            fprintf(destination, "    %s.store %%v%d, %%v%d\n", numeric ? "f64" : "bool", logic.cell, left);
        }
        fprintf(destination,
                "    if %%v%d, ^logic%d_%s, ^logic%d_%s\n"
                "^logic%d_skip:\n    jump ^logic%d_join\n^logic%d_rhs:\n",
                test,
                logic.choice,
                disjunction ? "skip" : "rhs",
                logic.choice,
                disjunction ? "rhs" : "skip",
                logic.choice,
                logic.choice,
                logic.choice);
        source_debug_event("logical-branch", left, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return logic;
}


/* EN/RU: See source_abc_flow.h. / См. source_abc_flow.h. */
SourceLogic source_coalesce_begin(int left)
{
    SourceLogic logic = {0};
    if (failed)
    {
        return logic;
    }
    if (!source_as3_profile() || !source_project_active() || !fir_abc_accepts(0, 0, table_values[left]))
    {
        reject("nullish coalescing requires an AS3 project value");
        return logic;
    }
    if (blocks_used + 4 > FIR_BLOCKS)
    {
        reject("nullish coalescing block limit exceeded");
        return logic;
    }
    blocks_used += 4;
    source_promote_locals(0);
    logic.choice = ++logic_serial;
    logic.type = T_ANY;
    logic.cell = table_operation(T_AS_SLOT, "as.local", left, -1);
    /* EN: Strict tests avoid truth conversion and guest equality hooks.
     * RU: Строгие сравнения без приведения к Boolean и обращений к коду гостя. */
    const int nil = table_operation(T_ANY, "abc.nullish \"null\"", -1, -1);
    const int is_null = table_operation(T_BOOL, "as.strict_eq", left, nil);
    if (!failed)
    {
        fprintf(destination, "    if %%v%d, ^logic%d_rhs, ^logic%d_undefined\n^logic%d_undefined:\n",
            is_null, logic.choice, logic.choice, logic.choice);
    }
    const int missing = table_operation(T_ANY, "abc.nullish \"undefined\"", -1, -1);
    const int is_missing = table_operation(T_BOOL, "as.strict_eq", left, missing);
    if (!failed)
    {
        fprintf(destination,
            "    if %%v%d, ^logic%d_rhs, ^logic%d_skip\n"
            "^logic%d_skip:\n    jump ^logic%d_join\n^logic%d_rhs:\n",
            is_missing, logic.choice, logic.choice, logic.choice, logic.choice, logic.choice);
        source_debug_event("nullish-branch", left, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return logic;
}


/* EN/RU: See source_abc_flow.h. / См. source_abc_flow.h. */
SourceTernary source_optional_begin(int receiver)
{
    if (!failed && (!source_project_active() || !fir_abc_accepts(0, 0, table_values[receiver])))
    {
        reject("optional access requires an AS3 project value");
    }
    if (failed)
    {
        SourceTernary empty = {0};
        return empty;
    }
    const int nil = table_operation(T_ANY, "abc.nullish \"null\"", -1, -1);
    const int test = table_operation(T_BOOL, "as.strict_eq", receiver, nil);
    SourceTernary branch = source_ternary_begin(test);
    source_ternary_else(&branch, nil);
    return branch;
}


/* EN: Merge an executed right operand of the same kind or the skipped left
 * using logic. Keep the operator's source mark and reject mismatched operands.
 * RU: Объединить правый операнд общего типа или сохранённый левый через logic.
 * Сохранить позицию оператора и отклонить несовпадающие типы операндов. */
int source_logic_end(SourceLogic logic, int right)
{
    if (failed)
    {
        return 0;
    }
    const int boxed = logic.type == T_ANY;
    if (boxed ? !fir_abc_accepts(0, 0, table_values[right]) : table_values[right] != logic.type)
    {
        reject(source_as3_profile() ? "scalar AS3 logical operands must share a type" :
                                      "logical operator requires bool operands");
        return 0;
    }
    const int numeric = logic.type == T_F64;
    fprintf(destination,
            "    %s.store %%v%d, %%v%d\n    jump ^logic%d_join\n^logic%d_join:\n",
            boxed ? "as" : numeric ? "f64" : "bool",
            logic.cell,
            right,
            logic.choice,
            logic.choice);
    source_debug_event("logical-store", right, "", debug_scopes[scope_depth], scope_depth, location);
    return table_operation(logic.type, boxed ? "as.load" : numeric ? "f64.load" : "bool.load", logic.cell, -1);
}


/* EN/RU: See lower.h. / См. lower.h. */
SourceTernary source_ternary_begin(int test)
{
    SourceTernary state;
    state.number_cell = -1;
    state.boolean_cell = -1;
    state.type = T_VOID;
    state.label = ++logic_serial;
    if (failed)
    {
        return state;
    }
    if (blocks_used + 3 > FIR_BLOCKS)
    {
        reject("ternary expression block limit exceeded");
        return state;
    }
    blocks_used += 3;
    SourceCondition condition = source_table_truth(test);
    source_promote_locals(0);
    if (source_project_active())
    {
        state.type = T_ANY;
        state.number_cell = table_operation(T_AS_SLOT, "as.local", test, -1);
    }
    else
    {
        state.number_cell = table_operation(T_F64_SLOT, "f64.local", -1, -1);
        state.boolean_cell = table_operation(T_BOOL_SLOT, "bool.local", -1, -1);
    }
    if (!failed)
    {
        fprintf(destination, "    if %%v%d, ^ternary%d_yes, ^ternary%d_no\n^ternary%d_yes:\n",
            condition.value, state.label, state.label, state.label);
        source_debug_event("conditional-expression", test, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return state;
}


/* EN: Store the matching scalar value in its selected slot and emit the join edge.
 * RU: Записать скаляр общего типа в выбранную ячейку и выпустить переход к слиянию. */
static void source_ternary_store(SourceTernary state, int value)
{
    if (state.type == T_ANY)
    {
        if (!fir_abc_accepts(0, 0, table_values[value]))
        {
            reject("AS3 conditional arm requires a value");
            return;
        }
        fprintf(destination, "    as.store %%v%d, %%v%d\n    jump ^ternary%d_join\n",
            state.number_cell, value, state.label);
        return;
    }
    if ((state.type != T_F64 && state.type != T_BOOL) || table_values[value] != state.type)
    {
        reject("scalar AS3 conditional arms must both be Number or both be Boolean");
        return;
    }
    const int numeric = state.type == T_F64;
    fprintf(destination, "    %s.store %%v%d, %%v%d\n    jump ^ternary%d_join\n",
        numeric ? "f64" : "bool", numeric ? state.number_cell : state.boolean_cell, value, state.label);
}


/* EN/RU: See lower.h. / См. lower.h. */
void source_ternary_else(SourceTernary *state, int value)
{
    if (!failed)
    {
        if (state->type != T_ANY)
        {
            state->type = table_values[value];
        }
        source_ternary_store(*state, value);
    }
    if (!failed)
    {
        fprintf(destination, "^ternary%d_no:\n", state->label);
    }
}


/* EN/RU: See lower.h. / См. lower.h. */
int source_ternary_end(SourceTernary state, int value)
{
    if (!failed)
    {
        source_ternary_store(state, value);
    }
    if (failed)
    {
        return 0;
    }
    fprintf(destination, "^ternary%d_join:\n", state.label);
    if (state.type == T_ANY)
    {
        return table_operation(T_ANY, "as.load", state.number_cell, -1);
    }
    const int numeric = state.type == T_F64;
    return table_operation(state.type, numeric ? "f64.load" : "bool.load",
                           numeric ? state.number_cell : state.boolean_cell, -1);
}


/* Negate a borrowed normalized bool without widening or reevaluating its producer.
 * value is an SSA identity; return a fresh bool identity. Invalid source kinds
 * make staged publication fail. No owner or native resource is acquired here. */
int source_table_not(int value)
{
    if (failed)
    {
        return 0;
    }
    if (source_as3_profile())
    {
        value = source_table_truth(value).value;
    }
    if (!failed && table_values[value] != T_BOOL)
    {
        reject("logical negation requires bool; use an explicit comparison");
        return 0;
    }
    return table_operation(T_BOOL, "bool.not", value, -1);
}


/* Materialize a source comparison with Inferno precedence and exact operand types.
 * left/right are evaluated SSA values, relation is a copied parser enum. Same-type
 * int operands compare directly; strings admit scalar ordering, bool equality only.
 * Inverted relations use normalized scalar negation, never extra owner reads
 * or duplicate expressions. */
int source_table_relation(int left, int right, SourceRelation relation)
{
    FirType kind;
    SourceCondition condition;
    int equality = relation == SOURCE_EQUAL || relation == SOURCE_NOT_EQUAL;
    if (failed)
    {
        return 0;
    }
    kind = table_values[left];
    if (kind == T_STRING && table_values[right] == T_STRING)
    {
        int swap = relation == SOURCE_GREATER || relation == SOURCE_LESS_EQUAL;
        int invert = relation == SOURCE_NOT_EQUAL || relation == SOURCE_LESS_EQUAL || relation == SOURCE_GREATER_EQUAL;
        int compared =
            table_operation(T_BOOL, equality ? "string.eq" : "string.lt", swap ? right : left, swap ? left : right);
        return invert ? source_table_not(compared) : compared;
    }
    if (kind != table_values[right] || (kind != T_I64 && kind != T_I32 && !(kind == T_BOOL && equality)))
    {
        reject("comparison requires same-type big/int operands or bool equality");
    }
    if (!failed && (kind == T_I32 || kind == T_BOOL))
    {
        int swap = relation == SOURCE_GREATER || relation == SOURCE_LESS_EQUAL;
        int invert = relation == SOURCE_NOT_EQUAL || relation == SOURCE_LESS_EQUAL || relation == SOURCE_GREATER_EQUAL;
        int compared = table_operation(T_BOOL,
                                       kind == T_BOOL ? "bool.eq"
                                       : equality     ? "i32.eq"
                                                      : "i32.lt.signed",
                                       swap ? right : left,
                                       swap ? left : right);
        return invert ? source_table_not(compared) : compared;
    }
    condition = source_compare(left, right, relation);
    if (failed)
    {
        return 0;
    }
    return condition.invert ? source_table_not(condition.value) : condition.value;
}


/* Use a borrowed normalized bool as a terminal condition, without reevaluation. */
SourceCondition source_table_truth(int value)
{
    SourceCondition condition;
    condition.value = failed ? 0 : value;
    condition.invert = 0;
    if (!failed && profile == FIR_AS3 && table_values[value] != T_BOOL)
    {
        condition.value = table_operation(T_BOOL, "as.to_boolean", value, -1);
    }
    else if (!failed && table_values[value] != T_BOOL)
    {
        reject("table condition requires a comparison or membership bool");
    }
    return condition;
}
