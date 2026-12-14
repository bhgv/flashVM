/* Copyright (c) 2026 bhgv
 * EN: Stage table literals, keys and membership checks.
 * RU: Подготавливать литералы таблиц, ключи и проверки наличия.
 */

/* Lower an exact decimal big constant; fractions, overflow and unsupported radices fail explicitly. */
int source_table_constant(int negative)
{
    char text[258];
    char *end;
    intmax_t number;
    int result = table_value(T_I64);
    snprintf(text, sizeof(text), "%s%s", negative ? "-" : "", token);
    errno = 0;
    number = strtoimax(text, &end, 10);
    if (errno || *end || number < INT64_MIN || number > INT64_MAX)
    {
        reject("table profile requires an exact decimal big literal");
    }
    if (!failed)
    {
        fprintf(destination, "    %%v%d: i64 = const.i64 %" PRId64 "\n", result, (int64_t)number);
        source_debug_event("constant", result, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return result;
}


/* Lower a quoted string or literal dotted member name into the same FIR string-key type. */
int source_table_text(int quoted)
{
    int result = table_value(T_STRING);
    if (!quoted && strlen(token) > 252)
    {
        reject("dotted table key exceeds FIR text limit");
    }
    if (!failed)
    {
        fprintf(destination,
                "    %%v%d: string = const.string %s%s%s\n",
                result,
                quoted ? "" : "\"",
                token,
                quoted ? "" : "\"");
        source_debug_event("constant", result, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return result;
}


/* Emit a checked int/big shift from borrowed SSA values. right must be int;
 * direction selects '<' or '>'. FIR retains the source width and eager count error. */
int source_table_shift(int left, int right, int direction)
{
    FirType kind = table_values[left];
    if ((kind != T_I64 && kind != T_I32) || table_values[right] != T_I32)
    {
        reject("shift requires int/big value and explicit int count");
    }
    return table_operation(kind,
                           kind == T_I32 ? (direction == '<' ? "i32.shl.checked" : "i32.shr.checked")
                                         : (direction == '<' ? "big.shl" : "big.shr"),
                           left,
                           right);
}


/* Create a fresh mutable table owner; no source binding is acquired here. */
int source_table_new(void)
{
    return table_operation(T_TABLE_BIG, "table.new", -1, -1);
}


/* Emit a constructor's nonnegative positional key without borrowing token text.
 * position is a parser-local sequence index. Return a fresh big SSA identity;
 * sticky resource errors prevent publication. No table owner is allocated;
 * output is written to the translation-owned staged FIR/debug streams. */
int source_table_position(int position)
{
    int result = table_value(T_I64);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: i64 = const.i64 %d\n", result, position);
        source_debug_event("constant", result, "constructor-index", debug_scopes[scope_depth], scope_depth, location);
    }
    return result;
}


/* Count all entries of a borrowed typed table; sequence length remains separate. */
int source_table_count(int table)
{
    if (table_values[table] != T_TABLE_BIG)
    {
        reject("countof requires table of big");
    }
    return table_operation(T_I64, "table.count", table, -1);
}


/* Preserve the typed owner/key capture and return a normalized membership bool.
 * Numeric bounds and snapshot capabilities remain eager runtime checks.
 */
int source_table_has(int table, int key)
{
    int slot = source_table_index(table, key);
    return table_operation(T_BOOL, "table.has", slot, -1);
}


/* Remove the captured entry without evaluating a missing-key load or shifting indices.
 * The bool result distinguishes a removed entry from an already absent entry.
 */
int source_table_delete(int slot)
{
    if (table_values[slot] != T_TABLE_SLOT)
    {
        reject("delete requires a captured table location");
    }
    return table_operation(T_BOOL, "table.delete", slot, -1);
}
