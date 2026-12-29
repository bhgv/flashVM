/* Copyright (c) 2026 bhgv */
/* EN: Lower one admitted non-kill, non-matrix opcode to a vec4 expression.
 * RU: Понизить принятую команду, кроме kill/матриц, в выражение vec4. */
static void expression(ShaderText *sink, unsigned int op, const char *a, const char *b)
{
    const char *function = NULL;
    const char *infix = NULL;
    switch (op)
    {
    case AGAL_MOV:
        append(sink, a);
        return;
    case AGAL_ADD:
        infix = " + ";
        break;
    case AGAL_SUB:
        infix = " - ";
        break;
    case AGAL_MUL:
        infix = " * ";
        break;
    case AGAL_DIV:
        infix = " / ";
        break;
    case AGAL_RCP:
        append(sink, "vec4(1.0) / ");
        append(sink, a);
        return;
    case AGAL_MIN:
        function = "min";
        break;
    case AGAL_MAX:
        function = "max";
        break;
    case AGAL_FRC:
        function = "fract";
        break;
    case AGAL_SQT:
        function = "sqrt";
        break;
    case AGAL_RSQ:
        function = "inversesqrt";
        break;
    case AGAL_POW:
        function = "pow";
        break;
    case AGAL_LOG:
        function = "log2";
        break;
    case AGAL_EXP:
        function = "exp2";
        break;
    case AGAL_DDX:
        function = "dFdx";
        break;
    case AGAL_DDY:
        function = "dFdy";
        break;
    case AGAL_SIN:
        function = "sin";
        break;
    case AGAL_COS:
        function = "cos";
        break;
    case AGAL_ABS:
        function = "abs";
        break;
    case AGAL_SGN:
        function = "sign";
        break;
    case AGAL_NEG:
        append(sink, "-");
        append(sink, a);
        return;
    case AGAL_SAT:
        append(sink, "clamp(");
        append(sink, a);
        append(sink, ", 0.0, 1.0)");
        return;
    case AGAL_NRM:
        append(sink, "vec4(normalize(");
        source_text(sink, a, 1);
        append(sink, "), 0.0)");
        return;
    case AGAL_CRS:
        append(sink, "vec4(cross(");
        source_text(sink, a, 1);
        append(sink, ", ");
        source_text(sink, b, 1);
        append(sink, "), 0.0)");
        return;
    case AGAL_DP3:
    case AGAL_DP4:
        append(sink, "vec4(");
        dot_text(sink, a, b, op == AGAL_DP3);
        append(sink, ")");
        return;
    case AGAL_SGE:
        function = "greaterThanEqual";
        break;
    case AGAL_SLT:
        function = "lessThan";
        break;
    case AGAL_SEQ:
        function = "equal";
        break;
    case AGAL_SNE:
        function = "notEqual";
        break;
    default: return; /* Decoder excludes all other opcodes / Декодер исключает остальные. */
    }
    if (infix)
    {
        append(sink, a);
        append(sink, infix);
        append(sink, b);
    }
    else if (op == AGAL_SGE || op == AGAL_SLT || op == AGAL_SEQ || op == AGAL_SNE)
    {
        append(sink, "vec4(");
        call(sink, function, a, b);
        append(sink, ")");
    }
    else
    {
        call(sink, function, a, fvm_agal_arity(op) == 2U ? b : NULL);
    }
}
