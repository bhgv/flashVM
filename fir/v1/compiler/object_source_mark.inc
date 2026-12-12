/* Copyright (c) 2026 bhgv
 * EN: Lower one compiler-owned source mark to an inert AVM1 Push/Pop pair.
 * RU: Понижать служебную метку исходника в нейтральную пару Push/Pop AVM1.
 */

#include "source_line.h"

/* EN: Return one for a mark, zero for an ordinary instruction and -1 for a
 * malformed mark. Debug compilation owns these reserved FIR temporary names.
 * RU: Вернуть один для метки, ноль для обычной инструкции и -1 для ошибочной
 * метки. Имена этих временных значений зарезервированы отладочной сборкой. */
static int source_mark(Bytes *actions, const FirModule *module, const FirInstruction *instruction)
{
    unsigned line = 0;
    const int marked = actions->source_unit ? fir_source_line(module, instruction, &line) : 0;
    if (marked <= 0)
    {
        return marked;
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
