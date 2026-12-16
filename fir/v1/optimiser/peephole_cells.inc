/* Copyright (c) 2026 bhgv
 * EN: Simplify accesses to verified private scalar cells.
 * RU: Упростить обращения к проверенным закрытым скалярным ячейкам.
 */


/* EN: Mark verified scalar cells exposed through a typed Ref in module.
 * RU: Отметить скалярные ячейки module, доступные через типизированный Ref. */
static void escaped_scalar_cells(const FirModule *module, unsigned char *escaped)
{
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *in = &module->instructions[i];
        if (!in->removed && in->op == O_ABC_TYPED_LOCAL_REF)
        {
            escaped[in->a] = 1;
        }
    }
}


/* Fold loads of private scalar cells with one dominating constant store.
 * module is borrowed and already verified. Return whether copied instructions
 * changed. The unique store must share the cell definition's block; same-block
 * reads before it keep zero-initialization semantics. Other blocks inherit that
 * store by cell dominance. Only immutable literal payloads qualify, so cycles
 * cannot expose a later reuse of a mutable SSA slot. Reference cells stay intact.
 * RU: В заимствованном проверенном module свернуть чтения приватной ячейки
 * с единственной доминирующей записью литерала. Вернуть признак изменения. */
static int fold_constant_cell_loads(FirModule *module)
{
    int changed = 0;
    unsigned char escaped[FIR_LIMIT] = {0};
    escaped_scalar_cells(module, escaped);
    int index;
    for (index = 0; index < module->count; index++)
    {
        FirInstruction *load = &module->instructions[index];
        FirInstruction *definition;
        FirInstruction *store = NULL;
        int store_index = -1;
        int stores = 0;
        int scan;
        FirOp operation;
        if (load->removed || (load->op != O_BIG_LOAD && load->op != O_BOOL_LOAD) || escaped[load->a])
        {
            continue;
        }
        definition = &module->instructions[module->values[load->a].definition];
        operation = load->op == O_BIG_LOAD ? O_BIG_STORE : O_BOOL_STORE;
        for (scan = 0; scan < module->count; scan++)
        {
            FirInstruction *candidate = &module->instructions[scan];
            if (!candidate->removed && candidate->op == operation && candidate->a == load->a)
            {
                store = candidate;
                store_index = scan;
                stores++;
            }
        }
        if (stores == 1 && store->block == definition->block && (load->block != store->block || index > store_index))
        {
            FirInstruction *value = &module->instructions[module->values[store->b].definition];
            if (value->op == (load->op == O_BIG_LOAD ? O_I64 : O_BOOL))
            {
                load->op = O_COPY;
                load->a = store->b;
                load->b = -1;
                changed = 1;
            }
        }
    }
    return changed;
}


/* Forward private scalar loads from the latest same-block store or load.
 * module is borrowed and verified; exclude slots shared through an ABC Ref.
 * Return whether loads became copies, retaining every constructor/store. Reset
 * facts at block boundaries and unmodelled writes/suspensions; typed scalar
 * writes update only their exact cell. Never forward reference owners, table
 * elements or across backedges. No VM allocation, wait or native pointer occurs.
 * RU: В проверенном module заменить чтение приватного скаляра значением
 * последней записи или чтения в том же блоке. Вернуть признак изменения. */
static int forward_scalar_loads(FirModule *module)
{
    int known[FIR_LIMIT]; /* Payload SSA IDs, -1 until this block establishes a value. */
    unsigned char escaped[FIR_LIMIT] = {0}; /* Cells observed and changed through Ref. */
    int block = -1;       /* Current linear basic block; facts never cross an edge. */
    int changed = 0;
    int index;
    escaped_scalar_cells(module, escaped);
    for (index = 0; index < module->count; index++)
    {
        FirInstruction *in = &module->instructions[index];
        if (in->removed)
        {
            continue;
        }
        if (in->block != block)
        {
            memset(known, -1, sizeof(known));
            block = in->block;
        }
        if (in->op == O_I32_LOCAL || in->op == O_F64_LOCAL || in->op == O_BIG_LOCAL || in->op == O_BOOL_LOCAL)
        {
            known[in->result] = -1;
        }
        else if (in->op == O_I32_STORE || in->op == O_F64_STORE || in->op == O_BIG_STORE || in->op == O_BOOL_STORE)
        {
            known[in->a] = in->b;
        }
        else if (in->op == O_I32_LOAD || in->op == O_F64_LOAD || in->op == O_BIG_LOAD || in->op == O_BOOL_LOAD)
        {
            int cell = in->a;
            if (escaped[cell])
            {
                continue;
            }
            if (known[cell] >= 0)
            {
                in->op = O_COPY;
                in->a = known[cell];
                in->b = -1;
                changed = 1;
            }
            else
            {
                known[cell] = in->result;
            }
        }
        else if (fir_effects(in->op) & (FIR_WRITES_MEMORY | FIR_MAY_SUSPEND))
        {
            memset(known, -1, sizeof(known));
        }
    }
    return changed;
}


/* Remove scalar writes overwritten before observation in the same block.
 * module is borrowed and verified; preserve slots shared through an ABC Ref.
 * Return whether stores were retired. Walk backward, tracking the next write
 * to each exact cell. Loads/constructors end that cell's proof, and unrelated
 * writes, suspension or possible exceptions end all proofs. Never remove the
 * final store, debugger-visible stores, reference publication or a payload's
 * own side effects. No runtime memory, ownership, wait or cross-block inference
 * is involved.
 * RU: Удалить из проверенного module записи скаляров, перекрытые в том же
 * блоке. Сохранить итоговые записи и значения, доступные отладчику. Вернуть
 * признак изменения. */
static int remove_overwritten_scalar_stores(FirModule *module)
{
    unsigned char named[FIR_LIMIT] = {0}; /* Source points can observe named cells between stores. */
    unsigned char overwritten[FIR_LIMIT]; /* A later unobserved write exists for this cell. */
    int block = -1;                       /* Facts are confined to one basic block. */
    int changed = 0;
    int index;
    escaped_scalar_cells(module, named);
    for (index = 0; index < module->count; ++index)
    {
        const FirInstruction *in = &module->instructions[index];
        if (!in->removed && in->op == O_ABC_DEBUG_LOCAL)
        {
            named[in->a] = 1;
        }
    }
    for (index = module->count - 1; index >= 0; index--)
    {
        FirInstruction *in = &module->instructions[index];
        if (in->removed)
        {
            continue;
        }
        if (in->block != block)
        {
            memset(overwritten, 0, sizeof(overwritten));
            block = in->block;
        }
        if (in->op == O_I32_STORE || in->op == O_F64_STORE || in->op == O_BIG_STORE || in->op == O_BOOL_STORE)
        {
            if (overwritten[in->a] && !named[in->a])
            {
                in->removed = 1;
                changed = 1;
            }
            overwritten[in->a] = 1;
        }
        else if (in->op == O_I32_LOAD || in->op == O_F64_LOAD || in->op == O_BIG_LOAD || in->op == O_BOOL_LOAD)
        {
            overwritten[in->a] = 0;
        }
        else if (in->op == O_I32_LOCAL || in->op == O_F64_LOCAL || in->op == O_BIG_LOCAL || in->op == O_BOOL_LOCAL)
        {
            overwritten[in->result] = 0;
        }
        else if (fir_effects(in->op) & (FIR_WRITES_MEMORY | FIR_MAY_SUSPEND | FIR_MAY_THROW))
        {
            memset(overwritten, 0, sizeof(overwritten));
        }
    }
    return changed;
}
