/* Copyright (c) 2026 bhgv
 * EN: Encode source names for existing AS3 frame cells.
 * RU: Закодировать исходные имена существующих ячеек кадра AS3.
 */


enum
{
    ABC_DEBUG_REF_LOCAL = 0x465652U /* Extra field for compiler-managed Ref registers. / Признак регистра, хранящего Ref. */
};


/* EN: Record the name of the verified cell in ins for Debug. ABC encodes
 * local registers 1 to 256 as zero-based bytes, so higher cells are omitted.
 * RU: Записать в Debug имя проверенной ячейки из ins. ABC кодирует регистры
 * с 1 по 256 байтом от нуля, поэтому старшие ячейки пропускаются. */
static void debug_local(FirAbcProgram *program, const FirInstruction *ins)
{
    const unsigned slot = fir_abc_local_start(program) + (unsigned)ins->a - 1U;
    if (program->source_file && slot <= UINT8_MAX)
    {
        fir_abc_byte(&program->code, ABC_DEBUG);
        fir_abc_byte(&program->code, 1U);
        fir_abc_uint(&program->code, fir_abc_string(program, ins->text));
        fir_abc_byte(&program->code, slot);
        fir_abc_uint(&program->code, program->shared_local[ins->a] ? ABC_DEBUG_REF_LOCAL : 0U);
    }
}
