/* Copyright (c) 2026 bhgv
 * EN: Historical PBJ IF/SELECT register-bank validation independent of execution.
 * RU: Историческая проверка банков PBJ IF/SELECT независимо от выполнения.
 */
#include "pbj_private.h"


/* EN: Inspect only register bank bits of a complete record. Other record
 * and lane semantics remain the responsibility of the numeric plan.
 * RU: Проверить только биты банков полной записи. Остальная семантика
 * записи и каналов остаётся ответственностью числового плана. */
FVM_Result fvm_pbj_control_record(const FVM_PbjRecord *record)
{
    unsigned int bank;

    if (record->opcode == FVM_PBJ_OP_IF) {
        if (record->size != 8 || !(record->bytes[5] & 0x80U)) {
            return FVM_INVALID_ARGUMENT;
        }
    } else if (record->opcode == FVM_PBJ_OP_SELECT) {
        if (record->size != 16 || !(record->bytes[5] & 0x80U)) {
            return FVM_INVALID_ARGUMENT;
        }
        bank = record->bytes[2] & 0x80U;
        if ((record->bytes[9] & 0x80U) != bank ||
            (record->bytes[13] & 0x80U) != bank) {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* EN/RU: See flashvm/pbj.h. / См. flashvm/pbj.h. */
FVM_Result fvm_pbj_validate_control_banks(const FVM_Pbj *program)
{
    return program ? program->summary.control_status : FVM_INVALID_ARGUMENT;
}
