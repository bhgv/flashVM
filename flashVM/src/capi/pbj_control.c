/* Copyright (c) 2026 bhgv
 * EN: Historical PBJ IF/SELECT register-bank validation independent of execution.
 * RU: Историческая проверка банков PBJ IF/SELECT независимо от выполнения.
 */
#include "flashvm/pbj.h"


/* EN/RU: See flashvm/pbj.h. / См. flashvm/pbj.h. */
FVM_Result fvm_pbj_validate_control_banks(const FVM_Pbj *program)
{
    FVM_PbjRecord record;
    FVM_Result status;
    size_t i;
    size_t count;
    unsigned int bank;

    if (program == NULL) {
        return FVM_INVALID_ARGUMENT;
    }
    count = fvm_pbj_record_count(program);
    for (i = 0; i < count; ++i) {
        status = fvm_pbj_record(program, i, &record);
        if (status != FVM_OK) {
            return status;
        }
        if (record.opcode == FVM_PBJ_OP_IF) {
            if (record.size != 8 || !(record.bytes[5] & 0x80U)) {
                return FVM_INVALID_ARGUMENT;
            }
        } else if (record.opcode == FVM_PBJ_OP_SELECT) {
            if (record.size != 16 || !(record.bytes[5] & 0x80U)) {
                return FVM_INVALID_ARGUMENT;
            }
            bank = record.bytes[2] & 0x80U;
            if ((record.bytes[9] & 0x80U) != bank ||
                (record.bytes[13] & 0x80U) != bank) {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    return FVM_OK;
}
