/* Copyright (c) 2026 bhgv
 * EN: Lower table bindings and reserve dominating local cells.
 * RU: Понижать привязки таблиц и выделять доминирующие ячейки.
 */

/* Declare/infer or assign a typed local, preserving uninitialized-declaration rejection on reads.
 * type is zero for inferred declarations/assignments; value -1 means a typed declaration only. */
void source_table_bind(int name, int value, int type, int declaration)
{
    FirType actual = value >= 0 ? table_values[value] : (FirType)type;
    if (declaration && for_step_context >= 0)
    {
        reject("for step cannot declare bindings");
        return;
    }
    if (declaration)
    {
        name = local_declaration(name);
    }
    if (declaration && table_bindings[name])
    {
        reject("duplicate table-profile declaration");
    }
    if (!declaration && !table_bindings[name])
    {
        reject("table-profile assignment before declaration");
    }
    if ((type && actual != (FirType)type) || (!declaration && table_bindings[name] != actual))
    {
        reject("table-profile binding type mismatch");
    }
    if (!failed)
    {
        table_bindings[name] = actual;
        if (declaration && value < 0)
        {
            source_debug_access(
                "declare", -1, names[name], debug_scopes[binding_scope[name]], binding_scope[name], name + 1, location);
        }
        if (value >= 0)
        {
            source_bind(name, value, declaration);
            if (table_cells[name] >= 0)
            {
                const char *operation = "big.store";
                if (source_reference_cell(actual) != T_VOID)
                {
                    operation = "ref.store";
                }
                else if (actual == T_BOOL)
                {
                    operation = "bool.store";
                }
                else if (actual == T_I32)
                {
                    value = source_table_convert(value, 0);
                }
                fprintf(destination, "    %s %%v%d, %%v%d\n", operation, table_cells[name], value);
            }
        }
    }
}


/* Require a big result before emitting the existing trace/return entry harness. */
void source_table_return(int value)
{
    if (table_values[value] != T_I64)
    {
        reject("table profile value() must return big");
    }
    source_return(value);
}


/* Diagnose unsupported compound range writes; never generate a scalar read. */
void source_table_slice_compound(void)
{
    reject("compound assignment to slice is unsupported");
}


/* Test a borrowed receiver's static type; no runtime effect or ownership change. */
int source_string_receiver(int receiver)
{
    return table_values[receiver] == T_STRING;
}


/* Capture a string scalar write destination before evaluating its int RHS.
 * Negative indexes resolve against the current immutable string snapshot. */
int source_string_char_range(int receiver, int index)
{
    if (table_values[receiver] != T_STRING || table_values[index] != T_I32)
    {
        reject("string scalar assignment requires int rune index");
        return 0;
    }
    return table_operation(T_STRING_RANGE, "string.char.range", receiver, index);
}


/* Validate an int Unicode scalar and allocate replacement text; errors are eager. */
int source_string_rune(int value)
{
    if (table_values[value] != T_I32)
    {
        reject("string scalar replacement requires int Unicode scalar");
        return 0;
    }
    return table_operation(T_STRING, "rune.text", value, -1);
}


/* Emit one retained table ownership boundary for a borrowed typed SSA receiver.
 * receiver is evaluated once; acquire selects entry rather than leave. Strings
 * retain value semantics and emit nothing. No runtime wait occurs in this C
 * compiler; generated acquisition may suspend or throw in the owning Dis VM. */
void source_table_lease(int receiver, int acquire)
{
    if (!failed && table_values[receiver] == T_TABLE_BIG)
    {
        fprintf(destination, "    table.%s %%v%d\n", acquire ? "lock" : "unlock", receiver);
        source_debug_event(
            acquire ? "table-lock" : "table-unlock", receiver, "", debug_scopes[scope_depth], scope_depth, location);
    }
}


/* [GC:] Promote active locals into dominating typed frame cells.
 * include_uninitialized reserves zero/nil storage for declared locals at joins,
 * without marking them readable. Numeric profiles keep exact i32/f64 cells;
 * the table profile retains its established int-to-big cell model. Reference cells hold an
 * independent rooted owner. Cells never escape this serial compiler request's
 * function; unsupported transient locations/ranges remain SSA-only. */
static void source_promote_locals(int include_uninitialized)
{
    int name;
    for (name = 0; name < name_count && !failed; name++)
    {
        FirType type = table_bindings[name];
        FirType reference = source_reference_cell(type);
        if (active[name] &&
            (type == T_I64 || type == T_I32 || type == T_F64 || type == T_BOOL || reference != T_VOID) &&
            (bindings[name] >= 0 || include_uninitialized) && table_cells[name] < 0)
        {
            if (reference != T_VOID)
            {
                table_cells[name] =
                    table_operation(reference, bindings[name] < 0 ? "ref.nil" : "ref.local", bindings[name], -1);
            }
            else
            {
                int numeric_int = type == T_I32 && !source_table_profile();
                FirType cell_type = type == T_BOOL  ? T_BOOL_SLOT
                                    : type == T_F64 ? T_F64_SLOT
                                    : numeric_int   ? T_I32_SLOT
                                                    : T_BIG_SLOT;
                const char *operation = type == T_BOOL ? "bool" : type == T_F64 ? "f64" : numeric_int ? "i32" : "big";
                char constructor[32];
                int cell;
                snprintf(constructor, sizeof(constructor), "%s.local", operation);
                cell = table_operation(cell_type, constructor, -1, -1);
                int value = bindings[name];
                table_cells[name] = cell;
                if (type == T_I32 && !numeric_int && value >= 0)
                {
                    value = source_table_convert(value, 0);
                }
                if (!failed && value >= 0)
                {
                    fprintf(destination,
                            "    %s %%v%d, %%v%d\n",
                            type == T_BOOL  ? "bool.store"
                            : type == T_F64 ? "f64.store"
                            : numeric_int   ? "i32.store"
                                            : "big.store",
                            cell,
                            value);
                }
            }
        }
    }
}


/* Compute a statement-only postfix big/int update from borrowed SSA value/direction.
 * Return a new same-type SSA value, preserving modular arithmetic and source marks.
 * No value is returned to a source expression and no runtime owner is acquired. */
int source_table_increment(int value, int direction)
{
    int one;
    if (table_values[value] != T_I64 && table_values[value] != T_I32)
    {
        reject("increment/decrement requires big or int local or table entry");
        return 0;
    }
    one = source_table_position(1);
    if (table_values[value] == T_I32)
    {
        one = source_table_convert(one, 2);
    }
    return source_table_update(value, one, direction > 0 ? '+' : '-');
}
