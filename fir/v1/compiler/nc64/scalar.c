/* Copyright (c) 2026 bhgv
 * EN: Lower scalar FIR control flow, exact numeric operations and captures to NC64.
 * RU: Перевод скалярных переходов FIR, числовых операций и наблюдений в NC64. */
#include "image.h"
#include <string.h>


/* EN: Return the byte offset of a verified SSA value after the frame header.
 * RU: Вернуть байтовое смещение проверенного значения SSA после заголовка кадра. */
static unsigned slot(int value)
{
    return 32U + (unsigned)value * DIS_CELL;
}


/* EN: Select instructions and assign labels at block entries. layout/const_base are module
 * data byte offsets, scratch is a frame byte offset, traces counts capture sites.
 * RU: Выбрать инструкции и поставить метки в начале блоков. layout/const_base — смещения
 * в данных модуля, scratch — смещение в кадре, traces — число операций наблюдения. */
static int lower(DisImage *image, const FirModule *module, DisIntLayout layout,
                 unsigned traces, unsigned const_base, unsigned scratch, char *error, size_t capacity)
{
    unsigned trace = 0;
    int block = -1;
    int index;
    dis_code(image, MOVW, dis_immediate(0), dis_absent, dis_frame(scratch));
    for (index = 0; index < module->count; index++)
    {
        const FirInstruction *current = &module->instructions[index];
        unsigned destination = current->result < 0 ? 0 : slot(current->result);
        if (current->removed)
        {
            continue;
        }
        if (current->block != block)
        {
            block = current->block;
            dis_label(image, dis_block(block));
        }
        switch (current->op)
        {
        case O_BOOL_NOT:
            /* The verifier admits only normalized bools; xor with one stays normalized. */
            dis_code(image, XORW, dis_immediate(1), dis_frame(slot(current->a)), dis_frame(destination));
            break;
        case O_I32_LOCAL:
            dis_code(image, MOVW, dis_immediate(0), dis_absent, dis_frame(destination));
            break;
        case O_F64_LOCAL:
            dis_code(image, MOVL, dis_immediate(0), dis_absent, dis_frame(destination));
            break;
        case O_I32_STORE:
        case O_F64_STORE:
            dis_code(image, current->op == O_I32_STORE ? MOVW : MOVF,
                     dis_frame(slot(current->b)), dis_absent, dis_frame(slot(current->a)));
            break;
        case O_I32_LOAD:
        case O_F64_LOAD:
            dis_code(image, current->op == O_I32_LOAD ? MOVW : MOVF,
                     dis_frame(slot(current->a)), dis_absent, dis_frame(destination));
            break;
        case O_BOOL_LOCAL:
            dis_code(image, MOVW, dis_immediate(0), dis_absent, dis_frame(destination));
            break;
        case O_BOOL_STORE:
            dis_code(image, MOVW, dis_frame(slot(current->b)), dis_absent, dis_frame(slot(current->a)));
            break;
        case O_BOOL_LOAD:
            dis_code(image, MOVW, dis_frame(slot(current->a)), dis_absent, dis_frame(destination));
            break;
        case O_I32:
        case O_BOOL:
        case O_F64:
        case O_I64:
            dis_code(image, current->type == T_F64 ? MOVF : current->type == T_I64 ? MOVL : MOVW,
                     dis_data(const_base + (unsigned)current->result * DIS_CELL), dis_absent, dis_frame(destination));
            break;
        case O_COPY:
        case O_TO_BIG:
            if ((current->op == O_TO_BIG && module->values[current->a].type != T_I64 &&
                module->values[current->a].type != T_I32 && module->values[current->a].type != T_BOOL) ||
                (current->type != T_I32 && current->type != T_BOOL && current->type != T_F64 &&
                 current->type != T_I64))
            {
                goto unsupported;
            }
            dis_code(image, current->type == T_F64 ? MOVF : current->type == T_I64 ? MOVL : MOVW,
                     dis_frame(slot(current->a)), dis_absent, dis_frame(destination));
            break;
        case O_I32_AND:
        case O_I32_OR:
        case O_I32_XOR:
        case O_I32_DIV:
        case O_I32_MOD:
        case O_ADD:
        case O_SUB:
        case O_MUL:
            dis_code(image, dis_numeric_opcode(current->op), dis_frame(slot(current->b)),
                     dis_frame(slot(current->a)), dis_frame(destination));
            dis_normalize_int(image, layout, destination, destination);
            break;
        case O_I32_SHL:
        case O_I32_SHR:
            dis_shift_int(image, layout, dis_numeric_opcode(current->op),
                          slot(current->a), slot(current->b), destination);
            break;
        case O_TO_INT:
            dis_normalize_int(image, layout, slot(current->a), destination);
            break;
        case O_BIG_SHL:
        case O_BIG_SHR:
            dis_code(image, dis_numeric_opcode(current->op),
                     dis_frame(slot(current->b)), dis_frame(slot(current->a)), dis_frame(destination));
            break;
        case O_BIG_ADD:
        case O_BIG_SUB:
        case O_BIG_MUL:
        case O_BIG_DIV:
        case O_BIG_MOD:
        case O_BIG_AND:
        case O_BIG_OR:
        case O_BIG_XOR:
            dis_code(image, dis_numeric_opcode(current->op), dis_frame(slot(current->b)),
                     dis_frame(slot(current->a)), dis_frame(destination));
            break;
        case O_BIG_NEG:
            dis_code(image, SUBL, dis_frame(slot(current->a)), dis_frame(scratch), dis_frame(destination));
            break;
        case O_BIG_NOT:
            /* The existing per-result plain constant cell holds the all-ones mask.
             * XOR is commutative, so the middle remains a normal frame operand. */
            dis_code(image, XORL, dis_data(const_base + (unsigned)current->result * DIS_CELL),
                     dis_frame(slot(current->a)), dis_frame(destination));
            break;
        case O_FADD:
        case O_FSUB:
        case O_FMUL:
        case O_FDIV:
            dis_code(image, dis_numeric_opcode(current->op), dis_frame(slot(current->b)),
                     dis_frame(slot(current->a)), dis_frame(destination));
            break;
        case O_F64_EQ:
        case O_F64_LT:
        case O_F64_LE:
        case O_BOOL_EQ:
        case O_BIG_LT:
        case O_BIG_EQ:
        case O_LT:
        case O_EQ:
            dis_compare(image, dis_numeric_opcode(current->op), slot(current->a), slot(current->b), destination);
            break;
        case O_IF:
            dis_branch(image, BNEW, dis_frame(slot(current->a)), dis_frame(scratch), dis_block(current->yes));
            dis_branch(image, JMP, dis_absent, dis_absent, dis_block(current->no));
            break;
        case O_JUMP:
            dis_branch(image, JMP, dis_absent, dis_absent, dis_block(current->yes));
            break;
        case O_TRACE:
            if (module->values[current->a].type != T_I32 && module->values[current->a].type != T_BOOL &&
                module->values[current->a].type != T_F64 && module->values[current->a].type != T_I64)
            {
                goto unsupported;
            }
            dis_code(image, module->values[current->a].type == T_F64 ? MOVF :
                             module->values[current->a].type == T_I64 ? MOVL : MOVW,
                     dis_frame(slot(current->a)), dis_absent, dis_data(trace * DIS_CELL));
            dis_code(image, MOVW, dis_immediate(1), dis_absent, dis_data((traces + trace) * DIS_CELL));
            trace++;
            break;
        case O_RETURN:
            dis_code(image, RET, dis_absent, dis_absent, dis_absent);
            break;
        default:
            goto unsupported;
        }
    }
    return 1;

unsupported:
    snprintf(error, capacity, "line %d: operation/type is outside Dis scalar backend coverage",
             module->instructions[index].line);
    return 0;
}


/* EN: Retain plain capture flags and exact literal payloads. Offsets and size count bytes.
 * RU: Сохранить метки наблюдений и точные литералы. Размер и смещения в байтах. */
static void initializers(DisImage *image, const FirModule *module, unsigned traces, unsigned data_size)
{
    int index;
    dis_octet(image, 8U << 4); /* Extended-count existing DEFL record. */
    dis_number(image, data_size / DIS_CELL);
    dis_number(image, 0);
    for (index = 0; index < (int)(2U * traces); index++)
    {
        dis_bits64(image, 0);
    }
    dis_bits64(image, INT64_C(4294967295));
    dis_bits64(image, INT64_C(2147483648));
    for (index = 0; index < module->value_count; index++)
    {
        int defining = module->values[index].definition;
        const FirInstruction *definition = defining < 0 ? NULL : &module->instructions[defining];
        uint64_t payload = 0; /* Exact binary64 bits or defined modulo conversion of signed integer. */
        if (definition && definition->op == O_F64)
        {
            memcpy(&payload, &definition->real, sizeof(payload));
        }
        else if (definition && definition->op == O_I64)
        {
            payload = (uint64_t)definition->big;
        }
        else if (definition && definition->op == O_BIG_NOT)
        {
            payload = UINT64_MAX;
        }
        else if (definition && (definition->op == O_I32 || definition->op == O_BOOL))
        {
            payload = (uint64_t)(int64_t)definition->integer;
        }
        dis_bits64(image, payload);
    }
    dis_octet(image, 0); /* End initializers. */
    dis_bytes(image, module->module, strlen(module->module) + 1);
    dis_octet(image, 0); /* Empty source path; full SBL debug generation remains separate work. */
}


/* EN/RU: See image.h. / См. image.h. */
int dis_scalar(FILE *output, const FirModule *module, char *error, size_t capacity)
{
    unsigned traces = 0;
    DisIntLayout layout;
    unsigned constants;
    unsigned data_size;
    unsigned scratch = slot(module->value_count);
    unsigned frame_size = scratch + DIS_CELL;
    DisImage image;
    int index;
    if (module->channels)
    {
        snprintf(error, capacity, "Dis scalar backend does not implement channel requirements");
        return 0;
    }
    for (index = 0; index < module->count; index++)
    {
        const FirInstruction *instruction = &module->instructions[index];
        if (!instruction->removed && instruction->op == O_TRACE)
        {
            traces++;
        }
    }
    layout = (DisIntLayout){2U * traces * DIS_CELL, (2U * traces + 1U) * DIS_CELL, 0};
    constants = layout.sign + DIS_CELL;
    data_size = constants + (unsigned)module->value_count * DIS_CELL;
    image = dis_image(module, frame_size, data_size, 0);
    if (!lower(&image, module, layout, traces, constants, scratch, error, capacity))
    {
        fir_nc64_destroy(image.module);
        return 0;
    }
    dis_descriptor(&image, 0, data_size, NULL);
    dis_descriptor(&image, 1, frame_size, NULL);
    initializers(&image, module, traces, data_size);
    return dis_link(&image, output, error, capacity);
}
