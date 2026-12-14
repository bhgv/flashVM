/* Copyright (c) 2026 bhgv
 * EN: Check reference initialization and table-lock leases.
 * RU: Проверять инициализацию ссылок и владение блокировками таблиц.
 */

static FirType reference_payload(FirType cell)
{
    switch (cell)
    {
    case T_STRING_CELL:
        return T_STRING;
    case T_TABLE_CELL:
        return T_TABLE_BIG;
    case T_KEYS_CELL:
        return T_KEYS;
    case T_KEY_CELL:
        return T_TABLE_KEY;
    default:
        return T_VOID;
    }
}


/* Resolve a verified table SSA copy to its original owner identity. module/value
 * are borrowed and already passed dominance/type verification. Return the root
 * SSA index; the bounded walk never allocates or inspects runtime heap pointers. */
static int lease_owner(const FirModule *module, int value)
{
    int remaining = module->value_count;
    while (remaining-- > 0)
    {
        const FirInstruction *definition = &module->instructions[module->values[value].definition];
        if (definition->op != O_COPY)
        {
            break;
        }
        value = definition->a;
    }
    return value;
}


/* Update one reference-cell initialization vector using a verified instruction.
 * indices maps SSA cells to compact state bytes; state is caller-owned. check
 * enables load diagnostics in error/capacity. Return zero only for an unsafe
 * load. No VM object, allocator callback or runtime reference count is touched. */
static int reference_step(
    const FirInstruction *in, const int *indices, unsigned char *state, int check, char *error, size_t capacity)
{
    int cell = -1;
    if (in->op == O_REF_NIL)
    {
        state[indices[in->result]] = 0;
    }
    else if (in->op == O_REF_STORE)
    {
        cell = indices[in->a];
        if (cell >= 0)
        {
            state[cell] = 1;
        }
    }
    else if (check && in->op == O_REF_LOAD)
    {
        cell = indices[in->a];
        if (cell >= 0 && !state[cell])
        {
            return fail(error, capacity, "line %d: reference cell read before initialization", in->line);
        }
    }
    return 1;
}


/* Prove a store on every normal path to each load of a nil-created cell.
 * module/first/last/edge are borrowed verified CFG inputs; error/capacity receive
 * diagnostics. Return one after a descending must-analysis fixed point and a
 * separate ordered load check. Entry starts empty, other states start at top;
 * intersections handle joins/backedges and each ref.nil kills previous writes.
 * Own and free all temporary vectors on every path. No source-only facts or VM
 * heap pointers are trusted by this verifier, including for hand-authored FIR. */
static int reference_init_flow(const FirModule *module,
                               const int *first,
                               const int *last,
                               unsigned char edge[FIR_BLOCKS][FIR_BLOCKS],
                               char *error,
                               size_t capacity)
{
    int indices[FIR_LIMIT];
    unsigned char state[FIR_LIMIT];
    unsigned char *incoming = NULL;
    unsigned char *outgoing = NULL;
    int cells = 0;
    int index;
    int block;
    int changed;
    int ok = 0;
    size_t bytes;
    memset(indices, -1, sizeof(indices));
    for (index = 0; index < module->count; index++)
    {
        const FirInstruction *in = &module->instructions[index];
        if (!in->removed && in->op == O_REF_NIL)
        {
            indices[in->result] = cells++;
        }
    }
    if (!cells)
    {
        return 1;
    }
    bytes = (size_t)module->block_count * (size_t)cells;
    incoming = malloc(bytes);
    outgoing = malloc(bytes);
    if (!incoming || !outgoing)
    {
        fail(error, capacity, "reference initialization workspace allocation failed");
        goto done;
    }
    memset(incoming, 1, bytes);
    memset(outgoing, 1, bytes);
    do
    {
        changed = 0;
        for (block = 0; block < module->block_count; block++)
        {
            int predecessor;
            int found = 0;
            unsigned char *input = incoming + (size_t)block * cells;
            unsigned char *output = outgoing + (size_t)block * cells;
            memset(state, 1, (size_t)cells);
            if (block != module->instructions[0].block)
            {
                for (predecessor = 0; predecessor < module->block_count; predecessor++)
                {
                    if (edge[predecessor][block])
                    {
                        int cell;
                        found = 1;
                        for (cell = 0; cell < cells; cell++)
                        {
                            state[cell] &= outgoing[(size_t)predecessor * cells + cell];
                        }
                    }
                }
            }
            if (!found)
            {
                memset(state, 0, (size_t)cells);
            }
            memcpy(input, state, (size_t)cells);
            for (index = first[block]; index <= last[block]; index++)
            {
                const FirInstruction *in = &module->instructions[index];
                if (!in->removed)
                {
                    reference_step(in, indices, state, 0, error, capacity);
                }
            }
            if (memcmp(output, state, (size_t)cells))
            {
                memcpy(output, state, (size_t)cells);
                changed = 1;
            }
        }
    } while (changed);
    for (block = 0; block < module->block_count; block++)
    {
        memcpy(state, incoming + (size_t)block * cells, (size_t)cells);
        for (index = first[block]; index <= last[block]; index++)
        {
            const FirInstruction *in = &module->instructions[index];
            if (!in->removed && !reference_step(in, indices, state, 1, error, capacity))
            {
                goto done;
            }
        }
    }
    ok = 1;
done:
    free(incoming);
    free(outgoing);
    return ok;
}


/* Validate retained ownership on every normal CFG path of a verified module.
 * first/last and edge are borrowed validated block metadata. Each known block
 * has one exact incoming owner/depth vector; disagreeing joins/backedges fail.
 * Return zero with error/cap diagnostic on invalid flow or workspace exhaustion.
 * Temporary vectors are private C storage, freed on every path; no VM executes. */
static int lease_flow(const FirModule *module,
                      const int *first,
                      const int *last,
                      unsigned char edge[FIR_BLOCKS][FIR_BLOCKS],
                      char *error,
                      size_t cap)
{
    unsigned *incoming;
    unsigned depth[FIR_LIMIT] = {0};       /* Current block's canonical owner recursion counts. */
    unsigned char known[FIR_BLOCKS] = {0}; /* Blocks enqueued exactly once. */
    int queue[FIR_BLOCKS];                 /* FIFO of validated block IDs. */
    int head = 0;
    int tail = 0;
    int i;
    int result = 0;
    int has_leases = 0;
    size_t width = (size_t)module->value_count;
    for (i = 0; i < module->count; i++)
    {
        const FirInstruction *in = &module->instructions[i];
        if (!in->removed && (in->op == O_TABLE_LOCK || in->op == O_TABLE_UNLOCK))
        {
            has_leases = 1;
            break;
        }
    }
    if (!has_leases)
    {
        return 1;
    }
    incoming = calloc((size_t)module->block_count * width, sizeof(*incoming));
    if (!incoming)
    {
        return fail(error, cap, "cannot allocate table lease flow workspace");
    }
    queue[tail++] = module->instructions[0].block;
    known[queue[0]] = 1;
    while (head < tail)
    {
        int block = queue[head++];
        int next;
        memcpy(depth, incoming + (size_t)block * width, width * sizeof(*depth));
        for (i = first[block]; i <= last[block]; i++)
        {
            const FirInstruction *in = &module->instructions[i];
            if (in->removed)
            {
                continue;
            }
            if (in->op == O_TABLE_LOCK || in->op == O_TABLE_UNLOCK)
            {
                int owner = lease_owner(module, in->a);
                if (in->op == O_TABLE_LOCK)
                {
                    depth[owner]++;
                }
                else if (!depth[owner])
                {
                    fail(error, cap, "line %d: table unlock without matching lock", in->line);
                    goto done;
                }
                else
                {
                    depth[owner]--;
                }
            }
            if (in->op == O_RETURN)
            {
                int owner;
                for (owner = 0; owner < module->value_count; owner++)
                {
                    if (depth[owner])
                    {
                        fail(error, cap, "line %d: return with retained table ownership", in->line);
                        goto done;
                    }
                }
            }
        }
        for (next = 0; next < module->block_count; next++)
        {
            unsigned *state = incoming + (size_t)next * width;
            if (!edge[block][next])
            {
                continue;
            }
            if (known[next])
            {
                if (memcmp(state, depth, width * sizeof(*depth)))
                {
                    fail(error,
                         cap,
                         "block %s: inconsistent table ownership at join/backedge",
                         module->blocks[next].name);
                    goto done;
                }
            }
            else
            {
                memcpy(state, depth, width * sizeof(*depth));
                known[next] = 1;
                queue[tail++] = next;
            }
        }
    }
    result = 1;
done:
    free(incoming);
    return result;
}


/* EN: Count one bounded borrowed argument chain. Reject broken links.
 * RU: Подсчитать аргументы ограниченной заимствованной цепочки с проверкой звеньев. */
