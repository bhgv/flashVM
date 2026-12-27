/* Copyright (c) 2026 bhgv
 * EN: Source-generated structured PBJ, branch assignment and SELECT regression.
 * RU: Регрессия структурного PBJ, инициализации ветвей и SELECT из исходников.
 */
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_sample_plan.h"


/* EN: Emit a float parameter with qualifier, register, arity and one-letter name.
 * RU: Записать float-параметр с квалификатором, регистром, арностью и буквенным именем. */
static size_t parameter(unsigned char *b, size_t p, unsigned int q,
    unsigned int reg, unsigned int count, unsigned char name)
{
    b[p++] = FVM_PBJ_OP_PARAMETER;
    b[p++] = (unsigned char)q;
    b[p++] = (unsigned char)count;
    b[p++] = (unsigned char)reg;
    b[p++] = (unsigned char)(reg >> 8);
    b[p++] = (unsigned char)((15U << (4 - count)) & 15U);
    b[p++] = name;
    b[p++] = 0;
    return p;
}


/* EN: Emit one normal operation, with bank word and explicit swizzle.
 * RU: Записать обычную команду со словом банка и явным swizzle. */
static size_t operation(unsigned char *b, size_t p, unsigned int op,
    unsigned int dst, unsigned int mode, unsigned int src, unsigned int swizzle)
{
    b[p++] = (unsigned char)op;
    b[p++] = (unsigned char)dst;
    b[p++] = (unsigned char)(dst >> 8);
    b[p++] = (unsigned char)mode;
    b[p++] = (unsigned char)src;
    b[p++] = (unsigned char)(src >> 8);
    b[p++] = (unsigned char)swizzle;
    b[p++] = 0;
    return p;
}


/* EN: Emit a source descriptor (LE16 bank word, high-bit lane, zero padding).
 * RU: Записать источник (LE16 банка, канал в старших битах, нулевое заполнение). */
static size_t operand(unsigned char *b, size_t p, unsigned int reg, unsigned int lane)
{
    b[p++] = (unsigned char)reg;
    b[p++] = (unsigned char)(reg >> 8);
    b[p++] = (unsigned char)(lane << 6);
    b[p++] = 0;
    return p;
}


/* EN: Emit one IF/ELSE/ENDIF record. The latter two have no operands.
 * RU: Записать IF/ELSE/ENDIF. Последние две команды не имеют операндов. */
static size_t branch(unsigned char *b, size_t p, unsigned int op,
    unsigned int condition, unsigned int lane)
{
    b[p++] = (unsigned char)op;
    b[p++] = 0;
    b[p++] = 0;
    b[p++] = 0;
    return operand(b, p, condition, lane);
}


/* EN: Emit SELECT with one scalar from each of three source descriptors.
 * RU: Записать SELECT с одним скаляром каждого из трёх источников. */
static size_t select_scalar(unsigned char *b, size_t p, unsigned int dst,
    unsigned int mask, unsigned int condition, unsigned int first, unsigned int second)
{
    b[p++] = FVM_PBJ_OP_SELECT;
    b[p++] = (unsigned char)dst;
    b[p++] = (unsigned char)(dst >> 8);
    b[p++] = (unsigned char)(mask << 4);
    p = operand(b, p, condition, 0);
    p = operand(b, p, first, 0);
    return operand(b, p, second, 0);
}


/* EN: Write signed int bits into one selected integer channel.
 * RU: Записать биты знакового int в один выбранный целый канал. */
static size_t load_int(unsigned char *b, size_t p, unsigned int reg, unsigned long bits)
{
    unsigned int i;

    b[p++] = FVM_PBJ_OP_LOAD;
    b[p++] = (unsigned char)reg;
    b[p++] = (unsigned char)(reg >> 8);
    b[p++] = 0x80;
    for (i = 0; i < 4; ++i) {
        b[p++] = (unsigned char)(bits >> (8 * i));
    }
    return p;
}


/* EN: Compile, evaluate and verify rejection or output including untouched tail.
 * RU: Скомпилировать, исполнить и проверить отказ либо результат с нетронутым хвостом. */
static int verify(const unsigned char *b, size_t p, const float *input, size_t inputs,
    const float *expected, size_t outputs, FVM_Result wanted, const char *name)
{
    FVM_Pbj *source = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result result;
    float output[4] = {321, 321, 321, 321};
    size_t i;
    int ok;

    result = fvm_pbj_open(b, p, &source, NULL);
    if (result == FVM_OK) {
        result = fvm_pbj_float_plan_create(source, &plan, &info);
    }
    fvm_pbj_close(source);
    if (wanted == FVM_UNSUPPORTED || wanted == FVM_INVALID_ARGUMENT) {
        ok = result == wanted && plan == NULL;
    } else {
        ok = result == FVM_OK && info.input_count == inputs && info.output_count == outputs;
        if (ok) {
            result = fvm_pbj_float_plan_run(plan, input, inputs, output, outputs);
            ok = result == wanted;
            for (i = 0; i < 4; ++i) {
                ok = ok && output[i] == (result == FVM_OK && i < outputs ? expected[i] : 321.0f);
            }
        }
    }
    fvm_pbj_float_plan_destroy(plan);
    if (!ok) {
        fprintf(stderr, "%s: result %d, output %g %g %g %g\n", name, (int)result,
            (double)output[0], (double)output[1], (double)output[2], (double)output[3]);
    }
    return ok;
}


/* EN: Nested branches choose x/y; the outer nonzero condition includes -1 and 2.
 * RU: Вложенные ветви выбирают x/y; внешнее ненулевое условие включает -1 и 2. */
static int nested(void)
{
    unsigned char b[256] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    float input[4] = {0, 0, 7, 9};
    float expected;
    size_t p = 5;
    int ok = 1;

    p = parameter(b, p, 1, 0, 4, 'x');
    p = parameter(b, p, 2, 1, 1, 'y');
    p = operation(b, p, 0x1e, 0x8000, 0xc1, 0, 0x10);
    p = branch(b, p, FVM_PBJ_OP_IF, 0x8000, 0);
    p = branch(b, p, FVM_PBJ_OP_IF, 0x8000, 1);
    p = operation(b, p, 0x1d, 1, 0x80, 0, 0x80);
    p = branch(b, p, FVM_PBJ_OP_ELSE, 0, 0);
    p = operation(b, p, 0x1d, 1, 0x80, 0, 0xc0);
    p = branch(b, p, FVM_PBJ_OP_ENDIF, 0, 0);
    p = branch(b, p, FVM_PBJ_OP_ELSE, 0, 0);
    p = operation(b, p, 0x1d, 1, 0x80, 0, 0);
    p = branch(b, p, FVM_PBJ_OP_ENDIF, 0, 0);
    expected = 0;
    ok = verify(b, p, input, 4, &expected, 1, FVM_OK, "outer false") && ok;
    input[0] = -1;
    expected = 9;
    ok = verify(b, p, input, 4, &expected, 1, FVM_OK, "inner false") && ok;
    input[0] = 2;
    input[1] = -2;
    expected = 7;
    return verify(b, p, input, 4, &expected, 1, FVM_OK, "both true") && ok;
}


/* EN: No-ELSE IF must preserve prior assignment and not execute skipped errors.
 * RU: IF без ELSE сохраняет прежнюю инициализацию и не исполняет пропущенные ошибки. */
static int skipped_error(void)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    float input[2] = {0, 0};
    const float expected = 0;
    size_t p = 5;
    int ok;

    p = parameter(b, p, 1, 0, 2, 'x');
    p = parameter(b, p, 2, 1, 1, 'y');
    p = operation(b, p, 0x1d, 1, 0x80, 0, 0x40);
    p = operation(b, p, 0x1e, 0x8000, 0x80, 0, 0);
    p = branch(b, p, FVM_PBJ_OP_IF, 0x8000, 0);
    p = operation(b, p, 0x05, 1, 0x80, 0, 0x40);
    p = branch(b, p, FVM_PBJ_OP_ENDIF, 0, 0);
    ok = verify(b, p, input, 2, &expected, 1, FVM_OK, "skipped division by zero");
    input[0] = 1;
    return verify(b, p, input, 2, &expected, 1, FVM_ERROR, "executed division by zero") && ok;
}


/* EN: True branch assignments must not leak into alternate path or join.
 * RU: Инициализация истинной ветви не просачивается в альтернативу или слияние. */
static int bad_join(unsigned int mode)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t p = 5;

    p = parameter(b, p, 1, 0, 1, 'x');
    p = parameter(b, p, 2, 1, 1, 'y');
    p = load_int(b, p, 0x8000, 1);
    p = branch(b, p, FVM_PBJ_OP_IF, 0x8000, 0);
    if (mode == 0) {
        p = operation(b, p, 0x1d, 1, 0x80, 0, 0);
    } else {
        p = load_int(b, p, 0x8001, 7);
    }
    if (mode == 2) {
        p = branch(b, p, FVM_PBJ_OP_ELSE, 0, 0);
        p = operation(b, p, 0x1f, 1, 0x80, 0x8001, 0);
    }
    p = branch(b, p, FVM_PBJ_OP_ENDIF, 0, 0);
    if (mode == 1) {
        p = operation(b, p, 0x1f, 1, 0x80, 0x8001, 0);
    }
    return verify(b, p, NULL, 0, NULL, 1, FVM_INVALID_ARGUMENT, "bad branch join");
}


/* EN: SELECT treats only 1 as true; scalar expands into both destination lanes.
 * RU: SELECT считает истинной только 1; скаляр размножается в оба канала. */
static int selection(unsigned long condition, int integer, float expected_value)
{
    unsigned char b[160] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    const float input[2] = {7, 9};
    float expected[2];
    size_t p = 5;

    expected[0] = expected_value;
    expected[1] = expected_value;
    p = parameter(b, p, 1, 0, 1, 'x');
    p = parameter(b, p, 1, 1, 1, 'z');
    p = parameter(b, p, 2, 2, 2, 'y');
    p = load_int(b, p, 0x8000, condition);
    if (integer) {
        p = load_int(b, p, 0x8001, 7);
        p = load_int(b, p, 0x8002, 9);
        p = select_scalar(b, p, 0x8000, 12, 0x8000, 0x8001, 0x8002);
        p = operation(b, p, 0x1f, 2, 0xc1, 0x8000, 0x10);
    } else {
        p = select_scalar(b, p, 0, 12, 0x8000, 0, 1);
        p = operation(b, p, 0x1d, 2, 0xc1, 0, 0x10);
    }
    return verify(b, p, input, 2, expected, 2, FVM_OK, "SELECT scalar broadcast");
}


/* EN: Reject malformed or uninitialized branch/select operands before execution.
 * RU: Отклонить неверные или неинициализированные операнды до исполнения. */
static int rejected(unsigned int mode)
{
    unsigned char b[128] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t p = 5;

    p = parameter(b, p, 1, 0, 1, 'x');
    p = parameter(b, p, 2, 1, 1, 'y');
    if (mode < 3) {
        p = branch(b, p, FVM_PBJ_OP_IF, mode == 0 ? 0x8000 : mode == 1 ? 0 : 0x8100, 0);
        p = branch(b, p, FVM_PBJ_OP_ENDIF, 0, 0);
        p = operation(b, p, 0x1d, 1, 0x80, 0, 0);
    } else {
        p = load_int(b, p, 0x8000, 1);
        p = select_scalar(b, p, 1, 8, 0x8000, 0, mode == 3 ? 2 : 0x8000);
    }
    return verify(b, p, NULL, 0, NULL, 1,
        mode == 0 || mode == 3 ? FVM_INVALID_ARGUMENT : FVM_UNSUPPORTED, "bad operand");
}


/* EN: Exercise maximum structural nesting and rejection one level beyond it.
 * RU: Проверить максимальную вложенность и отказ на один уровень глубже. */
static int depth(unsigned int levels)
{
    unsigned char b[1200] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    const float input = 7;
    size_t p = 5;
    unsigned int i;

    p = parameter(b, p, 1, 0, 1, 'x');
    p = parameter(b, p, 2, 1, 1, 'y');
    p = operation(b, p, 0x1d, 1, 0x80, 0, 0);
    p = load_int(b, p, 0x8000, 1);
    for (i = 0; i < levels; ++i) {
        p = branch(b, p, FVM_PBJ_OP_IF, 0x8000, 0);
    }
    p = operation(b, p, 0x1d, 1, 0x80, 0, 0);
    for (i = 0; i < levels; ++i) {
        p = branch(b, p, FVM_PBJ_OP_ENDIF, 0, 0);
    }
    return verify(b, p, &input, 1, &input, 1,
        levels <= FVM_PBJ_MAX_NESTING ? FVM_OK : FVM_INVALID_ARGUMENT, "nesting limit");
}


/* EN: Count an invoked sample and reject it; chosen arm alone may call this host.
 * RU: Считать вызов выборки и отказать; только выбранная ветвь может вызвать хост. */
static FVM_Result failing_sample(void *opaque, unsigned int image_index,
    FVM_PbjTextureFilter filter, float x, float y, float *result, size_t count)
{
    size_t *calls = (size_t *)opaque;

    ++*calls;
    (void)image_index;
    (void)filter;
    (void)x;
    (void)y;
    (void)result;
    (void)count;
    return FVM_NOT_FOUND;
}


/* EN: A sampled plan must not call the host in an unselected branch.
 * RU: Текстурный план не должен вызывать хост в пропущенной ветви. */
static int skipped_sample(void)
{
    unsigned char b[160] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    FVM_Pbj *source = NULL;
    FVM_PbjFloatPlan *plan = NULL;
    FVM_PbjFloatInfo info;
    FVM_Result result;
    float input[3] = {0, 7, 9};
    float output = -1;
    size_t calls = 0;
    size_t p = 5;
    int ok;

    p = parameter(b, p, 1, 0, 3, 'x');
    p = parameter(b, p, 2, 1, 1, 'y');
    b[p++] = FVM_PBJ_OP_TEXTURE;
    b[p++] = 7;
    b[p++] = 1;
    b[p++] = 't';
    b[p++] = 0;
    p = operation(b, p, 0x1d, 1, 0x80, 0, 0x40);
    p = operation(b, p, 0x1e, 0x8000, 0x80, 0, 0);
    p = branch(b, p, FVM_PBJ_OP_IF, 0x8000, 0);
    p = operation(b, p, FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0x80, 0, 0x60);
    b[p - 1] = 7;
    p = branch(b, p, FVM_PBJ_OP_ENDIF, 0, 0);
    result = fvm_pbj_open(b, p, &source, NULL);
    if (result == FVM_OK) {
        result = fvm_pbj_float_plan_create_sampled(source, &plan, &info);
    }
    fvm_pbj_close(source);
    if (result != FVM_OK) {
        return 0;
    }
    result = fvm_pbj_float_plan_run_sampled(plan, input, 3, failing_sample, &calls, &output, 1);
    ok = result == FVM_OK && calls == 0 && output == 7;
    input[0] = 1;
    result = fvm_pbj_float_plan_run_sampled(plan, input, 3, failing_sample, &calls, &output, 1);
    ok = ok && result == FVM_NOT_FOUND && calls == 1 && output == 7;
    fvm_pbj_float_plan_destroy(plan);
    if (!ok) {
        fprintf(stderr, "sampled branch: result %d, calls %lu, output %g\n",
            (int)result, (unsigned long)calls, (double)output);
    }
    return ok;
}


/* EN: Mutate each observed padding byte independently, then together.
 * The authored stream still chooses the right lanes; a semantic error
 * in the condition bank remains rejected even with nonzero padding.
 * RU: Изменить каждый подтверждённый байт заполнения по отдельности,
 * затем все вместе. Поток сохраняет выбор каналов; ошибка банка условия
 * отвергается и при ненулевом заполнении. */
static int padding_cases(void)
{
    unsigned char b[200] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0};
    size_t offsets[22];
    const float input[3] = {1, 7, 9};
    const float expected[2] = {7, 7};
    size_t p = 5;
    size_t condition;
    size_t n = 0;
    size_t i;
    int ok = 1;

    p = parameter(b, p, 1, 0, 3, 'x');
    p = parameter(b, p, 2, 1, 2, 'y');
    p = load_int(b, p, 0x8001, 1);
    /* EN: Test ordinary int MOV as well as float MOV.
     * RU: Проверить обычную целую MOV наряду с float MOV. */
    p = operation(b, p, 0x1d, 0x8000, 0x80, 0x8001, 0);
    b[p - 1] = 0xa5;
    condition = p + 5;
    offsets[n++] = p + 1;
    offsets[n++] = p + 2;
    offsets[n++] = p + 3;
    offsets[n++] = p + 7;
    p = branch(b, p, FVM_PBJ_OP_IF, 0x8000, 0);
    p = operation(b, p, 0x1d, 1, 0x80, 0, 0x40);
    offsets[n++] = p - 1;
    for (i = 1; i < 8; ++i) {
        offsets[n++] = p + i;
    }
    p = branch(b, p, FVM_PBJ_OP_ELSE, 0, 0);
    p = operation(b, p, 0x1d, 1, 0x80, 0, 0x80);
    for (i = 1; i < 8; ++i) {
        offsets[n++] = p + i;
    }
    p = branch(b, p, FVM_PBJ_OP_ENDIF, 0, 0);
    offsets[n++] = p + 7;
    offsets[n++] = p + 11;
    offsets[n++] = p + 15;
    p = select_scalar(b, p, 1, 4, 0x8000, 0, 0);
    /* EN: SELECT chooses x.g or x.b via two independent scalar descriptors.
     * RU: SELECT выбирает x.g или x.b через независимые описания скаляров. */
    b[p - 6] = 0x40;
    b[p - 2] = 0x80;
    for (i = 0; i < n; ++i) {
        b[offsets[i]] = (unsigned char)(i + 1);
        ok = verify(b, p, input, 3, expected, 2, FVM_OK, "single padding") && ok;
        b[offsets[i]] = 0;
    }
    for (i = 0; i < n; ++i) {
        b[offsets[i]] = 0xff;
    }
    ok = verify(b, p, input, 3, expected, 2, FVM_OK, "combined padding") && ok;
    b[condition] = 0;
    return verify(b, p, NULL, 0, NULL, 2, FVM_UNSUPPORTED, "condition bank") && ok;
}


/* EN: Run independent path, condition, aliasing and rejection cases.
 * RU: Проверить независимые пути, условия, совмещение операндов и ошибки. */
int main(void)
{
    unsigned int i;
    int ok = nested();

    ok = skipped_error() && ok;
    for (i = 0; i < 3; ++i) {
        ok = bad_join(i) && ok;
    }
    for (i = 0; i < 2; ++i) {
        ok = selection(0, i != 0, 9) && ok;
        ok = selection(1, i != 0, 7) && ok;
        ok = selection(2, i != 0, 9) && ok;
        ok = selection(0xffffffffUL, i != 0, 9) && ok;
    }
    for (i = 0; i < 5; ++i) {
        ok = rejected(i) && ok;
    }
    ok = depth(FVM_PBJ_MAX_NESTING) && ok;
    ok = depth(FVM_PBJ_MAX_NESTING + 1) && ok;
    ok = skipped_sample() && ok;
    ok = padding_cases() && ok;
    if (ok) {
        puts("PBJ structured branch, SELECT and padding cases passed (49)");
    }
    return ok ? 0 : 1;
}
