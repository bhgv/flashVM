/* Copyright (c) 2026 bhgv
 * EN: Walk loop-free control flow and print canonical FIR.
 * RU: Обходить ациклический граф и печатать канонический FIR.
 */

/* Verify the borrowed module and perform a bounded topological walk of its live CFG.
 * error/cap receive an optional diagnostic; no IR or parser state is changed and no heap is acquired. */
int fir_acyclic(FirModule *module, char *error, size_t cap)
{
    unsigned char edges[FIR_BLOCKS][FIR_BLOCKS] = {{0}};
    int incoming[FIR_BLOCKS] = {0};
    int queue[FIR_BLOCKS];
    int begin = 0;
    int end = 0;
    int i;
    if (!error)
    {
        cap = 0;
    }
    if (!fir_verify(module, error, cap))
    {
        return 0;
    }
    for (i = 0; i < module->count; ++i)
    {
        const FirInstruction *in = &module->instructions[i];
        int targets[2] = {in->op == O_ABC_CATCH ? -1 : in->yes, in->no};
        int j;
        if (in->removed)
        {
            continue;
        }
        for (j = 0; j < 2; ++j)
        {
            int target = targets[j];
            if (target >= 0 && !edges[in->block][target])
            {
                edges[in->block][target] = 1;
                incoming[target]++;
            }
        }
    }
    int handlers[FIR_BLOCKS] = {0};
    exception_heads(module, handlers);
    for (i = 0; i < module->count; ++i)
    {
        const FirInstruction *in = &module->instructions[i];
        if (!in->removed && in->op == O_ABC_CATCH && in->yes >= 0)
        {
            edges[handlers[in->yes] - 1][in->block] = 1;
            incoming[in->block]++;
        }
    }
    for (i = 0; i < module->block_count; ++i)
    {
        if (!incoming[i])
        {
            queue[end++] = i;
        }
    }
    while (begin < end)
    {
        int block = queue[begin++];
        for (i = 0; i < module->block_count; ++i)
        {
            if (edges[block][i] && --incoming[i] == 0)
            {
                queue[end++] = i;
            }
        }
    }
    return end == module->block_count ? 1 : fail(error, cap, "CFG contains a cycle");
}


/* Escape a decoded string into canonical, reparsable FIR spelling. */
static void quoted(FILE *out, const char *text)
{
    const unsigned char *s = (const unsigned char *)text;
    fputc('"', out);
    for (; *s; ++s)
    {
        if (*s == '\n')
        {
            fputs("\\n", out);
        }
        else if (*s == '\r')
        {
            fputs("\\r", out);
        }
        else if (*s == '\t')
        {
            fputs("\\t", out);
        }
        else
        {
            if (*s == '\\' || *s == '"')
            {
                fputc('\\', out);
            }
            fputc(*s, out);
        }
    }
    fputc('"', out);
}


/* Emit live instructions in stable input order, retaining original line notes. */
int fir_print(FILE *out, const FirModule *m)
{
    int i, previous = -1;
    fprintf(out, "FIR 1.0\nmodule %s\n", m->module);
    if (m->source_language)
    {
        static const char *const languages[] = {"", "as1", "as2", "as3", "limbo"};
        fprintf(out,
                "source_language %s\nsource_semantics %s\n",
                languages[m->source_language],
                m->source_semantics == FIR_LIMBO_I32      ? "limbo_i32"
                : m->source_semantics == FIR_LIMBO_TABLES ? "limbo_tables"
                : m->source_semantics == FIR_LIMBO_REAL   ? "limbo_real"
                : m->source_semantics == FIR_ABC_PROJECT  ? "abc_project"
                                                          : "avm1_numeric");
    }
    if (m->avm1_method[0])
    {
        fprintf(out, "source_entry %s %s", m->avm1_asinc ? "avm1_asinc" : "avm1_method", m->avm1_method);
        for (unsigned p = 0; p < m->avm1_parameter_count; ++p)
        {
            fprintf(out, " %s", m->avm1_parameters[p]);
        }
        fputc('\n', out);
    }
    else if (m->avm1_frame)
    {
        fputs("source_entry avm1_frame\n", out);
    }
    if (m->avm1_capture_count)
    {
        fputs("source_captures", out);
        for (unsigned p = 0; p < m->avm1_capture_count; ++p)
        {
            fprintf(out, " %s", m->avm1_captures[p]);
        }
        fputc('\n', out);
    }
    for (unsigned p = 0; p < m->avm1_worker_count; ++p)
    {
        const FirAvm1Worker *worker = &m->avm1_workers[p];
        fprintf(out, "source_worker %s\n", worker->name);
        const unsigned char *data = m->avm1_worker_text + worker->start;
        for (size_t at = 0; at < worker->size;)
        {
            size_t size = worker->size - at < 120 ? worker->size - at : 120;
            while (at + size < worker->size && (data[at + size] & 0xc0) == 0x80)
            {
                ++size;
            }
            char part[124];
            if (size >= sizeof(part))
            {
                return 0;
            }
            memcpy(part, data + at, size);
            part[size] = 0;
            quoted(out, part);
            fputc('\n', out);
            at += size;
        }
    }
    if (m->channels)
    {
        fputs("requires flashvm.channels\n", out);
    }
    fputs("func @main() -> void {\n", out);
    for (i = 0; i < m->count; ++i)
    {
        const FirInstruction *in = &m->instructions[i];
        if (in->removed)
        {
            continue;
        }
        if (in->block != previous)
        {
            fprintf(out, "%s:\n", m->blocks[in->block].name);
            previous = in->block;
        }
        fputs("    ", out);
        if (in->result >= 0)
        {
            fprintf(out, "%s: %s = ", m->values[in->result].name, fir_type_spelling(in->type));
        }
        fputs(in->op == O_AS_WORKER && in->integer ? (in->integer == 1 ? "as.block" : "as.function") :
            ops[in->op], out);
        if (in->op == O_I64)
        {
            fprintf(out, " %" PRId64, in->big);
        }
        else if (in->op == O_I32 || in->op == O_ABC_PARAM)
        {
            fprintf(out, " %ld", (long)in->integer);
        }
        else if (in->op == O_F64)
        {
            fprintf(out, " %.17g", in->real);
        }
        else if (in->op == O_BOOL)
        {
            fprintf(out, " %s", in->integer ? "true" : "false");
        }
        else if (in->op == O_AS_WORKER)
        {
            fprintf(out, " %s", in->text);
        }
        else if (in->op == O_AS_GLOBAL_GET || in->op == O_AS_GLOBAL_SET || in->op == O_AS_LOCAL_SET || in->op == O_AS_MEMBER_SET ||
                 in->op == O_AS_MEMBER_CALL || in->op == O_AS_MEMBER_ARGS)
        {
            fputc(' ', out);
            if (in->op == O_AS_MEMBER_SET || in->op == O_AS_MEMBER_CALL || in->op == O_AS_MEMBER_ARGS)
            {
                fprintf(out, "%s, ", m->values[in->a].name);
            }
            quoted(out, in->text);
            if (in->op == O_AS_GLOBAL_SET || in->op == O_AS_LOCAL_SET || in->b >= 0)
            {
                fprintf(out, ", %s", m->values[in->op == O_AS_GLOBAL_SET || in->op == O_AS_LOCAL_SET ? in->a : in->b].name);
            }
        }
        else if (in->op == O_STRING || in->op == O_ABC_CATCH || in->op == O_ABC_TYPED_LOCAL_REF ||
                 in->op == O_ABC_TASK_CLOSURE ||
                 (in->op >= O_ABC_CALL && in->op <= O_ABC_DEBUG_LOCAL))
        {
            const int receiver = (in->op == O_ABC_INVOKE ||
                (in->op >= O_ABC_STATIC_GET && in->op <= O_ABC_STATIC_VOID)) && in->a >= 0;
            fputc(' ', out);
            if (receiver)
            {
                fprintf(out, "%s, ", m->values[in->a].name);
            }
            quoted(out, in->text);
            const int value = receiver || in->op == O_ABC_INVOKE ? in->b : in->a;
            if (value >= 0)
            {
                fprintf(out, ", %s", m->values[value].name);
            }
            if (in->op == O_ABC_CATCH && in->yes >= 0)
            {
                fprintf(out, ", %s", m->blocks[in->yes].name);
            }
        }
        else if (in->op == O_ABC_ARRAY_LITERAL || in->op == O_ABC_OBJECT_LITERAL)
        {
            fputs(" (", out);
            if (in->a >= 0)
            {
                fputs(m->values[in->a].name, out);
            }
            if (in->b >= 0)
            {
                fprintf(out, ", %s", m->values[in->b].name);
            }
            fputc(')', out);
        }
        else
        {
            if (in->a >= 0)
            {
                fprintf(out, " %s", m->values[in->a].name);
            }
            if (in->b >= 0)
            {
                fprintf(out, ", %s", m->values[in->b].name);
            }
            if (in->yes >= 0)
            {
                fprintf(out, in->a >= 0 ? ", %s" : " %s", m->blocks[in->yes].name);
            }
            if (in->no >= 0)
            {
                fprintf(out, ", %s", m->blocks[in->no].name);
            }
        }
        fprintf(out, " // input line %d\n", in->line);
    }
    fputs("}\n", out);
    return !ferror(out);
}
