/* Copyright (c) 2026 bhgv
 * EN: Source-generated PBJ vector reductions/products with alias and domain checks.
 * RU: Векторные редукции/произведения PBJ из исходников с проверками alias и области.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include "flashvm/pbj_float.h"


/* EN: One operation with its packed source/destination and expected result.
 * RU: Одна команда с упакованными источником/назначением и ожидаемым результатом. */
typedef struct VectorCase {
    unsigned char opcode;
    unsigned char source_count;
    unsigned char dest_count;
    unsigned char mode; /* EN: 0 unary, 1 binary, 2 self-swizzled; RU: унарная, бинарная, самоперестановка. */
    unsigned char swizzle;
    float right[4];
    float left[4];
    float expected[4];
    FVM_Result result;
    const char *name;
} VectorCase;


/* EN: R/G/B/A mask for count lanes. / RU: Маска R/G/B/A на count каналов. */
static unsigned int mask(unsigned int count)
{
    return (15U << (4U - count)) & 15U;
}


/* EN: Emit a typed packed float parameter. / RU: Записать упакованный параметр float. */
static size_t parameter(unsigned char *dst, size_t pos, unsigned int q,
    unsigned int reg, unsigned int count, const char *name)
{
    size_t n;

    dst[pos++] = FVM_PBJ_OP_PARAMETER;
    dst[pos++] = (unsigned char)q;
    dst[pos++] = (unsigned char)count;
    dst[pos++] = (unsigned char)reg;
    dst[pos++] = 0;
    dst[pos++] = (unsigned char)mask(count);
    n = strlen(name) + 1;
    memcpy(dst + pos, name, n);
    return pos + n;
}


/* EN: Emit a normal vector record with explicit input count and swizzle.
 * RU: Записать обычную векторную запись с явным числом входов и swizzle. */
static size_t operation(unsigned char *dst, size_t pos, unsigned char op,
    unsigned int source, unsigned int nc, unsigned int target, unsigned int dc,
    unsigned int swizzle)
{
    dst[pos++] = op;
    dst[pos++] = (unsigned char)target;
    dst[pos++] = 0;
    dst[pos++] = (unsigned char)((mask(dc) << 4) | (nc - 1));
    dst[pos++] = (unsigned char)source;
    dst[pos++] = 0;
    dst[pos++] = (unsigned char)swizzle;
    dst[pos++] = 0;
    return pos;
}


/* EN: Build and execute independently. Check whole output even after failure.
 * RU: Независимо построить и исполнить. Проверить весь выход даже при ошибке. */
static int check_case(const VectorCase *test)
{
    unsigned char bytes[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    FVM_Pbj *program = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result status;
    size_t size = 5, i;
    float input[8];
    float output[4] = {123, 123, 123, 123};
    int ok;

    size = parameter(bytes, size, 1, 0, test->source_count, "right");
    if (test->mode == 1) {
        size = parameter(bytes, size, 1, 1, test->dest_count, "left");
    }
    size = parameter(bytes, size, 2, 2, test->dest_count, "output");
    if (test->mode != 0) {
        size = operation(bytes, size, 0x1d, test->mode == 1 ? 1U : 0U,
            test->dest_count, 2, test->dest_count, 0x1b);
    }
    size = operation(bytes, size, test->opcode, test->mode == 2 ? 2U : 0U,
        test->source_count, 2, test->dest_count, test->swizzle);
    status = fvm_pbj_open(bytes, size, &program, NULL);
    if (status == FVM_OK) {
        status = fvm_pbj_float_plan_create(program, &plan, &info);
    }
    fvm_pbj_close(program);
    if (test->result == FVM_UNSUPPORTED) {
        ok = status == FVM_UNSUPPORTED && plan == NULL;
        fvm_pbj_float_plan_destroy(plan);
        if (!ok) {
            fprintf(stderr, "%s: invalid shape was admitted\n", test->name);
        }
        return ok;
    }
    if (status != FVM_OK || info.output_count != test->dest_count ||
        info.input_count != (size_t)test->source_count + (test->mode == 1 ? test->dest_count : 0U)) {
        fprintf(stderr, "%s: plan rejected (%d)\n", test->name, (int)status);
        fvm_pbj_float_plan_destroy(plan);
        return 0;
    }
    for (i = 0; i < test->source_count; ++i) {
        input[i] = test->right[i];
    }
    if (test->mode == 1) {
        for (i = 0; i < test->dest_count; ++i) {
            input[test->source_count + i] = test->left[i];
        }
    }
    status = fvm_pbj_float_plan_run(plan, input, info.input_count, output, info.output_count);
    fvm_pbj_float_plan_destroy(plan);
    ok = status == test->result;
    for (i = 0; i < 4; ++i) {
        ok = ok && (status == FVM_OK && i < test->dest_count ?
            fabs((double)output[i] - test->expected[i]) < 0.00001 : output[i] == 123.0f);
    }
    if (!ok) {
        fprintf(stderr, "%s: status=%d, output=%g %g %g %g\n", test->name, (int)status,
            (double)output[0], (double)output[1], (double)output[2], (double)output[3]);
    }
    return ok;
}


/* EN: Verify reductions, normalization, products and invalid shape/domain.
 * RU: Проверить редукции, нормализацию, произведения и неверную форму/область. */
int main(void)
{
    static const VectorCase cases[] = {
        {0x23, 2, 2, 0, 0x1b, {3,4}, {0}, {0.6f,0.8f}, FVM_OK, "normalize"},
        {0x23, 2, 2, 0, 0x1b, {0,0}, {0}, {0}, FVM_ERROR, "normalize zero"},
        {0x23, 2, 2, 2, 0x40, {3,4}, {0}, {0.8f,0.6f}, FVM_OK, "normalize self-swizzle"},
        {0x24, 4, 1, 0, 0x1b, {1,2,2,0}, {0}, {3}, FVM_OK, "length4 to scalar"},
        {0x24, 2, 4, 0, 0x1b, {3,4}, {0}, {5,5,5,5}, FVM_OK, "length splat"},
        {0x24, 2, 1, 0, 0x1b, {FLT_MAX,FLT_MAX}, {0}, {0}, FVM_ERROR, "length overflow"},
        {0x25, 3, 3, 1, 0x1b, {4,6,3}, {1,2,3}, {5,5,5}, FVM_OK, "distance"},
        {0x26, 3, 3, 1, 0x1b, {4,5,6}, {1,2,3}, {32,32,32}, FVM_OK, "dot"},
        {0x27, 3, 3, 1, 0x1b, {0,1,0}, {1,0,0}, {0,0,1}, FVM_OK, "cross"},
        {0x27, 3, 3, 2, 0x84, {1,2,3}, {0}, {1,7,-5}, FVM_OK, "cross self-swizzle"},
        {0x27, 2, 2, 1, 0x1b, {0,1}, {1,0}, {0}, FVM_UNSUPPORTED, "cross arity"}
    };
    int ok = 1;
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        ok = check_case(&cases[i]) && ok;
    }
    if (ok) {
        puts("PBJ vector reduction/product cases passed");
    }
    return ok ? 0 : 1;
}
