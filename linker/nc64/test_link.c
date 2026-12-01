/* Copyright (c) 2026 bhgv
 * EN: Verify actual code relocations and rejection before output publication.
 * RU: Проверка релокаций кода и отказа до публикации вывода. */
#include "fir_nc64.h"
#include "nc64_link.h"
#include <stdio.h>
#include <string.h>


typedef struct
{
    unsigned char bytes[32]; /* Captured link output. */
    size_t size;             /* Number of bytes delivered to the writer. */
    int writes;              /* Number of calls to the writer. */
} Output;


/* EN: Copy the complete test image or reject an unexpected output size.
 * RU: Скопировать весь тестовый образ либо отклонить неожиданный размер. */
static int capture(void *user, const unsigned char *bytes, size_t size)
{
    Output *output = user;
    output->writes++;
    if (size > sizeof(output->bytes))
    {
        return 0;
    }
    memcpy(output->bytes, bytes, size);
    output->size = size;
    return 1;
}


/* EN: Build a jump and return with reversed labels, then verify both relocation widths.
 * RU: Собрать переход и возврат с обратным порядком меток и проверить две ширины релокаций. */
int main(void)
{
    const FirNc64Operand none = {FIR_NC64_NONE, 0, 0, 0};
    const FirNc64Operand forward = {FIR_NC64_IMM, 0, 0, 1};
    const FirNc64Instruction jump = {13, 1, none, none, forward};
    const FirNc64Instruction finish = {12, 0, none, none, none};
    const unsigned char expected[] = {1, 13, 26, 1, 12, 27, 0, 0, 0, 0};
    FirNc64Module *unit = fir_nc64_create(2);
    Output output = {{0}, 0, 0};
    char error[96] = {0};
    int ok = unit && fir_nc64_number(unit, FIR_NC64_TARGET, 0) &&
        fir_nc64_code(unit, &jump) && fir_nc64_code(unit, &finish) &&
        fir_nc64_number(unit, FIR_NC64_TARGET_WORD, 1) &&
        swl_link_nc64(unit, capture, &output, error, sizeof(error)) &&
        output.writes == 1 && output.size == sizeof(expected) &&
        memcmp(output.bytes, expected, sizeof(expected)) == 0;
    if (ok)
    {
        /* A duplicate must be rejected before publishing even a partial image. */
        ok = fir_nc64_code(unit, &finish) &&
            !swl_link_nc64(unit, capture, &output, error, sizeof(error)) && output.writes == 1 && error[0];
    }
    fir_nc64_destroy(unit);
    if (!ok)
    {
        fprintf(stderr, "NC64 relocation fixture: %s\n", error);
    }
    return ok ? 0 : 1;
}
