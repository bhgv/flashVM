/* Copyright (c) 2026 bhgv
 * EN: Checked signed32 arithmetic and historical PBJ logic regression.
 * RU: Регрессия проверенной арифметики signed32 и исторической логики PBJ.
 */
#include <stdio.h>
#include "flashvm/pbj_float.h"


/* EN: Add one float output parameter of the requested arity.
 * RU: Добавить один float-выход заданной арности. */
static size_t output_parameter(unsigned char *bytes, size_t pos, unsigned int count)
{
    bytes[pos++] = FVM_PBJ_OP_PARAMETER;
    bytes[pos++] = 2;
    bytes[pos++] = (unsigned char)count;
    bytes[pos++] = 0;
    bytes[pos++] = 0;
    bytes[pos++] = (unsigned char)((15U << (4 - count)) & 15U);
    bytes[pos++] = 'y';
    bytes[pos++] = 0;
    return pos;
}


/* EN: Emit exact signed32 bits in little endian into selected lanes.
 * RU: Записать точные биты signed32 LE в выбранные каналы. */
static size_t load_integer(unsigned char *bytes, size_t pos, unsigned int dst,
    unsigned int mask, unsigned long bits)
{
    unsigned int i;

    bytes[pos++] = FVM_PBJ_OP_LOAD;
    bytes[pos++] = (unsigned char)dst;
    bytes[pos++] = (unsigned char)(dst >> 8);
    bytes[pos++] = (unsigned char)(mask << 4);
    for (i = 0; i < 4; ++i) {
        bytes[pos++] = (unsigned char)(bits >> (8 * i));
    }
    return pos;
}


/* EN: Emit bank words, opcode, lane mode and source swizzle.
 * RU: Записать слова банков, код, режим каналов и swizzle источника. */
static size_t operation(unsigned char *bytes, size_t pos, unsigned int op,
    unsigned int dst, unsigned int mode, unsigned int src, unsigned int swizzle)
{
    bytes[pos++] = (unsigned char)op;
    bytes[pos++] = (unsigned char)dst;
    bytes[pos++] = (unsigned char)(dst >> 8);
    bytes[pos++] = (unsigned char)mode;
    bytes[pos++] = (unsigned char)src;
    bytes[pos++] = (unsigned char)(src >> 8);
    bytes[pos++] = (unsigned char)swizzle;
    bytes[pos++] = 0;
    return pos;
}


/* EN: Compile and execute one sample; check no partial output on any error.
 * RU: Скомпилировать и выполнить один отсчёт; проверить отсутствие частичного выхода. */
static int verify(const unsigned char *bytes, size_t size, const float *expected,
    size_t count, FVM_Result wanted, const char *label)
{
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result result;
    float output[4] = {321, 321, 321, 321};
    size_t i;
    int ok;

    result = fvm_pbj_open(bytes, size, &program, NULL);
    if (result == FVM_OK) {
        result = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    if (wanted == FVM_UNSUPPORTED || wanted == FVM_INVALID_ARGUMENT) {
        ok = wanted == result && plan == NULL;
    } else {
        ok = result == FVM_OK && info.input_count == 0 && info.output_count == count;
        if (ok) {
            result = fvm_pbj_float_plan_run(plan, NULL, 0, output, count);
            ok = result == wanted;
            for (i = 0; i < 4; ++i) {
                ok = ok && output[i] == (result == FVM_OK && i < count ? expected[i] : 321.0f);
            }
        }
    }
    fvm_pbj_float_plan_destroy(plan);
    if (!ok) {
        fprintf(stderr, "%s: result %d, output %g %g %g %g\n", label, (int)result,
            (double)output[0], (double)output[1], (double)output[2], (double)output[3]);
    }
    return ok;
}


/* EN: Compare signed32 results exactly inside the int bank, not via rounded floats.
 * RU: Сравнить результаты signed32 точно внутри int-банка, не через округлённые float. */
static int binary(unsigned int op, unsigned long left, unsigned long right,
    unsigned long answer, FVM_Result wanted)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    const float expected = 1;
    size_t p = 5;

    p = output_parameter(b, p, 1);
    p = load_integer(b, p, 0x8001, 8, left);
    p = load_integer(b, p, 0x8002, 8, right);
    p = operation(b, p, op, 0x8001, 0x80, 0x8002, 0);
    p = load_integer(b, p, 0x8003, 8, answer);
    p = operation(b, p, 0x28, 0x8001, 0x80, 0x8003, 0);
    p = operation(b, p, 0x1f, 0, 0x80, 0x8000, 0);
    return verify(b, p, &expected, 1, wanted, "integer binary");
}


/* EN: Historical conversions: bitwise NOT, i2b identity, b2f zero.
 * RU: Исторические преобразования: побитовое НЕ, i2b тождество, b2f ноль. */
static int historical(unsigned long bits)
{
    unsigned char b[160] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    const float expected[3] = {1, 1, 0};
    size_t p = 5;

    p = output_parameter(b, p, 3);
    p = load_integer(b, p, 0x8001, 8, bits);
    p = load_integer(b, p, 0x8002, 8, 0xffffffffUL - bits);
    p = operation(b, p, 0x2c, 0x8003, 0x80, 0x8001, 0);
    p = operation(b, p, 0x28, 0x8003, 0x80, 0x8002, 0);
    p = operation(b, p, 0x1f, 0, 0x80, 0x8000, 0);
    p = operation(b, p, 0x39, 0x8003, 0x80, 0x8001, 0);
    p = operation(b, p, 0x28, 0x8003, 0x80, 0x8001, 0);
    p = operation(b, p, 0x1f, 0, 0x40, 0x8000, 0);
    p = operation(b, p, 0x38, 0, 0x20, 0x8003, 0);
    return verify(b, p, expected, 3, FVM_OK, "historical logic");
}


/* EN: Snapshot vector operands, including overlapping destination and source.
 * RU: Сохранить векторные операнды, включая совмещённое назначение и источник. */
static int alias(void)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    const float expected[2] = {8, 8};
    size_t p = 5;

    p = output_parameter(b, p, 2);
    p = load_integer(b, p, 0x8000, 8, 3);
    p = load_integer(b, p, 0x8000, 4, 5);
    p = operation(b, p, 0x01, 0x8000, 0xc1, 0x8000, 0x40);
    p = operation(b, p, 0x1f, 0, 0xc1, 0x8000, 0x10);
    return verify(b, p, expected, 2, FVM_OK, "aliased integer ADD");
}


/* EN: XOR and B2I must snapshot overlapping lanes and reject a late
 * noncanonical cell without publishing any output.
 * RU: XOR и B2I сохраняют перекрывающиеся каналы и отвергают позднюю
 * неканоническую ячейку без публикации результата. */
static int boolean_vector(unsigned int op, unsigned long second, FVM_Result wanted)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    float expected[2] = {1, 0};
    size_t p = 5;

    p = output_parameter(b, p, 2);
    p = load_integer(b, p, 0x8001, 8, 0);
    p = load_integer(b, p, 0x8001, 4, second);
    expected[1] = op == 0x2f ? 1.0f : 0.0f;
    p = operation(b, p, op, 0x8001, 0xc1, 0x8001, 0x40);
    p = operation(b, p, 0x1f, 0, 0xc1, 0x8001, 0x10);
    return verify(b, p, expected, 2, wanted, "aliased canonical boolean");
}


/* EN: Fail on the second lane, after evaluating the first; neither output
 * cell can be published by the sampled plan.
 * RU: Отказ на втором канале после вычисления первого; ни одна ячейка
 * результата не может быть опубликована планом. */
static int boolean_late_failure(unsigned int op)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t p = 5;

    p = output_parameter(b, p, 2);
    p = load_integer(b, p, 0x8001, 12, 1);
    p = load_integer(b, p, 0x8002, 8, 0);
    p = load_integer(b, p, 0x8002, 4, 2);
    p = operation(b, p, op, 0x8001, 0xc1, 0x8002, 0x10);
    p = operation(b, p, 0x1f, 0, 0xc1, 0x8001, 0x10);
    return verify(b, p, NULL, 2, FVM_ERROR, "late boolean error");
}


/* EN: Test every canonical vector truth table for arities 2..4,
 * reverse swizzles and an overlapping scalar destination in lane A.
 * RU: Все таблицы истинности арностей 2..4, обратный swizzle и
 * совмещённое скалярное назначение в канале A. */
static int reduce_truth(unsigned int op, unsigned int arity, unsigned int pattern)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t p = 5;
    unsigned int i;
    float expected[2];

    p = output_parameter(b, p, 2);
    for (i = 0; i < 4; ++i) {
        p = load_integer(b, p, 0x8001, 1U << i, (pattern >> i) & 1U);
    }
    p = operation(b, p, op, 0x8001, 0x10 | (arity - 1), 0x8001, 0xe4);
    p = operation(b, p, 0x1f, 0, 0xc1, 0x8001, 0xc0);
    expected[0] = (float)(op == FVM_PBJ_OP_BOOL_ALL ? pattern == (1U << arity) - 1 : pattern != 0);
    expected[1] = (float)((pattern >> 3) & 1U);
    return verify(b, p, expected, 2, FVM_OK, "canonical bool reduction");
}


/* EN: Wrong arity, mask, bank or uninitialized read must fail at preparation.
 * A late noncanonical reduction cell fails at execution even after a decisive
 * first cell, leaving the sample unmodified.
 * RU: Неверная арность, маска, банк или неинициализированное чтение — отказ
 * подготовки. Поздняя неканоническая ячейка — отказ исполнения даже после
 * решающей первой ячейки; отсчёт остаётся неизменным. */
static int reduce_rejected(unsigned int op, unsigned int mode)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t p = 5;
    unsigned int dst = 0x8001, src = 0x8001, flags = 0x81;
    FVM_Result wanted = FVM_UNSUPPORTED;

    p = output_parameter(b, p, 1);
    p = load_integer(b, p, 0x8001, 8, op == FVM_PBJ_OP_BOOL_ALL ? 0 : 1);
    if (mode != 4) {
        p = load_integer(b, p, 0x8001, 4, mode == 5 ? 2 : 1);
    }
    if (mode == 0) {
        flags = 0x80;
    } else if (mode == 1) {
        flags = 0xc1;
    } else if (mode == 2) {
        dst = 0;
    } else if (mode == 3) {
        src = 0;
    } else if (mode == 4) {
        wanted = FVM_INVALID_ARGUMENT;
    } else {
        wanted = FVM_ERROR;
    }
    p = operation(b, p, op, dst, flags, src, 0x10);
    p = operation(b, p, 0x1f, 0, 0x80, 0x8001, 0);
    return verify(b, p, NULL, 1, wanted, "rejected bool reduction");
}


/* EN: Reject uninitialized binary left operands and cross-bank logic.
 * RU: Отвергнуть неинициализированный левый операнд и логику разных банков. */
static int rejected(unsigned int mode)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t p = 5;

    p = output_parameter(b, p, 1);
    p = load_integer(b, p, 0x8001, 8, 1);
    if (mode == 0) {
        p = operation(b, p, 0x01, 0x8002, 0x80, 0x8001, 0);
    } else if (mode == 1) {
        p = operation(b, p, 0x2d, 0x8002, 0x80, 0x8001, 0);
    } else if (mode == 2) {
        p = operation(b, p, 0x2c, 0, 0x80, 0x8001, 0);
    } else if (mode == 3) {
        p = operation(b, p, 0x38, 0, 0x80, 0x8002, 0);
    } else if (mode == 4) {
        p = operation(b, p, 0x2f, 0x8002, 0x80, 0x8001, 0);
    } else if (mode == 5) {
        p = operation(b, p, 0x3a, 0x8001, 0x80, 0x8002, 0);
    } else if (mode == 6) {
        p = operation(b, p, 0x3a, 0, 0x80, 0x8001, 0);
    } else {
        p = operation(b, p, 0x2f, 0x8001, 0x80, 0, 0);
    }
    p = operation(b, p, 0x1f, 0, 0x80, 0x8001, 0);
    return verify(b, p, NULL, 1, (mode == 2 || mode >= 6) ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT, "bad operand");
}


/* EN: Exercise boundaries, signed division/remainder, logic and bank validation.
 * RU: Проверить границы, знаковые деление/остаток, логику и банки. */
int main(void)
{
    unsigned int i, arity, pattern;
    int ok = 1;
    static const unsigned long bits[] = {
        0, 1, 2, 0x7fffffffUL, 0x80000000UL, 0xffffffffUL, 0xfffffffeUL
    };

    ok = binary(0x01, 0x7ffffffeUL, 1, 0x7fffffffUL, FVM_OK) && ok;
    ok = binary(0x01, 0x7fffffffUL, 1, 0, FVM_ERROR) && ok;
    ok = binary(0x02, 0x80000001UL, 1, 0x80000000UL, FVM_OK) && ok;
    ok = binary(0x02, 0x80000000UL, 1, 0, FVM_ERROR) && ok;
    ok = binary(0x03, 0xfffffff9UL, 3, 0xffffffebUL, FVM_OK) && ok;
    ok = binary(0x03, 0x7fffffffUL, 0x7fffffffUL, 0, FVM_ERROR) && ok;
    ok = binary(0x05, 0xfffffff9UL, 3, 0xfffffffeUL, FVM_OK) && ok;
    ok = binary(0x05, 7, 0xfffffffdUL, 0xfffffffeUL, FVM_OK) && ok;
    ok = binary(0x05, 0x80000000UL, 0xffffffffUL, 0, FVM_ERROR) && ok;
    ok = binary(0x05, 1, 0, 0, FVM_ERROR) && ok;
    ok = binary(0x08, 0xfffffff9UL, 3, 0xffffffffUL, FVM_OK) && ok;
    ok = binary(0x08, 7, 0xfffffffdUL, 1, FVM_OK) && ok;
    ok = binary(0x08, 0x80000000UL, 0xffffffffUL, 0, FVM_OK) && ok;
    ok = binary(0x08, 1, 0, 0, FVM_ERROR) && ok;
    ok = binary(0x09, 0x80000000UL, 0x7fffffffUL, 0x80000000UL, FVM_OK) && ok;
    ok = binary(0x0a, 0x80000000UL, 0x7fffffffUL, 0x7fffffffUL, FVM_OK) && ok;
    ok = binary(0x2d, 2, 0xffffffffUL, 1, FVM_OK) && ok;
    ok = binary(0x2d, 2, 0, 0, FVM_OK) && ok;
    ok = binary(0x2e, 0, 0xffffffffUL, 1, FVM_OK) && ok;
    ok = binary(0x2e, 0, 0, 0, FVM_OK) && ok;
    ok = binary(0x2f, 0, 0, 0, FVM_OK) && ok;
    ok = binary(0x2f, 0, 1, 1, FVM_OK) && ok;
    ok = binary(0x2f, 1, 0, 1, FVM_OK) && ok;
    ok = binary(0x2f, 1, 1, 0, FVM_OK) && ok;
    ok = binary(0x2f, 2, 0, 0, FVM_ERROR) && ok;
    ok = binary(0x2f, 1, 0xffffffffUL, 0, FVM_ERROR) && ok;
    ok = boolean_vector(0x2f, 1, FVM_OK) && ok;
    ok = boolean_vector(0x3a, 1, FVM_OK) && ok;
    ok = boolean_vector(0x3a, 0xffffffffUL, FVM_ERROR) && ok;
    ok = boolean_late_failure(0x2f) && ok;
    ok = boolean_late_failure(0x3a) && ok;
    for (i = 0; i < sizeof(bits) / sizeof(bits[0]); ++i) {
        ok = historical(bits[i]) && ok;
    }
    ok = alias() && ok;
    for (i = 0; i < 8; ++i) {
        ok = rejected(i) && ok;
    }
    for (arity = 2; arity <= 4; ++arity) {
        for (pattern = 0; pattern < (1U << arity); ++pattern) {
            ok = reduce_truth(0x3d, arity, pattern) && ok;
            ok = reduce_truth(FVM_PBJ_OP_BOOL_ALL, arity, pattern) && ok;
        }
    }
    for (i = 0; i < 6; ++i) {
        ok = reduce_rejected(0x3d, i) && ok;
        ok = reduce_rejected(FVM_PBJ_OP_BOOL_ALL, i) && ok;
    }
    if (ok) {
        puts("PBJ checked integer and historical logic cases passed (115)");
    }
    return ok ? 0 : 1;
}
