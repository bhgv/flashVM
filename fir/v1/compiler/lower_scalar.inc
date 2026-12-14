/* Copyright (c) 2026 bhgv
 * EN: Lower scalar literals and arithmetic.
 * RU: Понижать скалярные литералы и арифметику.
 */

/* Checked radix conversion for the i32 tutorial profile, including INT32_MIN. */
static int32_t integer_literal(const char *text, int negative)
{
    const char *digits = text, *r = strchr(text, 'r');
    uint32_t value = 0, limit = negative ? UINT32_C(2147483648) : UINT32_C(2147483647);
    unsigned base = 10, digit;
    if (!r)
    {
        r = strchr(text, 'R');
    }
    if (r)
    {
        base = 0;
        while (digits < r)
        {
            if (*digits < '0' || *digits > '9' || base > 36)
            {
                reject("invalid Limbo radix");
                return 0;
            }
            base = base * 10 + (unsigned)(*digits++ - '0');
        }
        if (base < 2 || base > 36)
        {
            reject("Limbo radix must be 2..36");
            return 0;
        }
        digits = r + 1;
    }
    if (!*digits)
    {
        reject("missing integer digits");
        return 0;
    }
    for (; *digits; ++digits)
    {
        unsigned ch = (unsigned char)*digits;
        if (ch >= '0' && ch <= '9')
        {
            digit = ch - '0';
        }
        else if (ch >= 'a' && ch <= 'z')
        {
            digit = ch - 'a' + 10;
        }
        else if (ch >= 'A' && ch <= 'Z')
        {
            digit = ch - 'A' + 10;
        }
        else
        {
            reject("Limbo requires an integer literal");
            return 0;
        }
        if (digit >= base || value > (limit - digit) / base)
        {
            reject("invalid digit or literal outside i32 profile");
            return 0;
        }
        value = value * base + digit;
    }
    if (!negative)
    {
        return (int32_t)value;
    }
    if (value == UINT32_C(2147483648))
    {
        return INT32_MIN;
    }
    return -(int32_t)value;
}


/* Validate borrowed SSA value before a numeric binding, result or operand.
 * Return its unchanged SSA identity. Errors are sticky and retire staging; values
 * own no runtime storage here. Calls share the serialized source-parser state. */
int source_numeric_identity(int value)
{
    if (!failed && table_values[value] != (integer_mode ? T_I32 : T_F64))
    {
        reject("numeric context requires a homogeneous int/real value, not bool");
    }
    return failed ? 0 : value;
}


/* EN: Convert a borrowed numeric token with the source profile's finite-number rules.
 * RU: Преобразовать заимствованный токен по правилам конечных чисел профиля. */
static double source_real_literal(const char *text, int negative)
{
    char *end;
    if (profile == FIR_LIMBO && (!strpbrk(text, ".eE") ||
        (text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))))
    {
        reject("Limbo real profile requires decimal real literals; integer/radix conversions are unsupported");
    }
    errno = 0;
    double value = fir_parse_number(text, &end);
    if (negative)
    {
        value = -value;
    }
    /* EN: Some decimal libraries signal ERANGE for representable subnormals.
     * RU: Некоторые библиотеки сообщают ERANGE для представимых субнормальных чисел. */
    if (!text[0] || *end ||
        (errno && !(errno == ERANGE && value != 0.0 && value >= -DBL_MIN && value <= DBL_MIN)) || !isfinite(value))
    {
        reject("invalid finite binary64 numeric literal");
    }
    return value;
}


/* Lower numeric spelling in the selected homogeneous profile; Limbo real requires
 * decimal fraction/exponent literals so inferred integer arithmetic cannot be silently changed. */
int source_constant(int negative)
{
    char text[256];
    double value = 0;
    int32_t integer = 0;
    int result = serial++;
    spelling(text);
    if (integer_mode)
    {
        integer = integer_literal(text, negative);
    }
    else
    {
        value = source_real_literal(text, negative);
    }
    if (serial > 1000)
    {
        reject("expression size limit exceeded");
    }
    if (!failed)
    {
        table_values[result] = integer_mode ? T_I32 : T_F64;
        fprintf(destination,
                "    %%v%d: %s = const.%s ",
                result,
                integer_mode ? "i32" : "f64",
                integer_mode ? "i32" : "f64");
        if (integer_mode)
        {
            fprintf(destination, "%ld\n", (long)integer);
        }
        else
        {
            fprintf(destination, "%.17g\n", value);
        }
    }
    if (!failed)
    {
        source_debug_event("constant", result, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return result;
}


/* EN: Convert a boxed project value when a numeric context requires Number.
 * RU: Привести общее значение проекта к Number в числовом контексте. */
int source_abc_number_value(int value)
{
    if (!failed && source_project_active() && table_values[value] == T_ANY)
    {
        return table_operation(T_F64, "as.to_number", value, -1);
    }
    return source_numeric_identity(value);
}


/* Emit a three-address instruction; source operators are left associative. */
int source_binary(int left, int right, int op)
{
    int result;
    if (op == '&' || op == '|' || op == '^' || op == '<' || op == '>')
    {
        return source_integer_bits(left, right, op);
    }
    if (!failed && source_project_active() && op == '+' &&
        (table_values[left] == T_ANY || table_values[right] == T_ANY ||
            table_values[left] == T_STRING || table_values[right] == T_STRING))
    {
        return table_operation(T_ANY, "as.add", left, right);
    }
    left = source_abc_number_value(left);
    right = source_abc_number_value(right);
    result = serial++;
    if (!integer_mode && op == '%' && profile != FIR_AS3)
    {
        reject("remainder requires the Limbo int source profile");
    }
    if (serial > 1000)
    {
        reject("expression size limit exceeded");
    }
    if (!failed)
    {
        table_values[result] = integer_mode ? T_I32 : T_F64;
        fprintf(destination,
                "    %%v%d: %s = %s.%s%s %%v%d, %%v%d\n",
                result,
                integer_mode ? "i32" : "f64",
                profile == FIR_AS3 && op == '%' ? "as" : (integer_mode ? "i32" : "f64"),
                op == '+'   ? "add"
                : op == '-' ? "sub"
                : op == '/' ? "div"
                : op == '%' ? "mod"
                            : "mul",
                integer_mode ? ((op == '/' || op == '%') ? ".signed" : ".wrap") : "",
                left,
                right);
    }
    if (!failed)
    {
        source_debug_event("binary", result, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return result;
}


/* Emit pure signed32 bits or an eager checked shift. Borrow SSA IDs left/right;
 * op selects &, |, ^, < or >. Return the new ID; sticky errors prevent output.
 * This is compile-time lowering only, with no runtime owner or implicit coercion. */
int source_integer_bits(int left, int right, int op)
{
    const int as3 = profile == FIR_AS3;
    const char *spelling = as3 ? (op == '&' ? "as.bitand" : op == '|' ? "as.bitor" : op == '^' ? "as.bitxor" :
                                 op == '<' ? "as.shl" : op == '>' ? "as.shr" : "as.ushr")
                           : op == '&' ? "i32.and"
                           : op == '|' ? "i32.or"
                           : op == '^' ? "i32.xor"
                           : op == '<' ? "i32.shl.checked"
                                       : "i32.shr.checked";
    int result = serial++;
    left = source_abc_number_value(left);
    right = source_abc_number_value(right);
    if (op != '&' && op != '|' && op != '^' && op != '<' && op != '>' && !(as3 && op == 'u'))
    {
        reject("unknown homogeneous int bit operator");
    }
    if (!as3 && (profile != FIR_LIMBO || !integer_mode))
    {
        reject("bit operations require the homogeneous Limbo int profile");
    }
    if (serial > 1000)
    {
        reject("expression size limit exceeded");
    }
    if (!failed)
    {
        table_values[result] = as3 ? T_F64 : T_I32;
        fprintf(destination, "    %%v%d: %s = %s %%v%d, %%v%d\n",
                result, as3 ? "f64" : "i32", spelling, left, right);
        source_debug_event("binary", result, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return result;
}


/* Complement a borrowed int SSA value without signed C arithmetic or reevaluation.
 * Return xor(value,-1); compiler staging owns the generated constant and debug site. */
int source_integer_not(int value)
{
    int minus = serial++;
    const int as3 = profile == FIR_AS3;
    if ((!as3 && (profile != FIR_LIMBO || !integer_mode)) || serial > 1000)
    {
        reject("int complement requires the Limbo int profile within the expression limit");
    }
    if (!failed)
    {
        table_values[minus] = as3 ? T_F64 : T_I32;
        fprintf(destination, "    %%v%d: %s\n", minus, as3 ? "f64 = const.f64 -1" : "i32 = const.i32 -1");
        source_debug_event("constant", minus, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return source_integer_bits(value, minus, '^');
}
