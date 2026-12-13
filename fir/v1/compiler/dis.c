/* Copyright (c) 2026 bhgv
 * EN: Verify FIR 1.0 and dispatch native lowering to the shared NC64 linker.
 * RU: Проверка FIR 1.0 и выбор перевода в общий линкер NC64. */
#include "nc64/image.h"
#include <string.h>


/* EN: Choose the rooted layout when verified IR uses table operations or String roots.
 * RU: Выбрать ссылочную раскладку, когда проверенный FIR использует таблицы или строки. */
static int uses_rooted_layout(const FirModule *module)
{
    int index;
    for (index = 0; index < module->count; index++)
    {
        const FirInstruction *in = &module->instructions[index];
        if (!in->removed &&
            (((in->op >= O_TABLE_NEW && in->op <= O_TO_TEXT) &&
              !(in->op == O_TO_BIG && (module->values[in->a].type == T_I64 || module->values[in->a].type == T_I32 ||
                                       module->values[in->a].type == T_BOOL))) ||
             (in->op >= O_TABLE_COUNT && in->op <= O_TABLE_DELETE) ||
             (in->op >= O_TABLE_RANGE && in->op <= O_REF_NIL) || (in->op >= O_STRING_LEN && in->op <= O_STRING_SLICE) ||
             in->op == O_STRING_CONCAT || in->op == O_STRING_EQ || in->op == O_STRING_LT ||
             (module->source_semantics == FIR_LIMBO_TABLES && in->type == T_STRING) ||
             (in->type >= T_TABLE_BIG && in->type != T_BOOL_SLOT && in->type != T_I32_SLOT && in->type != T_F64_SLOT)))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Link one caller-owned module to output. Verification, coverage and relocation
 * failures preserve the stream. An I/O failure may leave an output prefix.
 * RU: Слинковать модуль в output. Ошибки проверки, покрытия и релокаций сохраняют
 * прежний вывод. Ошибка записи может оставить префикс результата. */
int fir_dis(FILE *output, FirModule *module, char *error, size_t capacity)
{
    if (!error)
    {
        capacity = 0;
    }
    if (!output || !module)
    {
        snprintf(error, capacity, "invalid Dis backend arguments");
        return 0;
    }
    if (!fir_verify(module, error, capacity))
    {
        return 0;
    }
    if (module->avm1_frame || module->source_semantics == FIR_ABC_PROJECT)
    {
        snprintf(error, capacity, "ActionScript method entries cannot target Dis");
        return 0;
    }
    if (strlen(module->module) >= 128)
    {
        snprintf(error, capacity, "Dis module name exceeds the loader's 127-byte limit");
        return 0;
    }
    if (uses_rooted_layout(module))
    {
        return dis_table(output, module, error, capacity);
    }
    return dis_scalar(output, module, error, capacity);
}
