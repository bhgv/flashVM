/* Copyright (c) 2026 bhgv
 * EN: Source-generated scalar PBJ math with finite-domain rollback checks.
 * RU: Скалярная математика PBJ из исходников с проверкой отката вне области.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include "flashvm/pbj_float.h"


/* EN: One explicit opcode case; right is unary input or binary RHS.
 * RU: Один случай кода; right — унарный вход либо правый операнд. */
typedef struct MathCase {
    unsigned char opcode;
    int binary;
    float left;
    float right;
    float expected;
    FVM_Result result;
    const char *name;
} MathCase;


/* EN: Emit a scalar parameter. / RU: Записать скалярный параметр. */
static size_t parameter(unsigned char *dst, size_t pos, unsigned int q,
                        unsigned int reg, const char *name)
{
    size_t n;

    dst[pos++] = FVM_PBJ_OP_PARAMETER;
    dst[pos++] = (unsigned char)q;
    dst[pos++] = 1;
    dst[pos++] = (unsigned char)reg;
    dst[pos++] = 0;
    dst[pos++] = 8;
    n = strlen(name) + 1;
    memcpy(dst + pos, name, n);
    return pos + n;
}


/* EN: Emit a normal scalar operation with R lane and no extensions.
 * RU: Записать обычную скалярную команду канала R без расширений. */
static size_t operation(unsigned char *dst, size_t pos, unsigned char op,
                        unsigned int source, unsigned int target)
{
    dst[pos++] = op;
    dst[pos++] = (unsigned char)target;
    dst[pos++] = 0;
    dst[pos++] = 0x80;
    dst[pos++] = (unsigned char)source;
    dst[pos++] = 0;
    dst[pos++] = 0;
    dst[pos++] = 0;
    return pos;
}


/* EN: Build one plan and execute it with the requested domain inputs.
 * RU: Построить один план и выполнить с заданными входами области. */
static int check_case(const MathCase *test)
{
    unsigned char bytes[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;
    size_t size = 5;
    float input[2];
    float output = 123.0f;
    int ok;

    size = parameter(bytes, size, 1, 0, "right");
    if (test->binary) {
        size = parameter(bytes, size, 1, 1, "left");
    }
    size = parameter(bytes, size, 2, 2, "output");
    if (test->binary) {
        size = operation(bytes, size, 0x1d, 1, 2);
    }
    size = operation(bytes, size, test->opcode, 0, 2);
    status = fvm_pbj_open(bytes, size, &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    program = NULL;
    if (status != FVM_OK || info.input_count != (test->binary ? 2U : 1U) || info.output_count != 1) {
        fprintf(stderr, "%s: plan rejected (%d)\n", test->name, (int)status);
        fvm_pbj_float_plan_destroy(plan);
        return 0;
    }
    input[0] = test->right;
    input[1] = test->left;
    status = fvm_pbj_float_plan_run(plan, input, info.input_count, &output, 1);
    fvm_pbj_float_plan_destroy(plan);
    ok = status == test->result && (status == FVM_OK ?
        fabs((double)output - test->expected) < 0.00001 : output == 123.0f);
    if (!ok) {
        fprintf(stderr, "%s: status=%d, output=%g expected=%g\n", test->name,
                (int)status, (double)output, (double)test->expected);
    }
    return ok;
}


/* EN: Cover operand order, negative fractions and explicit domain failures.
 * RU: Покрыть порядок операндов, отрицательные дроби и явные ошибки области. */
int main(void)
{
    static const MathCase cases[] = {
        {0x06, 1, 1, 0, 1.57079633f, FVM_OK, "atan2"},
        {0x06, 1, 0, 0, 0, FVM_ERROR, "atan2 origin"},
        {0x07, 1, 2, 3, 8, FVM_OK, "pow"},
        {0x07, 1, -2, 0.5f, 0, FVM_ERROR, "pow negative"},
        {0x07, 1, 0, 0, 0, FVM_ERROR, "pow zero"},
        {0x08, 1, -5.5f, 2, -1.5f, FVM_OK, "mod negative"},
        {0x08, 1, 5, 0, 0, FVM_ERROR, "mod zero"},
        {0x0b, 1, 1, 2, 0, FVM_OK, "step below"},
        {0x0b, 1, 2, 2, 1, FVM_OK, "step equal"},
        {0x0b, 1, 3, 2, 1, FVM_OK, "step above"},
        {0x0c, 0, 0, 0, 0, FVM_OK, "sin"},
        {0x0d, 0, 0, 0, 1, FVM_OK, "cos"},
        {0x0e, 0, 0, 0, 0, FVM_OK, "tan"},
        {0x0f, 0, 0, 1, 1.57079633f, FVM_OK, "asin"},
        {0x0f, 0, 0, 2, 0, FVM_ERROR, "asin outside"},
        {0x10, 0, 0, 0, 1.57079633f, FVM_OK, "acos"},
        {0x10, 0, 0, -2, 0, FVM_ERROR, "acos outside"},
        {0x11, 0, 0, 1, 0.78539816f, FVM_OK, "atan"},
        {0x12, 0, 0, 0, 1, FVM_OK, "exp"},
        {0x12, 0, 0, 1000, 0, FVM_ERROR, "exp overflow"},
        {0x13, 0, 0, 3, 8, FVM_OK, "exp2"},
        {0x13, 0, 0, 1000, 0, FVM_ERROR, "exp2 overflow"},
        {0x14, 0, 0, 1, 0, FVM_OK, "log"},
        {0x14, 0, 0, 0, 0, FVM_ERROR, "log zero"},
        {0x15, 0, 0, 8, 3, FVM_OK, "log2"},
        {0x15, 0, 0, -1, 0, FVM_ERROR, "log2 negative"},
        {0x16, 0, 0, 9, 3, FVM_OK, "sqrt"},
        {0x16, 0, 0, -1, 0, FVM_ERROR, "sqrt negative"},
        {0x17, 0, 0, 4, 0.5f, FVM_OK, "rsqrt"},
        {0x17, 0, 0, 0, 0, FVM_ERROR, "rsqrt zero"},
        {0x19, 0, 0, -4, -1, FVM_OK, "sign negative"},
        {0x19, 0, 0, 0, 0, FVM_OK, "sign zero"},
        {0x19, 0, 0, 4, 1, FVM_OK, "sign positive"},
        {0x1c, 0, 0, -1.25f, 0.75f, FVM_OK, "fract negative"},
        {0x1c, 0, 0, 1.25f, 0.25f, FVM_OK, "fract positive"}
    };
    size_t i;
    int ok = 1;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        ok = check_case(&cases[i]) && ok;
    }
    if (ok) {
        printf("PBJ finite math: %lu cases passed\n",
               (unsigned long)(sizeof(cases) / sizeof(cases[0])));
    }
    return ok ? 0 : 1;
}
