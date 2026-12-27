/* Copyright (c) 2026 bhgv
 * EN: Conservative padding provenance and read-before-overwrite proof.
 * RU: Консервативное доказательство происхождения и отсутствия чтения дополнения.
 */

#include <string.h>
#include "pbj_float_private.h"


/* EN: Identify validated texture sample opcodes.
 * RU: Распознать коды проверенной выборки текстуры.
 */
static int is_sample(const PbjfOp *op)
{
    return op->opcode == FVM_PBJ_OP_SAMPLE_NEAREST ||
        op->opcode == FVM_PBJ_OP_SAMPLE_LINEAR;
}


/* EN: Admit only independent scalar float operations and samples.
 * Unknown/complex records disable the proof for the complete plan.
 * RU: Допустить лишь независимые скалярные float-команды и выборки.
 * Сложные или неизвестные команды отключают доказательство для всего плана.
 */
static int eligible(const PbjfOp *op)
{
    if (!is_sample(op) && op->opcode != FVM_PBJ_OP_LOAD &&
        (op->opcode < FVM_PBJ_OP_ADD || op->opcode > PBJF_OP_MOV)) {
        return 0;
    }
    return op->bank_mode == 0 && op->matrix_side == 0;
}


/* EN: Return the physical register bits written by a validated scalar op.
 * RU: Вернуть биты физических каналов, записываемых проверенной командой.
 */
static unsigned int write_mask(const PbjfOp *op)
{
    unsigned int mask;
    unsigned int i;

    mask = 0;
    for (i = 0; i < op->count; ++i) {
        mask |= PBJF_MASK_R >> op->dst_lane[i];
    }
    return mask;
}


/* EN: Derive padding provenance from the pre-operation state in masks.
 * A binary result is padding-derived only when both inputs are synthetic.
 * Keep all real-input dependencies even if their values happen to be zero.
 * RU: Вывести происхождение дополнения из масок до исполнения команды.
 * Бинарный результат происходит из дополнения лишь при двух синтетических
 * операндах. Все зависимости от реальных входов сохраняются даже при нуле.
 */
static unsigned int result_padding(const PbjfOp *op, const unsigned char *masks)
{
    unsigned int mask;
    unsigned int dst_bit;
    unsigned int i;

    if (op->opcode == FVM_PBJ_OP_LOAD) {
        return 0;
    }
    mask = 0;
    for (i = 0; i < op->count; ++i) {
        dst_bit = PBJF_MASK_R >> op->dst_lane[i];
        if (is_sample(op)) {
            if (i >= op->texture_channels) {
                mask |= dst_bit;
            }
        } else if ((masks[op->src] & (PBJF_MASK_R >> op->src_lane[i])) != 0 &&
            (!pbjf_binary(op->opcode) || (masks[op->dst] & dst_bit) != 0)) {
            mask |= dst_bit;
        }
    }
    return mask;
}


/* EN: Transfer reads to the preceding live state after clearing writes.
 * Count every source read, including the coordinates of unused samples
 * and reads by operations which may themselves have dead padding.
 * RU: Перенести чтения в предыдущую маску живых каналов после удаления записей.
 * Учесть все чтения, включая координаты неиспользуемых выборок и чтения
 * команд, собственное дополнение которых тоже может быть нечитаемым.
 */
static void add_reads(const PbjfOp *op, unsigned char *live, unsigned int written)
{
    unsigned int i;
    unsigned int count;

    if (op->opcode == FVM_PBJ_OP_LOAD) {
        return;
    }
    count = is_sample(op) ? 2 : op->src_count;
    for (i = 0; i < count; ++i) {
        live[op->src] |= (unsigned char)(PBJF_MASK_R >> op->src_lane[i]);
    }
    if (pbjf_binary(op->opcode)) {
        live[op->dst] |= (unsigned char)written;
    }
}


/* EN: Prepare masks once, before publishing the immutable plan. Two bounded
 * register-mask scans identify padding-only results not read before overwrite
 * or output. No callbacks are removed and no observed arithmetic is relaxed.
 * RU: Подготовить маски один раз, до публикации неизменяемого плана. Два
 * ограниченных прохода определяют результаты только из дополнения, которые
 * не читаются до перезаписи или вывода. Выборки и наблюдаемая арифметика неизменны.
 */
FVM_Result pbjf_prepare_padding(FVM_PbjFloatPlan *plan, FVM_PbjPreparePoll poll, void *opaque)
{
    unsigned char masks[FVM_PBJ_FLOAT_REGISTERS];
    PbjfOp *op;
    PbjfCell cell;
    unsigned int written;
    unsigned int padding;
    size_t i;
    int has_padding;
    FVM_Result status;

    has_padding = plan->zero_input_count != 0;
    for (i = 0; i < plan->info.operation_count; ++i) {
        if (poll != NULL) {
            status = poll(opaque, FVM_PBJ_PREPARE_CHECK, i, plan->info.operation_count);
            if (status != FVM_OK) {
                return status;
            }
        }
        op = &plan->ops[i];
        if (!eligible(op)) {
            return FVM_OK;
        }
        if (is_sample(op) && op->count > op->texture_channels) {
            has_padding = 1;
        }
    }
    if (!has_padding) {
        return FVM_OK;
    }
    memset(masks, 0, sizeof(masks));
    for (i = 0; i < plan->zero_input_count; ++i) {
        cell = plan->zero_inputs[i];
        masks[cell.reg] |= (unsigned char)(PBJF_MASK_R >> cell.lane);
    }
    for (i = 0; i < plan->info.operation_count; ++i) {
        if (poll != NULL) {
            status = poll(opaque, FVM_PBJ_PREPARE_FORWARD, i, plan->info.operation_count);
            if (status != FVM_OK) {
                return status;
            }
        }
        op = &plan->ops[i];
        written = write_mask(op);
        padding = result_padding(op, masks);
        masks[op->dst] = (unsigned char)((masks[op->dst] & ~written) | padding);
        if (!is_sample(op) && op->opcode != FVM_PBJ_OP_LOAD) {
            op->dead_padding = (unsigned char)padding;
        }
    }
    memset(masks, 0, sizeof(masks));
    for (i = 0; i < plan->info.output_count; ++i) {
        cell = plan->outputs[i];
        masks[cell.reg] |= (unsigned char)(PBJF_MASK_R >> cell.lane);
    }
    for (i = plan->info.operation_count; i != 0; --i) {
        if (poll != NULL) {
            status = poll(opaque, FVM_PBJ_PREPARE_BACKWARD, plan->info.operation_count - i,
                plan->info.operation_count);
            if (status != FVM_OK) {
                return status;
            }
        }
        op = &plan->ops[i - 1];
        written = write_mask(op);
        op->dead_padding &= (unsigned char)~masks[op->dst];
        masks[op->dst] &= (unsigned char)~written;
        add_reads(op, masks, written);
    }
    return FVM_OK;
}
