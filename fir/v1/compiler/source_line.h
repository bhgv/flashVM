/* Copyright (c) 2026 bhgv
 * EN: Read compiler-owned source marks shared by the two Flash code generators.
 * RU: Читать служебные позиции исходника для обоих генераторов кода Flash.
 */
#ifndef FIR_SOURCE_LINE_H
#define FIR_SOURCE_LINE_H
#include "fir.h"
#include "../../../common/debug/avm1_source.h"
#include <string.h>

/* EN: Return one for a source mark, zero for an instruction, or -1 for an invalid mark.
 * RU: Вернуть один для метки, ноль для инструкции, либо -1 для неверной метки. */
static int fir_source_line(const FirModule *module, const FirInstruction *instruction, unsigned *out)
{
    if (instruction->op != O_STRING || instruction->result < 0 ||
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
    *out = line;
    return 1;
}
#endif
