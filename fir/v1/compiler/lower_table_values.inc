/* Copyright (c) 2026 bhgv
 * EN: Lower typed table and string values, ranges and conversions.
 * RU: Понижать типизированные значения, диапазоны и приведения таблиц и строк.
 */

/* Capture a typed owner/key location. Both numeric and text syntax use this single operation. */
int source_table_index(int table, int key)
{
    if (table_values[table] != T_TABLE_BIG ||
        (table_values[key] != T_I64 && table_values[key] != T_STRING && table_values[key] != T_TABLE_KEY))
    {
        reject("table indexing requires table of big and a numeric/string/snapshot key");
    }
    return table_operation(T_TABLE_SLOT, "table.index", table, key);
}


/* Capture a snapshot key, table value or Unicode scalar from typed SSA operands.
 * String indexes require int; table/snapshot numeric keys remain big. Runtime
 * bounds remain eager effects, and all results retain the restored access span. */
int source_table_subscript(int receiver, int key)
{
    if (table_values[receiver] == T_STRING)
    {
        if (table_values[key] != T_I32)
        {
            reject("string index requires explicit int");
        }
        return table_operation(T_I32, "string.at", receiver, key);
    }
    if (table_values[receiver] == T_KEYS)
    {
        if (table_values[key] != T_I64)
        {
            reject("key snapshot indexing requires big");
        }
        return table_operation(T_TABLE_KEY, "keys.at", receiver, key);
    }
    return source_table_load(source_table_index(receiver, key));
}


/* Read a captured table location as big; runtime handles an absent key explicitly. */
int source_table_load(int slot)
{
    return table_operation(T_I64, "table.load", slot, -1);
}


/* Return native string int length or big table/snapshot length from the static type.
 * Strings count Unicode scalars, not bytes; no owner content is mutated. */
int source_table_len(int value)
{
    if (table_values[value] == T_STRING)
    {
        return table_operation(T_I32, "string.len", value, -1);
    }
    if (table_values[value] != T_TABLE_BIG && table_values[value] != T_KEYS)
    {
        reject("len requires string, table or key snapshot in this profile");
    }
    return table_operation(T_I64, table_values[value] == T_KEYS ? "keys.len" : "table.len", value, -1);
}


/* Lower one compound update after capturing its old value and evaluating RHS.
 * current/right are borrowed SSA identities; op selects an existing typed operation
 * or checked shift. Return a same-type int/big/string identity. No owner is
 * reacquired, expression reevaluated or store published here; the parser commits
 * only after success. */
int source_table_update(int current, int right, int op)
{
    if (failed)
    {
        return 0;
    }
    if (op == '<' || op == '>')
    {
        return source_table_shift(current, right, op);
    }
    return source_table_binary(current, right, op);
}


/* Emit arithmetic after evaluating both operands once in source order. Inputs
 * are borrowed SSA identities; incompatible types make output publication fail. */
int source_table_binary(int left, int right, int op)
{
    const char *spelling = "big.add";
    if (failed)
    {
        return 0;
    }
    if (table_values[left] == T_STRING && table_values[right] == T_STRING && op == '+')
    {
        return table_operation(T_STRING, "string.concat", left, right);
    }
    if (table_values[left] == T_I32 && table_values[right] == T_I32)
    {
        /* Typed int operands already carry exact signed32 values. Emit one pure
         * operation instead of two widenings, a big operation and narrowing. */
        if (op == '&' || op == '|' || op == '^')
        {
            return table_operation(T_I32, op == '&' ? "i32.and" : op == '|' ? "i32.or" : "i32.xor", left, right);
        }
        switch (op)
        {
        case '+':
            spelling = "i32.add.wrap";
            break;
        case '-':
            spelling = "i32.sub.wrap";
            break;
        case '*':
            spelling = "i32.mul.wrap";
            break;
        case '/':
            spelling = "i32.div.signed";
            break;
        case '%':
            spelling = "i32.mod.signed";
            break;
        default:
            reject("int arithmetic supports +, -, *, /, %, &, | and ^ in this profile");
            return 0;
        }
        return table_operation(T_I32, spelling, left, right);
    }
    if (table_values[left] != T_I64 || table_values[right] != T_I64)
    {
        reject("big arithmetic requires two big operands");
    }
    switch (op)
    {
    case '+':
        spelling = "big.add";
        break;
    case '-':
        spelling = "big.sub";
        break;
    case '*':
        spelling = "big.mul";
        break;
    case '/':
        spelling = "big.div";
        break;
    case '%':
        spelling = "big.mod";
        break;
    case '&':
        spelling = "big.and";
        break;
    case '|':
        spelling = "big.or";
        break;
    case '^':
        spelling = "big.xor";
        break;
    default:
        reject("unsupported big arithmetic operator");
        break;
    }
    return table_operation(T_I64, spelling, left, right);
}


/* Emit typed unary +/-/~ on a borrowed int/big SSA input. The parser has restored
 * the exact token span; no implicit string conversion or owner call occurs. */
int source_table_unary(int value, int op)
{
    if (failed)
    {
        return 0;
    }
    if (table_values[value] == T_I32)
    {
        int zero;
        if (op == '+')
        {
            return table_operation(T_I32, "copy", value, -1);
        }
        if (op == '~')
        {
            int mask = table_value(T_I32);
            if (!failed)
            {
                fprintf(destination, "    %%v%d: i32 = const.i32 -1\n", mask);
                source_debug_event("constant", mask, "", debug_scopes[scope_depth], scope_depth, location);
            }
            return table_operation(T_I32, "i32.xor", value, mask);
        }
        if (op != '-')
        {
            reject("int unary arithmetic supports +, - and ~");
            return 0;
        }
        zero = table_value(T_I32);
        if (!failed)
        {
            fprintf(destination, "    %%v%d: i32 = const.i32 0\n", zero);
            source_debug_event("constant", zero, "", debug_scopes[scope_depth], scope_depth, location);
        }
        return table_operation(T_I32, "i32.sub.wrap", zero, value);
    }
    if (table_values[value] != T_I64)
    {
        reject("big unary arithmetic requires big");
    }
    if (op != '+' && op != '-' && op != '~')
    {
        reject("unsupported big unary operator");
    }
    return table_operation(T_I64, op == '~' ? "big.not" : op == '-' ? "big.neg" : "copy", value, -1);
}


/* Explicitly convert borrowed int/big/text/key SSA values. target selects big=0, text=1, int=2.
 * Int narrowing is total modulo 2^32; decimal/key checks remain runtime errors. No implicit owner RPC. */
int source_table_convert(int value, int target)
{
    FirType type = table_values[value];
    if (target == 2)
    {
        if (type == T_STRING || type == T_TABLE_KEY)
        {
            /* Parse the complete signed64 decimal/key value once, before total
             * signed32 narrowing. Existing conversion errors remain observable. */
            value = source_table_convert(value, 0);
            return table_operation(T_I32, "value.int", value, -1);
        }
        if (type != T_BOOL && type != T_I32 && type != T_I64)
        {
            reject("int conversion requires int, big, string or snapshot key");
        }
        return table_operation(T_I32, "value.int", value, -1);
    }
    if (type != T_BOOL && type != T_I32 && type != T_I64 && type != T_STRING && type != T_TABLE_KEY)
    {
        reject("conversion requires int, big, string or snapshot key");
    }
    return table_operation(target ? T_STRING : T_I64, target ? "value.text" : "value.big", value, -1);
}


/* Reflect supported typed values without converting data or invoking owner methods.
 * A snapshot key remains dynamic: the VM must inspect its retained immutable owner. */
int source_table_typeof(int value)
{
    FirType type = table_values[value];
    if (type != T_BOOL && type != T_I32 && type != T_I64 && type != T_STRING && type != T_TABLE_BIG && type != T_KEYS &&
        type != T_TABLE_KEY)
    {
        reject("typeof requires a supported table-profile value");
    }
    return table_operation(T_STRING, "value.type", value, -1);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_typeof(int value)
{
    if (!failed && !fir_abc_accepts(0, 0, table_values[value]))
    {
        reject("typeof requires an AS3 value");
    }
    return table_operation(T_STRING, "value.type", value, -1);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_relation(FirOp op, int left, int right)
{
    if (!failed && (!fir_abc_accepts(0, 0, table_values[left]) || !fir_abc_accepts(0, 0, table_values[right])))
    {
        reject(op == O_ABC_IN ? "AS3 in requires two AS3 values" : "AS3 instanceof requires two AS3 values");
    }
    return table_operation(T_BOOL, op == O_ABC_IN ? "abc.in" : "abc.instanceof", left, right);
}


/* EN/RU: See source_project.h. / См. source_project.h. */
int source_abc_late_type_operation(int value, int type, int test)
{
    if (!failed && (!fir_abc_accepts(0, 0, table_values[value]) || !fir_abc_accepts(0, 0, table_values[type])))
    {
        reject("AS3 is/as requires two AS3 values");
    }
    return table_operation(test ? T_BOOL : T_ANY, test ? "abc.is_type_late" : "abc.as_type_late", value, type);
}


/* Copy all keys without exporting the mutable table representation. */
int source_table_keys(int table)
{
    if (table_values[table] != T_TABLE_BIG)
    {
        reject("keysof requires table of big");
    }
    return table_operation(T_KEYS, "table.keys", table, -1);
}


/* Build checked half-open bounds for a table copy or immutable Unicode string slice.
 * String bounds are int and widen exactly into the existing range representation. */
int source_table_slice(int table, int first, int end)
{
    int range;
    if (table_values[table] == T_STRING)
    {
        if (table_values[first] != T_I32 || table_values[end] != T_I32)
        {
            reject("string slice requires explicit int bounds");
            return 0;
        }
        first = source_table_convert(first, 0);
        end = source_table_convert(end, 0);
        range = table_operation(T_BIG_RANGE, "range.big", first, end);
        return table_operation(T_STRING, "string.slice", table, range);
    }
    if (table_values[table] != T_TABLE_BIG || table_values[first] != T_I64 || table_values[end] != T_I64)
    {
        reject("table slice requires numeric bounds");
    }
    range = table_operation(T_BIG_RANGE, "range.big", first, end);
    return table_operation(T_TABLE_BIG, "table.slice", table, range);
}


/* Capture a borrowed table/string and signed bounds before evaluating assignment RHS.
 * The runtime resolves relative positions eagerly; no raw address escapes. */
int source_table_range(int table, int first, int end)
{
    int range;
    if (table_values[table] == T_STRING)
    {
        if (table_values[first] != T_I32 || table_values[end] != T_I32)
        {
            reject("string slice assignment requires int rune bounds");
            return 0;
        }
        first = source_table_convert(first, 0);
        end = source_table_convert(end, 0);
        range = table_operation(T_BIG_RANGE, "range.big", first, end);
        return table_operation(T_STRING_RANGE, "string.range", table, range);
    }
    if (table_values[table] != T_TABLE_BIG || table_values[first] != T_I64 || table_values[end] != T_I64)
    {
        reject("slice assignment requires table of big and big bounds");
        return 0;
    }
    range = table_operation(T_BIG_RANGE, "range.big", first, end);
    return table_operation(T_TABLE_RANGE, "table.range", table, range);
}


/* Replace a captured table/string range with a borrowed same-kind RHS.
 * Return -1 after table mutation or a fresh string SSA identity for local rebind.
 * Native storage handles self aliasing; source type errors publish no operation. */
int source_table_splice(int slot, int value)
{
    if (table_values[slot] == T_STRING_RANGE)
    {
        if (table_values[value] != T_STRING)
        {
            reject("string slice replacement requires string");
            return -1;
        }
        return table_operation(T_STRING, "string.splice", slot, value);
    }
    if (table_values[slot] != T_TABLE_RANGE || table_values[value] != T_TABLE_BIG)
    {
        reject("slice replacement requires table of big");
    }
    if (!failed)
    {
        fprintf(destination, "    table.splice %%v%d, %%v%d\n", slot, value);
        source_debug_event("table-splice", slot, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return -1;
}


/* Type-check an explicit write; do not erase or reorder its memory effect. */
void source_table_store(int slot, int value)
{
    if (table_values[slot] != T_TABLE_SLOT || table_values[value] != T_I64)
    {
        reject("table of big rejects a non-big value");
    }
    if (!failed)
    {
        fprintf(destination, "    table.store %%v%d, %%v%d\n", slot, value);
        source_debug_event("table-store", slot, "", debug_scopes[scope_depth], scope_depth, location);
    }
}
