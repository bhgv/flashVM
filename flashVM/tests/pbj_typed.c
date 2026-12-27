/* Copyright (c) 2026 bhgv
 * EN: Source-generated typed-bank PBJ validation and transactional conversions.
 * RU: Проверка типизированных банков PBJ из исходников и транзакционных преобразований.
 */
#include <float.h>
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_float.h"


/* EN: Add a float parameter for the public input/output cell ABI.
 * RU: Добавить float-параметр публичного ABI входных/выходных ячеек. */
static size_t parameter(unsigned char *bytes, size_t pos, unsigned int qualifier,
    unsigned int reg, unsigned int count, const char *name)
{
    size_t n;

    bytes[pos++] = FVM_PBJ_OP_PARAMETER;
    bytes[pos++] = (unsigned char)qualifier;
    bytes[pos++] = (unsigned char)count;
    bytes[pos++] = (unsigned char)reg;
    bytes[pos++] = (unsigned char)(reg >> 8);
    bytes[pos++] = (unsigned char)((15U << (4 - count)) & 15U);
    n = strlen(name) + 1;
    memcpy(bytes + pos, name, n);
    return pos + n;
}


/* EN: Add one ordinary operation with explicit register bank words.
 * RU: Добавить обычную команду с явными словами банков регистров. */
static size_t operation(unsigned char *bytes, size_t pos, unsigned int opcode,
    unsigned int dst, unsigned int mode, unsigned int src, unsigned int swizzle)
{
    bytes[pos++] = (unsigned char)opcode;
    bytes[pos++] = (unsigned char)dst;
    bytes[pos++] = (unsigned char)(dst >> 8);
    bytes[pos++] = (unsigned char)mode;
    bytes[pos++] = (unsigned char)src;
    bytes[pos++] = (unsigned char)(src >> 8);
    bytes[pos++] = (unsigned char)swizzle;
    bytes[pos++] = 0;
    return pos;
}


/* EN: Emit exact signed32 wire bits, in little endian.
 * RU: Записать точные биты signed32 формата в little endian. */
static size_t load_integer(unsigned char *bytes, size_t pos, unsigned int dst,
    unsigned int mask, unsigned long bits)
{
    unsigned int i;

    bytes[pos++] = FVM_PBJ_OP_LOAD;
    bytes[pos++] = (unsigned char)dst;
    bytes[pos++] = (unsigned char)(dst >> 8);
    bytes[pos++] = (unsigned char)(mask << 4);
    for (i = 0; i < 4; ++i) {
        bytes[pos++] = (unsigned char)(bits >> (i * 8));
    }
    return pos;
}


/* EN: Verify exact counts, output and untouched tail or rejection.
 * RU: Проверить точные арности, выход и нетронутый хвост либо отказ. */
static int execute(const unsigned char *bytes, size_t size, const float *input,
    size_t inputs, const float *expected, size_t outputs, FVM_Result wanted,
    const char *name)
{
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;
    float output[4] = {321, 321, 321, 321};
    size_t i;
    int ok;

    status = fvm_pbj_open(bytes, size, &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    if (wanted == FVM_INVALID_ARGUMENT || wanted == FVM_UNSUPPORTED) {
        ok = status == wanted && plan == NULL;
    } else {
        ok = status == FVM_OK && info.input_count == inputs && info.output_count == outputs;
        if (ok) {
            status = fvm_pbj_float_plan_run(plan, input, inputs, output, outputs);
            ok = status == wanted;
            for (i = 0; i < 4; ++i) {
                ok = ok && output[i] == (status == FVM_OK && i < outputs ? expected[i] : 321.0f);
            }
        }
    }
    fvm_pbj_float_plan_destroy(plan);
    if (!ok) {
        fprintf(stderr, "%s: result %d, output %g %g %g %g\n", name, (int)status,
            (double)output[0], (double)output[1], (double)output[2], (double)output[3]);
    }
    return ok;
}


/* EN: Four-channel conversion plus an in-place integer swizzle.
 * RU: Четырёхканальное преобразование и перестановка на месте в int-банке. */
static int convert(unsigned int opcode, int overflow)
{
    unsigned char bytes[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    float input[4] = {-2.5f, 2.5f, 0.0f, 0.4f};
    float expected[4] = {0, 0, 3, -3};
    size_t size = 5;

    if (opcode == 0x37) {
        expected[0] = 1;
        expected[1] = 0;
        expected[2] = 1;
        expected[3] = 1;
    }
    if (overflow) {
        input[3] = FLT_MAX;
    }
    size = parameter(bytes, size, 1, 0, 4, "value");
    size = parameter(bytes, size, 2, 1, 4, "output");
    size = operation(bytes, size, opcode, 0x8000, 0xf3, 0, 0x1b);
    size = operation(bytes, size, 0x1d, 0x8000, 0xf3, 0x8000, 0xe4);
    size = operation(bytes, size, 0x1f, 1, 0xf3, 0x8000, 0x1b);
    return execute(bytes, size, input, 4, expected, 4,
        overflow ? FVM_ERROR : FVM_OK, "conversion and alias");
}


/* EN: Compare scalar float or integer operands, then read i0.r.
 * RU: Сравнить скаляры float или int, затем прочитать i0.r. */
static int comparison(unsigned int opcode, int integer, float expected)
{
    unsigned char bytes[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    const float input[2] = {-3, 2};
    size_t size = 5;

    if (!integer) {
        size = parameter(bytes, size, 1, 1, 1, "left");
        size = parameter(bytes, size, 1, 2, 1, "right");
    }
    size = parameter(bytes, size, 2, 3, 1, "output");
    if (integer) {
        size = load_integer(bytes, size, 0x8001, 8, 0xfffffffdUL);
        size = load_integer(bytes, size, 0x8002, 8, 2UL);
    }
    size = operation(bytes, size, opcode, integer ? 0x8001 : 1, 0x80,
        integer ? 0x8002 : 2, 0);
    size = operation(bytes, size, 0x1f, 3, 0x80, 0x8000, 0);
    return execute(bytes, size, input, integer ? 0 : 2, &expected, 1, FVM_OK, "comparison");
}


/* EN: Signed32 boundary immediates must decode even on 32-bit-long hosts.
 * RU: Граничные константы signed32 должны читаться и при 32-битном long. */
static int limits(void)
{
    unsigned char bytes[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    const float expected[2] = {-2147483648.0f, 2147483648.0f};
    size_t size = 5;

    size = parameter(bytes, size, 2, 1, 2, "output");
    size = load_integer(bytes, size, 0x8000, 8, 0x80000000UL);
    size = load_integer(bytes, size, 0x8000, 4, 0x7fffffffUL);
    size = operation(bytes, size, 0x1f, 1, 0xc1, 0x8000, 0x10);
    return execute(bytes, size, NULL, 0, expected, 2, FVM_OK, "signed32 bounds");
}


/* EN: Reject bank confusion, out-of-range register and read before write.
 * RU: Отклонить смешивание банков, неверный регистр и чтение до записи. */
static int rejected(unsigned int mode)
{
    unsigned char bytes[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t size = 5;

    size = parameter(bytes, size, 1, 0, 1, "input");
    size = parameter(bytes, size, 2, 1, 1, "output");
    if (mode == 0) {
        size = operation(bytes, size, 0x1f, 1, 0x80, 0x8000, 0);
    } else if (mode == 1) {
        size = operation(bytes, size, 0x1e, 1, 0x80, 0, 0);
    } else if (mode == 2) {
        size = operation(bytes, size, 0x1e, 0x8100, 0x80, 0, 0);
    } else {
        size = load_integer(bytes, size, 0x8000, 8, 1);
        size = operation(bytes, size, 0x28, 0, 0x80, 0x8000, 0);
    }
    return execute(bytes, size, NULL, 0, NULL, 1,
        mode == 0 ? FVM_INVALID_ARGUMENT : FVM_UNSUPPORTED, "typed rejected");
}


/* EN: Verify both banks and deterministic finite conversion.
 * RU: Проверить оба банка и детерминированное конечное преобразование. */
int main(void)
{
    unsigned int i;
    int ok = 1;
    static const float comparisons[4] = {0, 1, 1, 1};

    ok = convert(0x1e, 0) && ok;
    ok = convert(0x1e, 1) && ok;
    ok = convert(0x37, 0) && ok;
    ok = limits() && ok;
    for (i = 0; i < 4; ++i) {
        ok = comparison(0x28 + i, 0, comparisons[i]) && ok;
        ok = comparison(0x28 + i, 1, comparisons[i]) && ok;
        ok = rejected(i) && ok;
    }
    if (ok) {
        puts("PBJ typed bank cases passed (16)");
    }
    return ok ? 0 : 1;
}
