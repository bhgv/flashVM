/* Copyright (c) 2026 bhgv
 * EN: Compile bounded structured PBJ branches and scalar conditional selection.
 * RU: Компиляция ограниченных структурных переходов PBJ и условного выбора скаляра.
 */
#include <stdlib.h>
#include <string.h>
#include "pbj_float_private.h"


/* EN: Snapshots of pre-IF state and completed true branch for both banks.
 * RU: Снимки состояния перед IF и завершённой истинной ветви обоих банков. */
struct PbjfFlowFrame {
    unsigned char before_float[FVM_PBJ_FLOAT_REGISTERS]; /* EN: Pre-IF float; RU: float до IF. */
    unsigned char before_int[FVM_PBJ_FLOAT_REGISTERS];   /* EN: Pre-IF int; RU: int до IF. */
    unsigned char then_float[FVM_PBJ_FLOAT_REGISTERS];   /* EN: True float; RU: float при истине. */
    unsigned char then_int[FVM_PBJ_FLOAT_REGISTERS];     /* EN: True int; RU: int при истине. */
    size_t if_pc;                /* EN: Index of IF; RU: индекс IF. */
    size_t else_pc;              /* EN: Index of ELSE; RU: индекс ELSE. */
    int seen_else;               /* EN: ELSE occurred; RU: встретили ELSE. */
};


/* EN: Decode a two-byte little-endian register word.
 * RU: Декодировать двухбайтовое слово регистра little-endian. */
static unsigned int word(const unsigned char *bytes)
{
    return (unsigned int)bytes[0] | ((unsigned int)bytes[1] << 8);
}


/* EN: Validate a one-lane source descriptor against the requested bank.
 * RU: Проверить описание одноканального источника указанного банка. */
static FVM_Result scalar(const unsigned char *bytes, int integer,
    const unsigned char *initialized, PbjfCell *cell)
{
    unsigned int reg;
    unsigned int lane;

    reg = word(bytes);
    lane = bytes[2] >> 6;
    if (((reg & PBJF_INTEGER_BANK) != 0) != integer || bytes[3] != 0) {
        return FVM_UNSUPPORTED;
    }
    reg &= ~PBJF_INTEGER_BANK;
    if (reg >= FVM_PBJ_FLOAT_REGISTERS) {
        return FVM_UNSUPPORTED;
    }
    if ((initialized[reg] & (PBJF_MASK_R >> lane)) == 0) {
        return FVM_INVALID_ARGUMENT;
    }
    cell->reg = (unsigned short)reg;
    cell->lane = (unsigned char)lane;
    return FVM_OK;
}


/* EN: Open IF: validate condition, allocate snapshots lazily and save both banks.
 * RU: Открыть IF: проверить условие, лениво выделить снимки и сохранить оба банка. */
static FVM_Result open_if(const unsigned char *bytes, PbjfFlow *flow,
    const unsigned char *initialized, const unsigned char *int_initialized, PbjfOp *op,
    size_t pc)
{
    PbjfFlowFrame *frame;
    FVM_Result result;

    if (bytes[1] != 0 || bytes[2] != 0 || bytes[3] != 0 ||
        flow->depth >= FVM_PBJ_MAX_NESTING) {
        return FVM_UNSUPPORTED;
    }
    result = scalar(bytes + 4, 1, int_initialized, &op->condition);
    if (result != FVM_OK) {
        return result;
    }
    if (flow->frames == NULL) {
        flow->frames = (PbjfFlowFrame *)malloc(FVM_PBJ_MAX_NESTING * sizeof(*flow->frames));
        if (flow->frames == NULL) {
            return FVM_OUT_OF_MEMORY;
        }
    }
    frame = &flow->frames[flow->depth++];
    frame->if_pc = pc;
    frame->seen_else = 0;
    memcpy(frame->before_float, initialized, sizeof(frame->before_float));
    memcpy(frame->before_int, int_initialized, sizeof(frame->before_int));
    return FVM_OK;
}


/* EN: Require zero reserved bytes for ELSE and ENDIF records.
 * RU: Требовать нулевые зарезервированные байты записей ELSE и ENDIF. */
static int padding(const unsigned char *bytes)
{
    unsigned int i;

    for (i = 1; i < 8; ++i) {
        if (bytes[i] != 0) {
            return 0;
        }
    }
    return 1;
}


/* EN: Compile one structured record, modifying only forward PC and assignment masks.
 * RU: Скомпилировать одну структурную запись, меняя лишь прямой PC и маски инициализации. */
FVM_Result pbjf_flow_control(const FVM_PbjRecord *record, PbjfFlow *flow,
    unsigned char *initialized, unsigned char *int_initialized, PbjfOp *ops, size_t pc)
{
    PbjfFlowFrame *frame;
    PbjfOp *op;
    const unsigned char *join_float;
    const unsigned char *join_int;
    unsigned int i;

    if (record->size != 8 || pc >= FVM_PBJ_FLOAT_OPERATIONS) {
        return FVM_INVALID_ARGUMENT;
    }
    op = &ops[pc];
    op->opcode = (unsigned char)record->opcode;
    if (record->opcode == FVM_PBJ_OP_IF) {
        return open_if(record->bytes, flow, initialized, int_initialized, op, pc);
    }
    if (flow->depth == 0 || !padding(record->bytes)) {
        return FVM_INVALID_ARGUMENT;
    }
    frame = &flow->frames[flow->depth - 1];
    if (record->opcode == FVM_PBJ_OP_ELSE) {
        if (frame->seen_else) {
            return FVM_INVALID_ARGUMENT;
        }
        frame->seen_else = 1;
        frame->else_pc = pc;
        ops[frame->if_pc].branch_target = (unsigned short)(pc + 1);
        memcpy(frame->then_float, initialized, sizeof(frame->then_float));
        memcpy(frame->then_int, int_initialized, sizeof(frame->then_int));
        memcpy(initialized, frame->before_float, sizeof(frame->before_float));
        memcpy(int_initialized, frame->before_int, sizeof(frame->before_int));
        return FVM_OK;
    }
    if (record->opcode != FVM_PBJ_OP_ENDIF) {
        return FVM_UNSUPPORTED;
    }
    if (frame->seen_else) {
        ops[frame->else_pc].branch_target = (unsigned short)(pc + 1);
        join_float = frame->then_float;
        join_int = frame->then_int;
    } else {
        ops[frame->if_pc].branch_target = (unsigned short)(pc + 1);
        join_float = frame->before_float;
        join_int = frame->before_int;
    }
    /* EN: Only channels written on every incoming path are definitely assigned.
     * RU: Определённо инициализированы лишь каналы, записанные на всех путях. */
    for (i = 0; i < FVM_PBJ_FLOAT_REGISTERS; ++i) {
        initialized[i] &= join_float[i];
        int_initialized[i] &= join_int[i];
    }
    --flow->depth;
    return FVM_OK;
}


/* EN: Release compilation-only storage; no state is retained by execution.
 * RU: Освободить память компиляции; исполнитель не хранит эти состояния. */
void pbjf_flow_destroy(PbjfFlow *flow)
{
    free(flow->frames);
    flow->frames = NULL;
    flow->depth = 0;
}


/* EN: Decode scalar SELECT: condition in int bank, both choices in destination
 * bank, reserved padding zero and exact definite assignment for both choices.
 * RU: Декодировать SELECT: условие в int-банке, оба выбора в банке назначения,
 * заполнение нулевое и определённая инициализация обоих вариантов. */
FVM_Result pbjf_decode_select(const FVM_PbjRecord *record, unsigned char *initialized,
    unsigned char *int_initialized, PbjfOp *op)
{
    const unsigned char *bytes = record->bytes;
    unsigned char *bank;
    unsigned int reg;
    unsigned int mask;
    int integer;
    PbjfCell first;
    FVM_Result result;

    if (record->size != 16 || record->opcode != FVM_PBJ_OP_SELECT) {
        return FVM_INVALID_ARGUMENT;
    }
    reg = word(bytes + 1);
    integer = (reg & PBJF_INTEGER_BANK) != 0;
    reg &= ~PBJF_INTEGER_BANK;
    mask = bytes[3] >> 4;
    if (reg >= FVM_PBJ_FLOAT_REGISTERS || !mask || (bytes[3] & 15U) != 0) {
        return FVM_UNSUPPORTED;
    }
    bank = integer ? int_initialized : initialized;
    result = scalar(bytes + 4, 1, int_initialized, &op->condition);
    if (result == FVM_OK) {
        result = scalar(bytes + 8, integer, bank, &first);
    }
    if (result == FVM_OK) {
        result = scalar(bytes + 12, integer, bank, &op->alternative);
    }
    if (result != FVM_OK) {
        return result;
    }
    op->opcode = FVM_PBJ_OP_SELECT;
    op->dst = (unsigned short)reg;
    op->count = (unsigned char)pbjf_lanes(mask, op->dst_lane);
    op->bank_mode = (unsigned char)(integer ? PBJF_DST_INT : 0);
    op->src = first.reg;
    op->src_lane[0] = first.lane;
    bank[reg] |= (unsigned char)mask;
    return FVM_OK;
}


/* EN: Select uses equality to one (unlike IF's nonzero condition).
 * The scalar result broadcasts and is captured before touching aliased lanes.
 * RU: SELECT проверяет равенство единице (в отличие от IF с ненулём).
 * Скаляр размножается и сохраняется до записи совмещённых каналов. */
void pbjf_execute_select(const PbjfOp *op, float registers[][PBJF_LANES],
    long integers[][PBJF_LANES])
{
    unsigned int reg;
    unsigned int lane;
    unsigned int i;
    long ivalue;
    float fvalue;

    if (integers[op->condition.reg][op->condition.lane] == 1) {
        reg = op->src;
        lane = op->src_lane[0];
    } else {
        reg = op->alternative.reg;
        lane = op->alternative.lane;
    }
    if (op->bank_mode & PBJF_DST_INT) {
        ivalue = integers[reg][lane];
        for (i = 0; i < op->count; ++i) {
            integers[op->dst][op->dst_lane[i]] = ivalue;
        }
    } else {
        fvalue = registers[reg][lane];
        for (i = 0; i < op->count; ++i) {
            registers[op->dst][op->dst_lane[i]] = fvalue;
        }
    }
}
