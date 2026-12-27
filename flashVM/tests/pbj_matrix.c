/* Copyright (c) 2026 bhgv
 * EN: Source-generated matrix declarations/ops, packing, aliasing and rollback.
 * RU: Матричные объявления/операции из исходников, упаковка, alias и откат.
 */
#include <float.h>
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_float.h"


/* EN: Emit typed parameter with explicit wire mask.
 * RU: Записать типизированный параметр с явной маской формата. */
static size_t parameter(unsigned char *bytes, size_t pos, unsigned int qualifier,
    unsigned int type, unsigned int reg, unsigned int mask, const char *name)
{
    size_t n;

    bytes[pos++] = FVM_PBJ_OP_PARAMETER;
    bytes[pos++] = (unsigned char)qualifier;
    bytes[pos++] = (unsigned char)type;
    bytes[pos++] = (unsigned char)reg;
    bytes[pos++] = (unsigned char)(reg >> 8);
    bytes[pos++] = (unsigned char)mask;
    n = strlen(name) + 1;
    memcpy(bytes + pos, name, n);
    return pos + n;
}


/* EN: Emit normal instruction; packed register words are little endian.
 * RU: Записать обычную команду; слова регистров в little endian. */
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


/* EN: Compile, run and compare all output lanes including untouched tail.
 * RU: Скомпилировать, исполнить и сравнить весь выход, включая нетронутый хвост. */
static int execute(const unsigned char *bytes, size_t size, const float *input,
    size_t inputs, const float *expected, unsigned int side, FVM_Result want,
    const char *name)
{
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;
    float output[4] = {321, 321, 321, 321};
    unsigned int i;
    int ok;

    status = fvm_pbj_open(bytes, size, &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    if (want == FVM_UNSUPPORTED || want == FVM_INVALID_ARGUMENT) {
        ok = status != FVM_OK && plan == NULL;
    } else {
        ok = status == FVM_OK && info.input_count == inputs && info.output_count == side;
        if (ok) {
            status = fvm_pbj_float_plan_run(plan, input, inputs, output, side);
            ok = status == want;
            for (i = 0; i < 4; ++i) {
                ok = ok && output[i] == (want == FVM_OK && i < side ? expected[i] : 321.0f);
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


/* EN: Non-symmetric matrices distinguish left and right multiplication.
 * RU: Несимметричные матрицы различают левое и правое умножение. */
static int vector_case(unsigned int side, unsigned int opcode, int overlap)
{
    unsigned char bytes[256] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    float input[20] = {0};
    float expected[4] = {0};
    unsigned int row;
    unsigned int col;
    unsigned int mask;
    unsigned int matrix;
    unsigned int i;
    size_t size = 5;

    mask = (15U << (4 - side)) & 15U;
    /* EN: Overlap cases also exercise noncanonical input qualifiers.
     * RU: Случаи пересечения проверяют также нестандартные входные квалификаторы. */
    size = parameter(bytes, size, overlap ? 255 : 1, side + 3, 0, side, "matrix");
    size = parameter(bytes, size, overlap ? 0 : 1, side, 8, mask, "vector");
    size = parameter(bytes, size, 2, side, 12, mask, "output");
    matrix = 0;
    if (overlap) {
        matrix = 1;
        size = operation(bytes, size, 0x1d, matrix, (side - 1) << 2, 0, 0);
    }
    size = operation(bytes, size, 0x1d, 12, (mask << 4) | (side - 1), 8, 0x1b);
    size = operation(bytes, size, opcode, 12, (mask << 4) | ((side - 1) << 2), matrix, 0);

    for (col = 0; col < side; ++col) {
        for (row = 0; row < side; ++row) {
            input[col * side + row] = (float)(1 + col + 2 * row);
        }
    }
    for (i = 0; i < side; ++i) {
        input[side * side + i] = (float)(i + 1);
    }
    for (i = 0; i < side; ++i) {
        for (col = 0; col < side; ++col) {
            expected[i] += input[side * side + col] *
                input[opcode == 0x22 ? col * side + i : i * side + col];
        }
    }
    return execute(bytes, size, input, side * side + side, expected, side,
        FVM_OK, overlap ? "overlap move + matrix vector" : "matrix vector product");
}


/* EN: A times B then column extraction; reject overflow without publishing.
 * RU: A на B, затем извлечение столбца; переполнение без публикации. */
static int product_case(int overflow, int self)
{
    unsigned char bytes[256] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    float input[10] = {1, 3, 2, 4, 5, 7, 6, 8, 1, 0};
    float expected[2] = {19, 43};
    size_t size = 5;

    size = parameter(bytes, size, 1, 5, 0, 2, "left");
    size = parameter(bytes, size, 1, 5, 1, 2, "right");
    size = parameter(bytes, size, 1, 2, 2, 12, "column");
    size = parameter(bytes, size, 2, 2, 4, 12, "output");
    size = operation(bytes, size, 0x1d, 3, 4, 0, 0);
    size = operation(bytes, size, 0x20, 3, 4, self ? 3 : 1, 0);
    size = operation(bytes, size, 0x1d, 4, 0xc1, 2, 0x1b);
    size = operation(bytes, size, 0x22, 4, 0xc4, 3, 0);
    if (self) {
        expected[0] = 7; expected[1] = 15;
    }
    if (overflow) {
        input[0] = FLT_MAX;
    }
    return execute(bytes, size, input, 10, expected, 2,
        overflow ? FVM_ERROR : FVM_OK, "matrix matrix product");
}


/* EN: Invalid read/write shapes, bounds and overlapping declarations.
 * RU: Неверные формы чтения/записи, границы и пересечение объявлений. */
static int rejected(unsigned int mode)
{
    unsigned char bytes[256] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t size = 5;

    size = parameter(bytes, size, 1, 6, mode == 0 ? 254 : 0, 3, "matrix");
    size = parameter(bytes, size, 1, 3, mode == 1 ? 1 : 8, 14, "vector");
    size = parameter(bytes, size, 2, 3, 12, 14, "output");
    size = operation(bytes, size, 0x1d, 12, 0xe2, 8, 0x1b);
    size = operation(bytes, size, 0x22, 12, mode == 2 ? 0xc8 : 0xe8,
        mode == 3 ? 1 : 0, mode == 4 ? 1 : 0);
    return execute(bytes, size, NULL, 0, NULL, 3, FVM_UNSUPPORTED, "invalid matrix");
}


/* EN: Verify dimensions, both orientations, aliasing and finite failure.
 * RU: Проверить размеры, обе ориентации, alias и конечный отказ. */
int main(void)
{
    unsigned int side;
    unsigned int i;
    int ok = 1;

    for (side = 2; side <= 4; ++side) {
        ok = vector_case(side, 0x21, 0) && ok;
        ok = vector_case(side, 0x22, 0) && ok;
        ok = vector_case(side, 0x22, 1) && ok;
    }
    ok = product_case(0, 0) && ok;
    ok = product_case(0, 1) && ok;
    ok = product_case(1, 0) && ok;
    for (i = 0; i < 5; ++i) {
        ok = rejected(i) && ok;
    }
    if (ok) {
        puts("PBJ matrix cases passed (17)");
    }
    return ok ? 0 : 1;
}
