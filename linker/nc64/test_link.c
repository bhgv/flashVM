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


/* EN: Verify code and data relocations for two explicitly labelled instructions.
 * RU: Проверить релокации кода и данных у двух инструкций с явными метками. */
static int instruction_labels(void)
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
    return ok;
}


/* EN: Resolve sparse and shared labels and fill the measured instruction count.
 * An unresolved reference must leave the complete image callback untouched.
 * RU: Разрешить разреженные и совпадающие метки и записать число инструкций.
 * При неразрешённой ссылке функция записи не должна вызываться. */
static int label_records(void)
{
    const FirNc64Operand none = {FIR_NC64_NONE, 0, 0, 0};
    const FirNc64Operand forward = {FIR_NC64_IMM, 6, 0, 1};
    const FirNc64Instruction jump = {13, FIR_NC64_NO_LABEL, none, none, forward};
    const FirNc64Instruction finish = {12, FIR_NC64_NO_LABEL, none, none, none};
    const unsigned char expected[] = {2, 1, 13, 26, 1, 12, 27, 2};
    FirNc64Module *unit = fir_nc64_create(8);
    Output output = {{0}, 0, 0};
    char error[96] = {0};
    int ok = unit && fir_nc64_number(unit, FIR_NC64_CODE_COUNT, 0) &&
        fir_nc64_number(unit, FIR_NC64_TARGET, 1) &&
        fir_nc64_code(unit, &jump) &&
        !swl_link_nc64(unit, capture, &output, error, sizeof(error)) && !output.writes && error[0] &&
        fir_nc64_number(unit, FIR_NC64_LABEL, 6) &&
        fir_nc64_number(unit, FIR_NC64_LABEL, 1) &&
        fir_nc64_code(unit, &finish) &&
        fir_nc64_number(unit, FIR_NC64_TARGET, 8) &&
        swl_link_nc64(unit, capture, &output, error, sizeof(error)) &&
        output.writes == 1 && output.size == sizeof(expected) &&
        memcmp(output.bytes, expected, sizeof(expected)) == 0;
    fir_nc64_destroy(unit);
    if (!ok)
    {
        fprintf(stderr, "NC64 label records fixture: %s\n", error);
    }
    return ok;
}


/* EN: Run both supported label representation fixtures.
 * RU: Выполнить проверки обоих способов задания меток. */
int main(void)
{
    return instruction_labels() && label_records() ? 0 : 1;
}
