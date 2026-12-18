/* Copyright (c) 2026 bhgv
 * EN: Allocate live AS3 local cells and encode their typed activation traits.
 * RU: Выделять живые ячейки AS3 и кодировать типизированные слоты активации.
 */


/* EN: Form the private storage spelling for a verified positive slot ID.
 * RU: Сформировать внутреннее имя хранения для проверенного номера слота. */
static void capture_name(unsigned slot, char name[FIR_TEXT])
{
    snprintf(name, FIR_TEXT, "__fir_ref_%u", slot);
}


/* EN: Stage the per-body marker and trait for each distinct local shared as a Ref.
 * RU: Подготовить отметку и описание слота тела для каждой локальной переменной с Ref. */
static int prepare_local_refs(FirAbcProgram *program, const FirModule *module)
{
    const FirInstruction *declarations[FIR_LIMIT] = {0};
    memset(program->shared_local, 0, sizeof(program->shared_local));
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *ins = &module->instructions[i];
        if (!ins->removed && ins->op == O_ABC_CAPTURE_REF)
        {
            if (!program->closure_body)
            {
                return 0;
            }
            program->shared_local[ins->result] = ABC_WILDCARD_LOCAL_REF;
            continue;
        }
        if (ins->removed || (ins->op != O_ABC_LOCAL_REF && ins->op != O_ABC_TYPED_LOCAL_REF))
        {
            continue;
        }
        const FirInstruction *prior = declarations[ins->a];
        if (prior)
        {
            if (prior->op != ins->op || strcmp(prior->text, ins->text))
            {
                return 0;
            }
            continue;
        }
        declarations[ins->a] = ins;
        const FirOp producer = module->instructions[module->values[ins->a].definition].op;
        if (ins->op == O_ABC_LOCAL_REF || producer == O_ABC_CAPTURE_REF)
        {
            program->shared_local[ins->a] = ABC_WILDCARD_LOCAL_REF;
            continue;
        }
        if (program->initializing_slot ||
            (producer != O_AS_LOCAL && producer != O_F64_LOCAL && producer != O_BOOL_LOCAL))
        {
            return 0;
        }
        const unsigned slot = ++program->tables.trait_count;
        program->shared_local[ins->a] = slot;
        char name[FIR_TEXT];
        capture_name(slot, name);
        FirAbcBuffer *traits = &program->tables.traits;
        fir_abc_uint(traits, fir_abc_qname(program, name));
        fir_abc_byte(traits, 0); /* Trait_Slot. / Объявление слота. */
        fir_abc_uint(traits, slot);
        fir_abc_uint(traits, fir_abc_qname(program, ins->text));
        fir_abc_uint(traits, 0); /* Declaration supplies an implicit default. / Неявное умолчание. */
    }
    return !program->tables.traits.failed;
}


/* EN: Push the initialized local value or the Ref retaining its mutable storage.
 * RU: Поместить на стек начальное значение либо Ref, удерживающий изменяемое хранилище. */
static void lower_local(FirAbcProgram *program, const FirInstruction *ins)
{
    FirAbcBuffer *code = &program->code;
    const unsigned slot = program->shared_local[ins->result];
    if (slot && slot != ABC_WILDCARD_LOCAL_REF)
    {
        fir_abc_operand(code, ABC_LOAD, program->capture_register);
    }
    else if (slot)
    {
        fir_abc_operand(code, ABC_GET_LEX, fir_abc_qname(program, "flashvm.Ref"));
    }
    if (ins->op == O_AS_LOCAL)
    {
        local(program, ABC_LOAD, ins->a);
    }
    else if (ins->op == O_F64_LOCAL)
    {
        real(program, 0);
    }
    else
    {
        fir_abc_byte(code, ABC_FALSE);
    }
    if (slot == ABC_WILDCARD_LOCAL_REF)
    {
        fir_abc_operand(code, ABC_CONSTRUCT, 1);
    }
    else if (slot)
    {
        char name[FIR_TEXT];
        capture_name(slot, name);
        fir_abc_operand(code, ABC_SET_SLOT, slot);
        fir_abc_operand(code, ABC_GET_LEX, fir_abc_qname(program, "flashvm.Ref"));
        fir_abc_operand(code, ABC_LOAD, program->capture_register);
        fir_abc_operand(code, ABC_STRING, fir_abc_string(program, name));
        fir_abc_operand(code, ABC_CONSTRUCT, 2);
    }
}
