/* Copyright (c) 2026 bhgv
 * EN: Build NC64 records in section order and pass them to the shared linker.
 * RU: Построение записей NC64 в порядке секций и передача общему линкеру. */
#include "image.h"
#include "nc64_link.h"


const FirNc64Operand dis_absent = {FIR_NC64_NONE, 0, 0, 0}; /* Optional operand omitted. */


/* EN/RU: See image.h. / См. image.h. */
DisImage dis_image(const FirModule *module, unsigned frame, unsigned data, unsigned flags)
{
    unsigned next_label = dis_block(module->block_count);
    /* Each FIR operation reserves at most two labels for a local sequence. */
    DisImage image = {fir_nc64_create(next_label + 2U * (unsigned)module->count), next_label, 1};
    image.ok = image.module != NULL;
    dis_number(&image, 819264); /* NC64 magic. */
    dis_number(&image, flags);
    dis_number(&image, frame + 4096U);
    image.ok = image.ok && fir_nc64_number(image.module, FIR_NC64_CODE_COUNT, 0);
    dis_number(&image, data);
    dis_number(&image, 2); /* Module data and entry frame descriptors. */
    dis_number(&image, 0); /* Executable harness has no public exports. */
    image.ok = image.ok && fir_nc64_number(image.module, FIR_NC64_TARGET, 0);
    dis_number(&image, 1); /* Entry frame descriptor ID. */
    dis_label(&image, 0);
    return image;
}


/* EN: Publish the complete linked size-byte buffer to the caller's borrowed stream.
 * RU: Передать полный связанный буфер размером size в поток вызывающего кода. */
static int write_image(void *context, const unsigned char *bytes, size_t size)
{
    FILE *output = context;
    return fwrite(bytes, 1, size, output) == size && !ferror(output);
}


/* EN/RU: See image.h. / См. image.h. */
int dis_link(DisImage *image, FILE *out, char *error, size_t capacity)
{
    int ok = 0;
    if (image->ok)
    {
        ok = swl_link_nc64(image->module, write_image, out, error, capacity);
    }
    else if (error && capacity)
    {
        snprintf(error, capacity, "could not retain NC64 FIR");
    }
    fir_nc64_destroy(image->module);
    return ok;
}


/* EN/RU: See image.h. / См. image.h. */
void dis_label(DisImage *image, unsigned label)
{
    image->ok = image->ok && fir_nc64_number(image->module, FIR_NC64_LABEL, label);
}


/* EN/RU: See image.h. / См. image.h. */
void dis_code(DisImage *image, DisOpcode op, FirNc64Operand source,
              FirNc64Operand middle, FirNc64Operand destination)
{
    FirNc64Instruction code = {op, FIR_NC64_NO_LABEL, source, middle, destination};
    image->ok = image->ok && fir_nc64_code(image->module, &code);
}


/* EN/RU: See image.h. / См. image.h. */
void dis_branch(DisImage *image, DisOpcode op, FirNc64Operand source, FirNc64Operand middle, unsigned label)
{
    FirNc64Operand target = {FIR_NC64_IMM, label, 0, 1};
    dis_code(image, op, source, middle, target);
}


/* EN/RU: See image.h. / См. image.h. */
void dis_number(DisImage *image, unsigned value)
{
    image->ok = image->ok && fir_nc64_number(image->module, FIR_NC64_SIGNED, value);
}


/* EN/RU: See image.h. / См. image.h. */
void dis_word(DisImage *image, uint32_t value)
{
    image->ok = image->ok && fir_nc64_number(image->module, FIR_NC64_WORD, value);
}


/* EN/RU: See image.h. / См. image.h. */
void dis_bytes(DisImage *image, const void *bytes, size_t size)
{
    image->ok = image->ok && fir_nc64_bytes(image->module, bytes, size);
}


/* EN/RU: See image.h. / См. image.h. */
void dis_octet(DisImage *image, unsigned value)
{
    unsigned char octet = (unsigned char)value;
    dis_bytes(image, &octet, sizeof(octet));
}


/* EN/RU: See image.h. / См. image.h. */
void dis_bits64(DisImage *image, uint64_t bits)
{
    unsigned char bytes[8];
    unsigned index;
    for (index = 0; index < sizeof(bytes); index++)
    {
        bytes[index] = (unsigned char)(bits >> (56U - 8U * index));
    }
    dis_bytes(image, bytes, sizeof(bytes));
}


/* EN/RU: See image.h. / См. image.h. */
void dis_descriptor(DisImage *image, unsigned id, unsigned size, const unsigned char *map)
{
    unsigned bytes = map ? (size / DIS_CELL + 7U) / 8U : 0;
    while (bytes && !map[bytes - 1])
    {
        bytes--;
    }
    dis_number(image, id);
    dis_number(image, size);
    dis_number(image, bytes);
    dis_bytes(image, map, bytes);
}
