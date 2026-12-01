/* Copyright (c) 2026 bhgv
 * EN: Translate selected instructions, layouts and metadata to relocatable NC64 FIR.
 * RU: Передача выбранных команд, раскладок и метаданных в перемещаемый FIR NC64. */
#include "limbo.h"
#include "fir_dis.h"
#include "fir_nc64.h"
#include "nc64_link.h"


static FirNc64Module *current_unit; /* Owned for a single translation in the CLI process. */


/* EN: Reject inconsistent or incomplete FIR before the output writer runs.
 * RU: Остановить компиляцию при неполном FIR до записи результата. */
static void require_record(int accepted)
{
    if (!accepted)
    {
        fatal("could not retain NC64 FIR record");
    }
}


/* EN/RU: See fir_dis.h. / См. fir_dis.h. */
void limbo_fir_begin(long code_count)
{
    if (current_unit || code_count < 0 || (unsigned long)code_count > UINT32_MAX)
    {
        fatal("invalid NC64 instruction layout");
    }
    current_unit = fir_nc64_create((unsigned)code_count);
    require_record(current_unit != NULL);
}


/* EN: Copy the linker's full staged image to the driver's owned output stream.
 * RU: Скопировать полный образ линкера в выходной поток драйвера. */
static int write_image(void *output, const unsigned char *bytes, size_t size)
{
    return size <= LONG_MAX && Bwrite(output, (void *)bytes, (long)size) == (long)size;
}


/* EN/RU: See fir_dis.h. / См. fir_dis.h. */
void limbo_fir_link(void)
{
    char diagnostic[192];
    FirNc64View layout = fir_nc64_view(current_unit);
    if (layout.code_count != layout.label_count)
    {
        fatal("NC64 instruction count changed during lowering");
    }
    int ok = swl_link_nc64(current_unit, write_image, bout, diagnostic, sizeof(diagnostic));
    fir_nc64_destroy(current_unit);
    current_unit = NULL;
    if (!ok)
    {
        fatal("NC64 link: %s", diagnostic);
    }
}


/* EN/RU: See fir_dis.h. / См. fir_dis.h. */
void limbo_fir_operand(long value)
{
    require_record(fir_nc64_number(current_unit, FIR_NC64_SIGNED, value));
}


/* EN/RU: See fir_dis.h. / См. fir_dis.h. */
void limbo_fir_word(long value)
{
    require_record(fir_nc64_number(current_unit, FIR_NC64_WORD, (uint32_t)value));
}


/* EN/RU: See fir_dis.h. / См. fir_dis.h. */
void limbo_fir_reference(long label, int word_width)
{
    if (label == -1)
    {
        if (word_width)
        {
            limbo_fir_word(label);
        }
        else
        {
            limbo_fir_operand(label);
        }
        return;
    }
    require_record(fir_nc64_number(current_unit, word_width ? FIR_NC64_TARGET_WORD : FIR_NC64_TARGET, label));
}


/* EN/RU: See fir_dis.h. / См. fir_dis.h. */
long limbo_fir_write(Biobuf *output, const void *data, long length)
{
    USED(output);
    require_record(length >= 0 && fir_nc64_bytes(current_unit, data, (size_t)length));
    return length;
}


/* EN/RU: See fir_dis.h. / См. fir_dis.h. */
int limbo_fir_byte(Biobuf *output, int byte)
{
    unsigned char octet = (unsigned char)byte;
    limbo_fir_write(output, &octet, 1);
    return byte;
}


/* EN/RU: See fir_dis.h. / См. fir_dis.h. */
void limbo_fir_name(const char *name)
{
    limbo_fir_write(bout, name, (long)strlen(name));
}


/* EN: Convert the retained address to its typed FIR operand and keep branches relocatable.
 * RU: Преобразовать адрес в типизированный операнд FIR и сохранить релокацию перехода. */
static FirNc64Operand lower_address(int mode, const Addr *address)
{
    switch (mode)
    {
        case Anone:
            return (FirNc64Operand){FIR_NC64_NONE, 0, 0, 0};
        case Apc:
            return (FirNc64Operand){FIR_NC64_IMM, address->offset, 0, 1};
        case Aimm:
        case Adesc:
            return (FirNc64Operand){FIR_NC64_IMM, address->offset, 0, 0};
        case Aoff:
        case Anoff:
        {
            long ordinal = address->decl->iface->offset;
            return (FirNc64Operand){FIR_NC64_IMM, mode == Aoff ? ordinal : -(ordinal + 1), 0, 0};
        }
        case Afp:
            return (FirNc64Operand){FIR_NC64_FP, address->reg, 0, 0};
        case Amp:
            return (FirNc64Operand){FIR_NC64_MP, address->reg, 0, 0};
        case Aldt:
            return (FirNc64Operand){FIR_NC64_IMM, address->reg, 0, 0};
        case Ampind:
        case Afpind:
            return (FirNc64Operand){mode == Ampind ? FIR_NC64_MP_IND : FIR_NC64_FP_IND,
                address->reg, address->offset, 0};
    }
    fatal("unsupported NC64 address mode %d", mode);
    return (FirNc64Operand){FIR_NC64_NONE, 0, 0, 0};
}


/* EN/RU: See fir_dis.h. / См. fir_dis.h. */
void limbo_fir_instructions(const Inst *instruction)
{
    for (; instruction; instruction = instruction->next)
    {
        FirNc64Instruction code;
        if (instruction->op == INOOP)
        {
            continue;
        }
        code.opcode = instruction->op;
        code.label = (unsigned)instruction->pc;
        code.source = lower_address(instruction->sm, &instruction->s);
        code.middle = lower_address(instruction->mm, &instruction->m);
        code.destination = lower_address(instruction->dm, &instruction->d);
        require_record(fir_nc64_code(current_unit, &code));
    }
}
