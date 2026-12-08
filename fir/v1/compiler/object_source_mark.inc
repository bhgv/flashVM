/* Copyright (c) 2026 bhgv
 * EN: Lower one compiler-owned source mark to an inert AVM1 Push/Pop pair.
 * RU: Понижать служебную метку исходника в нейтральную пару Push/Pop AVM1.
 */

/* EN: Return one for a mark, zero for an ordinary instruction and -1 for a
 * malformed mark. Debug compilation owns these reserved FIR temporary names.
 * RU: Вернуть один для метки, ноль для обычной инструкции и -1 для ошибочной
 * метки. Имена этих временных значений зарезервированы отладочной сборкой. */
static int source_mark(Bytes *actions, const FirModule *module, const FirInstruction *instruction)
{
    if (!actions->source_unit || instruction->op != O_STRING || instruction->result < 0 ||
        strncmp(module->values[instruction->result].name, FVM_FIR_SOURCE_VALUE, sizeof(FVM_FIR_SOURCE_VALUE) - 1))
    {
        return 0;
    }
    const char *at = instruction->text;
    unsigned line = 0;
    while (*at >= '0' && *at <= '9' && line <= FVM_AVM1_SOURCE_LINE_MAX)
    {
        line = line * 10 + (unsigned)(*at++ - '0');
    }
    if (*at || !line || line > FVM_AVM1_SOURCE_LINE_MAX)
    {
        return -1;
    }
    char mark[FVM_AVM1_SOURCE_MARK_MAX];
    int size = snprintf(mark, sizeof(mark), FVM_AVM1_SOURCE_MARK "%u:%u:%u",
        actions->source_unit, line, ++actions->source_ordinal);
    if (size < 0 || (size_t)size >= sizeof(mark))
    {
        return -1;
    }
    text(actions, mark);
    byte(actions, FVM_AVM1_SOURCE_POP);
    return 1;
}
