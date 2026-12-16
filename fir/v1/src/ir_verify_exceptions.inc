/* Copyright (c) 2026 bhgv
 * EN: Check the lexical arrangement and entry edges of protected FIR blocks.
 * RU: Проверять вложенность и входные рёбра защищённых блоков FIR.
 */

/* EN: Collect the first catch of each live try in heads, storing the owning
 * block index plus one. The caller provides a zero-filled block-indexed array.
 * RU: Сохранить первый catch каждого try в heads, записав индекс блока плюс
 * один. Вызывающий передаёт обнулённый массив по индексам блоков. */
static void exception_heads(const FirModule *module, int *heads)
{
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *in = &module->instructions[i];
        if (!in->removed && in->op == O_ABC_TRY)
        {
            heads[in->no] = in->block + 1;
        }
    }
}


/* EN: Check the live blocks of module using first as the instruction index of
 * each block. Return zero with an optional bounded diagnostic on invalid layout.
 * Add each extra catch's exceptional predecessor to the supplied edges.
 * RU: Проверить живые блоки module по индексам first. При неверной раскладке
 * вернуть ноль с ограниченной диагностикой, если передан буфер.
 * Добавить в edges исключительные рёбра дополнительных обработчиков.
 */
static int verify_exception_layout(const FirModule *module, const int *first,
    unsigned char edges[FIR_BLOCKS][FIR_BLOCKS], char *error, size_t cap)
{
    int handlers[FIR_BLOCKS] = {0}; /* The predecessor of each first catch, plus one. */
    int ends[FIR_BLOCKS];                    /* Instruction indices ending nested ranges. */
    int depth = 0;
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *in = &module->instructions[i];
        if (in->removed)
        {
            continue;
        }
        if (depth && i == ends[depth - 1])
        {
            --depth;
        }
        if (in->op == O_ABC_TRY)
        {
            int next = i + 1;
            while (next < module->count && module->instructions[next].removed)
            {
                ++next;
            }
            const int end = first[in->no];
            if (first[in->yes] != next || end <= next || handlers[in->no] ||
                module->instructions[end].op != O_ABC_CATCH || (depth && end >= ends[depth - 1]))
            {
                return fail(error, cap, "line %d: invalid protected block layout", in->line);
            }
            handlers[in->no] = in->block + 1;
            ends[depth++] = end;
        }
        if (in->op == O_ABC_CATCH)
        {
            const int head = in->yes;
            if (first[in->block] != i ||
                (head >= 0 ? !handlers[head] || first[head] >= i || handlers[in->block] : !handlers[in->block]))
            {
                return fail(error, cap, "line %d: catch requires an exceptional entry", in->line);
            }
            if (head >= 0)
            {
                edges[handlers[head] - 1][in->block] = 1;
            }
            continue;
        }
        if ((in->yes >= 0 && first[in->yes] >= 0 && module->instructions[first[in->yes]].op == O_ABC_CATCH) ||
            (in->no >= 0 && in->op != O_ABC_TRY && first[in->no] >= 0 &&
                module->instructions[first[in->no]].op == O_ABC_CATCH))
        {
            return fail(error, cap, "line %d: normal branch to exception handler", in->line);
        }
    }
    return 1;
}
