/* Copyright (c) 2026 bhgv
 * EN: Finish ABC instruction and exception offsets for one checked FIR body.
 * RU: Разрешать смещения ABC для инструкций и исключений проверенного тела FIR.
 */

/* EN: Capture count verified ranges with their type indices from types.
 * The program owns the allocation on success. Report failure in error/capacity.
 * RU: Сохранить count проверенных диапазонов с индексами типов types.
 * При успехе память принадлежит program. При ошибке записать диагностику.
 */
static int capture_exceptions(FirAbcProgram *program, const FirModule *module, const unsigned *types,
    const int *next_handler, unsigned count, char *error, size_t capacity)
{
    if (!count)
    {
        return 1;
    }
    FirAbcException *items = malloc(count * sizeof(*items));
    if (!items)
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "out of memory for ABC exception entries");
        }
        return 0;
    }
    unsigned at = 0;
    for (int i = module->count - 1; i >= 0; --i)
    {
        const FirInstruction *ins = &module->instructions[i];
        if (!ins->removed && ins->op == O_ABC_TRY)
        {
            /* An inner handler is considered before its enclosing handler. */
            for (int handler = ins->no; handler >= 0; handler = next_handler[handler] - 1)
            {
                FirAbcException *item = &items[at++];
                item->from = (unsigned)program->offsets[ins->yes];
                item->to = (unsigned)program->offsets[ins->no];
                item->target = (unsigned)program->offsets[handler];
                item->type = types[handler];
            }
        }
    }
    program->tables.items = items;
    program->tables.count = count;
    return 1;
}


/* EN: Resolve the staged displacements. Code size is bounded below the s24 range.
 * RU: Разрешить отложенные переходы. Размер кода ограничен диапазоном s24. */
static void resolve(FirAbcProgram *program)
{
    for (size_t i = 0; i < program->branch_count; ++i)
    {
        const FirAbcBranch *item = &program->branches[i];
        const uint32_t delta = (uint32_t)program->offsets[item->block] - (uint32_t)(item->at + 3);
        for (unsigned byte = 0; byte < 3; ++byte)
        {
            program->code.data[item->at + byte] = (unsigned char)(delta >> (byte * 8));
        }
    }
}


/* EN: Find the authored range for this generated method or closure.
 * RU: Найти диапазон исходника для сгенерированного метода или замыкания. */
static const FirAbcSourceRange *body_range(const FirModule *module, const FirAbcDocumentLink *link)
{
    for (int i = 0; i < module->count; ++i)
    {
        unsigned line = 0;
        const FirInstruction *ins = &module->instructions[i];
        if (ins->removed || fir_source_line(module, ins, &line) <= 0)
        {
            continue;
        }
        for (size_t span = 0; span < link->range_count && link->ranges[span].first <= line; ++span)
        {
            if (line <= link->ranges[span].last)
            {
                return &link->ranges[span];
            }
        }
    }
    return NULL;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
int fir_abc_lower(FirAbcProgram *program, const FirModule *module, char *error, size_t capacity)
{
    if (!prepare_local_refs(program, module))
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "invalid ABC local reference layout");
        }
        return 0;
    }
    program->body_flags = program->rest_parameter ? ABC_METHOD_NEED_REST : 0U;
    if (!program->initializing_slot && !program->closure_factory && !program->closure_body &&
        (!program->exported || program->class_scope_count))
    {
        if (!program->constructor)
        {
            fir_abc_byte(&program->code, ABC_THIS);
            fir_abc_byte(&program->code, ABC_PUSH_SCOPE);
        }
        else if (!program->explicit_super)
        {
            fir_abc_byte(&program->code, ABC_THIS);
            fir_abc_operand(&program->code, ABC_CONSTRUCT_SUPER, 0);
        }
    }
    const FirAbcDocumentLink *link = program->link;
    const FirAbcSourceRange *range = link && link->range_count ? body_range(module, link) : NULL;
    if (link && link->ranges)
    {
        program->source_file = range ? fir_abc_string(program, range->path) : 0;
    }
    if (program->source_file)
    {
        fir_abc_operand(&program->code, ABC_DEBUG_FILE, program->source_file);
    }
    if (program->tables.trait_count)
    {
        program->body_flags |= ABC_METHOD_NEED_ACTIVATION;
        program->capture_register = fir_abc_local_start(program) + (unsigned)module->value_count;
        if (program->stack < 3)
        {
            program->stack = 3;
        }
        fir_abc_byte(&program->code, ABC_NEW_ACTIVATION);
        fir_abc_operand(&program->code, ABC_STORE, program->capture_register);
    }
    unsigned types[FIR_BLOCKS] = {0}; /* QName indices for the live catch blocks. */
    int next_handler[FIR_BLOCKS] = {0}; /* Next catch in the group, encoded as block index plus one. */
    int tail_handler[FIR_BLOCKS] = {0}; /* Latest catch per group, encoded as block index plus one. */
    unsigned count = 0;
    int previous = -1;
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *ins = &module->instructions[i];
        if (ins->removed)
        {
            continue;
        }
        if ((ins->op == O_ABC_HASNEXT2 || ins->op == O_ABC_NEXTNAME || ins->op == O_ABC_NEXTVALUE) &&
            (program->shared_local[ins->a] || program->shared_local[ins->b]))
        {
            if (error && capacity)
            {
                snprintf(error, capacity, "FIR line %d: ABC enumeration requires private iterator registers",
                         ins->line);
            }
            return 0;
        }
        if (ins->block != previous)
        {
            program->offsets[ins->block] = program->code.size;
            previous = ins->block;
        }
        if (ins->op == O_ABC_CATCH)
        {
            ++count;
            if (ins->text[0])
            {
                types[ins->block] = fir_abc_qname(program, ins->text);
            }
            if (ins->yes >= 0)
            {
                const int tail = tail_handler[ins->yes] - 1;
                next_handler[tail] = ins->block + 1;
                tail_handler[ins->yes] = ins->block + 1;
            }
            else
            {
                tail_handler[ins->block] = ins->block + 1;
            }
        }
        unsigned line = 0;
        const int marked = fir_source_line(module, ins, &line);
        if (marked > 0)
        {
            const unsigned first = range ? range->first : (link ? link->first_source_line : 0);
            const unsigned last = range ? range->last : (link ? link->last_source_line : 0);
            if (program->source_file && (!first || (line >= first && line <= last)))
            {
                if (first)
                {
                    line -= first - 1;
                }
                fir_abc_operand(&program->code, ABC_DEBUG_LINE, line);
            }
        }
        else if (marked < 0 || !lower(program, module, ins))
        {
            if (error && capacity)
            {
                snprintf(error, capacity, "FIR line %d: operation %u is outside the scalar ABC profile",
                         ins->line, (unsigned)ins->op);
            }
            return 0;
        }
    }
    if (program->code.failed || program->ints.failed || program->doubles.failed ||
        program->strings.failed || program->names.failed || program->spaces.failed)
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "ABC code or constant pools exceed available storage");
        }
        return 0;
    }
    resolve(program);
    return capture_exceptions(program, module, types, next_handler, count, error, capacity);
}
