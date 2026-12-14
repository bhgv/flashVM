/* Copyright (c) 2026 bhgv
 * EN: Finish functions and emit typed SSA values and operations.
 * RU: Завершать функции и выпускать типизированные значения и операции SSA.
 */

/* Return the tutorial value through its existing trace harness, then terminate this FIR arm.
 * value is a parser-owned SSA index. No caller stream or source binding is acquired. */
void source_return(int value)
{
    if (!source_table_profile())
    {
        value = source_abc_number_value(value);
    }
    if (source_project_function())
    {
        if (!failed)
        {
            fprintf(destination, "    return %%v%d\n", value);
        }
    }
    else
    {
        source_trace(value);
        if (!failed)
        {
            fputs("    return\n", destination);
        }
    }
    terminal = 1;
}


/* Finish one staged module. AS statements need a footer return; every Limbo result already has one.
 * No parameters; destination remains caller-owned until source_release retires the borrow. */
void source_finish(void)
{
    if (!terminal)
    {
        fputs("    return\n", destination);
    }
    fputs("}\n", destination);
}


/* Select a homogeneous Limbo result profile and require interface/definition agreement.
 * kind selects int=0, real=1 or big/table=2; declaration selects the interface versus definition.
 * No implicit conversion, output publication or allocation is performed. */
void source_result_type(int kind, int declaration)
{
    if (declaration)
    {
        result_real = kind;
    }
    else if (result_real != kind)
    {
        reject("Limbo interface and definition result types differ");
    }
    integer_mode = !kind;
}


/* Validate a typed local against the already selected homogeneous Limbo profile.
 * real is a parser boolean. Mismatch is sticky and prevents all output publication. */
void source_binding_type(int real)
{
    if (real == integer_mode)
    {
        reject("mixed int/real bindings require explicit conversion support");
    }
}


/* Return provenance after the generated parser has selected its result type.
 * No arguments or ownership transfer; the host serializes source compiler calls. */
FirSemantics source_semantics(void)
{
    return profile == FIR_LIMBO ? (result_real == 2 ? FIR_LIMBO_TABLES
                                   : integer_mode   ? FIR_LIMBO_I32
                                                    : FIR_LIMBO_REAL)
                                : FIR_AVM1_NUMERIC;
}


/* Query the explicit big-result profile selected by the grammar; no ownership or side effects. */
int source_table_profile(void)
{
    return result_real == 2;
}


/* Allocate a bounded typed SSA identity. Failure is sticky; callers never publish failed output. */
static int table_value(FirType type)
{
    int value = serial++;
    if (serial > 1000)
    {
        reject("table expression size limit exceeded");
        return 0;
    }
    table_values[value] = type;
    return value;
}


/* Emit one typed unary/binary table operation with copied source provenance. */
static int table_operation(FirType type, const char *spelling, int a, int b)
{
    static const char *const types[] = {
        "void",      "i32",         "f64",        "bool",      "string",    "any",       "channel",     "i64",
        "table.big", "table.slot",  "big.range",  "keys",      "table.key", "bool.slot", "table.range", "string.range",
        "i64.slot",  "string.cell", "table.cell", "keys.cell", "key.cell",  "i32.slot",  "f64.slot", "as.args", "as.slot",
    };
    int result = table_value(type);
    if (!failed)
    {
        fprintf(destination, "    %%v%d: %s = %s", result, types[type], spelling);
        if (a >= 0)
        {
            fprintf(destination, " %%v%d", a);
        }
        if (b >= 0)
        {
            fprintf(destination, ", %%v%d", b);
        }
        fputc('\n', destination);
        source_debug_event("table-operation", result, spelling, debug_scopes[scope_depth], scope_depth, location);
    }
    return result;
}
