/* Copyright (c) 2026 bhgv
 * EN: Source-built scalar/vector PBJ plans and optional independent corpus.
 * RU: Скалярные/векторные PBJ-планы из исходников и необязательный независимый корпус.
 */

#include <stdio.h>
#include <string.h>
#include <float.h>
#include "flashvm/pbj_float.h"

#define TEST_MOV 0x1d  /* EN: Copy; RU: копирование. */
#define TEST_MUL 0x03  /* EN: Multiply; RU: умножение. */
#define TEST_DIV 0x05  /* EN: Divide; RU: деление. */
#define TEST_RG 12     /* EN: R/G channel mask; RU: маска каналов R/G. */
#define TEST_RG_ORDER 0x10 /* EN: Source R,G; RU: источник R,G. */
#define TEST_GR_ORDER 0x40 /* EN: Source G,R; RU: источник G,R. */


/* EN: Report failed condition with a specific test label.
 * RU: Сообщить ошибочное условие с конкретным именем теста.
 */
static int check(int condition, const char *label)
{
    if (!condition) {
        fprintf(stderr, "PBJ float: %s\n", label);
        return 0;
    }
    return 1;
}


/* EN: Write version-one record to dst at pos; caller supplies capacity.
 * RU: Записать версию 1 в dst с pos; вызывающий обеспечивает ёмкость.
 */
static size_t version(unsigned char *dst, size_t pos)
{
    dst[pos++] = FVM_PBJ_OP_VERSION;
    dst[pos++] = 1;
    memset(dst + pos, 0, 3);
    return pos + 3;
}


/* EN: Write float2 register declaration q/reg with RG mask and name.
 * RU: Записать объявление float2 q/reg с маской RG и именем name.
 */
static size_t parameter(unsigned char *dst, size_t pos, unsigned int q,
                        unsigned int reg, const char *name)
{
    size_t n;

    dst[pos++] = FVM_PBJ_OP_PARAMETER;
    dst[pos++] = (unsigned char)q;
    dst[pos++] = 2;
    dst[pos++] = (unsigned char)(reg & 255U);
    dst[pos++] = (unsigned char)(reg >> 8);
    dst[pos++] = TEST_RG;
    n = strlen(name) + 1;
    memcpy(dst + pos, name, n);
    return pos + n;
}


/* EN: Write one RG binary or unary instruction with explicit source swizzle.
 * RU: Записать одну RG-команду с явным swizzle источника.
 */
static size_t operation(unsigned char *dst, size_t pos, unsigned int op,
                        unsigned int dest_reg, unsigned int source_reg,
                        unsigned int swizzle)
{
    dst[pos++] = (unsigned char)op;
    dst[pos++] = (unsigned char)(dest_reg & 255U);
    dst[pos++] = (unsigned char)(dest_reg >> 8);
    dst[pos++] = (unsigned char)((TEST_RG << 4) | 1);
    dst[pos++] = (unsigned char)(source_reg & 255U);
    dst[pos++] = (unsigned char)(source_reg >> 8);
    dst[pos++] = (unsigned char)swizzle;
    dst[pos++] = 0;
    return pos;
}


/* EN: Load binary32 raw word into RG of reg; encode immediate big-endian.
 * RU: Загрузить слово binary32 в RG регистра reg; константа big-endian.
 */
static size_t load_value(unsigned char *dst, size_t pos, unsigned int reg,
                         unsigned long word)
{
    unsigned int shift;

    dst[pos++] = FVM_PBJ_OP_LOAD;
    dst[pos++] = (unsigned char)(reg & 255U);
    dst[pos++] = (unsigned char)(reg >> 8);
    dst[pos++] = TEST_RG << 4;
    for (shift = 24; ; shift -= 8) {
        dst[pos++] = (unsigned char)(word >> shift);
        if (shift == 0) {
            break;
        }
    }
    return pos;
}


/* EN: Generate input -> swapped copy -> self-swap -> multiply by a constant.
 * When divide is true, use the input itself as divisor instead. Return size.
 * RU: Сформировать вход -> копию с перестановкой -> самоперестановку -> умножение.
 * При divide использовать сам вход как делитель. Вернуть длину.
 */
static size_t fixture(unsigned char *dst, int divide)
{
    size_t pos;

    pos = version(dst, 0);
    pos = parameter(dst, pos, 1, 1, "input");
    pos = parameter(dst, pos, 2, 0, "output");
    pos = operation(dst, pos, TEST_MOV, 0, 1, TEST_GR_ORDER);
    pos = operation(dst, pos, TEST_MOV, 0, 0, TEST_GR_ORDER);
    if (divide) {
        pos = operation(dst, pos, TEST_DIV, 0, 1, TEST_RG_ORDER);
    } else {
        pos = load_value(dst, pos, 2, 0x40000000UL); /* EN: 2.0; RU: 2.0. */
        pos = operation(dst, pos, TEST_MUL, 0, 2, TEST_RG_ORDER);
    }
    return pos;
}


/* EN: Open and create plan, then destroy original directory before returning.
 * On failure return NULL; info belongs to caller.
 * RU: Открыть и создать план, уничтожить исходный каталог перед возвратом.
 * При ошибке вернуть NULL; info принадлежит вызывающему.
 */
static FVM_PbjFloatPlan *create(const unsigned char *data, size_t size,
                               FVM_PbjFloatInfo *info)
{
    FVM_Pbj *source;
    FVM_PbjFloatPlan *plan;

    source = NULL;
    plan = NULL;
    if (fvm_pbj_open(data, size, &source, NULL) != FVM_OK) {
        return NULL;
    }
    if (fvm_pbj_float_plan_create(source, &plan, info) != FVM_OK) {
        plan = NULL;
    }
    fvm_pbj_close(source);
    return plan;
}


/* EN: Check decoded swizzle snapshot, independent plan ownership, repeated
 * calls, overlapping arrays, and transactional numeric/argument failure.
 * RU: Проверить снимок swizzle, независимое владение планом, повторные вызовы,
 * пересечение массивов и транзакционные числовые ошибки/аргументы.
 */
static int evaluate(void)
{
    unsigned char data[128];
    FVM_PbjFloatPlan *plan;
    FVM_PbjFloatInfo info;
    float values[2];
    float result[2];
    size_t size;
    int ok;

    size = fixture(data, 0);
    plan = create(data, size, &info);
    if (!check(plan != NULL, "compile float plan")) {
        return 0;
    }
    memset(data, 0, size);
    ok = check(info.input_count == 2 && info.output_count == 2 &&
               info.operation_count == 4, "plan arity and length");
    values[0] = 3.0f;
    values[1] = 5.0f;
    ok = check(fvm_pbj_float_plan_run(plan, values, 2, result, 2) == FVM_OK &&
               result[0] == 6.0f && result[1] == 10.0f,
               "two swaps and multiply") && ok;
    ok = check(fvm_pbj_float_plan_run(plan, values, 2, values, 2) == FVM_OK &&
               values[0] == 6.0f && values[1] == 10.0f,
               "overlapping input and output") && ok;
    result[0] = 91.0f;
    result[1] = 92.0f;
    values[0] = FLT_MAX;
    ok = check(fvm_pbj_float_plan_run(plan, values, 2, result, 2) == FVM_ERROR &&
               result[0] == 91.0f && result[1] == 92.0f, "numeric overflow unchanged") && ok;
    ok = check(fvm_pbj_float_plan_run(plan, values, 1, result, 2) == FVM_INVALID_ARGUMENT &&
               result[0] == 91.0f && result[1] == 92.0f, "arity unchanged") && ok;
    fvm_pbj_float_plan_destroy(plan);

    size = fixture(data, 1);
    plan = create(data, size, &info);
    if (!check(plan != NULL, "compile divide plan")) {
        return 0;
    }
    values[0] = 1.0f;
    values[1] = 0.0f;
    ok = check(fvm_pbj_float_plan_run(plan, values, 2, result, 2) == FVM_ERROR &&
               result[0] == 91.0f && result[1] == 92.0f,
               "zero divisor unchanged") && ok;
    fvm_pbj_float_plan_destroy(plan);
    fvm_pbj_float_plan_destroy(NULL);
    return ok;
}


/* EN: Require structurally admitted data, but semantic plan rejection with
 * unchanged output and info. Caller supplies expected status.
 * RU: Требовать приём структуры data, но отказ плана без изменения out/info.
 * Вызывающий указывает ожидаемый статус.
 */
static int reject(const unsigned char *data, size_t size, FVM_Result expected)
{
    FVM_Pbj *source;
    FVM_PbjFloatPlan *plan;
    FVM_PbjFloatInfo info;
    FVM_Result result;
    int ok;

    source = NULL;
    plan = NULL;
    info.input_count = 123;
    info.output_count = 456;
    info.operation_count = 789;
    if (fvm_pbj_open(data, size, &source, NULL) != FVM_OK) {
        return check(0, "structural parser must admit semantic fixture");
    }
    result = fvm_pbj_float_plan_create(source, &plan, &info);
    ok = check(result == expected && plan == NULL && info.input_count == 123 &&
               info.output_count == 456 && info.operation_count == 789,
               "plan rejection leaves outputs unchanged");
    fvm_pbj_float_plan_destroy(plan);
    fvm_pbj_close(source);
    return ok;
}


/* EN: Test incomplete output, uninitialized source/destination, independent
 * integer-bank initialization and nonfinite constant independently of framing.
 * RU: Проверить незаписанный выход, неинициализированные операнды,
 * независимую инициализацию int-банка и неконечную константу отдельно от структуры.
 */
static int semantic_rejection(void)
{
    unsigned char data[128];
    size_t start;
    size_t size;
    int ok;

    start = version(data, 0);
    start = parameter(data, start, 2, 0, "output");
    size = operation(data, start, TEST_MOV, 0, 1, TEST_RG_ORDER);
    ok = reject(data, size, FVM_INVALID_ARGUMENT);
    size = load_value(data, start, 1, 0x40000000UL);
    size = operation(data, size, TEST_MUL, 0, 1, TEST_RG_ORDER);
    ok = reject(data, size, FVM_INVALID_ARGUMENT) && ok;
    size = load_value(data, start, 1, 0x40000000UL);
    ok = reject(data, size, FVM_INVALID_ARGUMENT) && ok;
    size = load_value(data, start, 0x8000U, 0x40000000UL);
    ok = reject(data, size, FVM_INVALID_ARGUMENT) && ok;
    size = load_value(data, start, 0, 0x7f800000UL);
    ok = reject(data, size, FVM_UNSUPPORTED) && ok;
    size = load_value(data, start, FVM_PBJ_FLOAT_REGISTERS, 0x40000000UL);
    ok = reject(data, size, FVM_UNSUPPORTED) && ok;
    return ok;
}


/* EN: Test 255 input aliases and independent output ordering, arity,
 * overlapping claims, no output and uninitialized selected output.
 * RU: 255 вариантов входа и порядок/арность выхода, пересечение
 * объявлений, отсутствие выхода и неинициализированный выбранный выход.
 */
static int declarations(void)
{
    unsigned char data[160];
    FVM_PbjFloatPlan *plan;
    FVM_PbjFloatInfo info;
    size_t pos;
    size_t first;
    size_t last;
    size_t size;
    unsigned int q;
    float input[2] = {3.0f, 5.0f};
    float result[2];
    int ok = 1;

    for (q = 0; q <= 255; ++q) {
        if (q == 2) {
            continue;
        }
        size = fixture(data, 0);
        data[6] = (unsigned char)q;
        plan = create(data, size, &info);
        if (!check(plan != NULL, "compile input qualifier alias")) {
            return 0;
        }
        ok = check(info.input_count == 2 && info.output_count == 2 &&
            fvm_pbj_float_plan_run(plan, input, 2, result, 2) == FVM_OK &&
            result[0] == 6.0f && result[1] == 10.0f, "execute qualifier alias") && ok;
        fvm_pbj_float_plan_destroy(plan);
    }
    first = version(data, 0);
    pos = parameter(data, first, 2, 9, "first");
    pos = parameter(data, pos, 2, 5, "middle");
    last = pos;
    pos = parameter(data, pos, 2, 3, "last");
    data[last + 2] = 1;
    data[last + 5] = 8;
    size = load_value(data, pos, 9, 0x40000000UL);
    size = load_value(data, size, 3, 0x40800000UL);
    plan = create(data, size, &info);
    if (!check(plan != NULL, "three output declarations")) {
        return 0;
    }
    ok = check(info.input_count == 0 && info.output_count == 1 &&
        fvm_pbj_float_plan_run(plan, NULL, 0, result, 1) == FVM_OK &&
        result[0] == 4.0f, "last scalar output, other outputs not exposed") && ok;
    fvm_pbj_float_plan_destroy(plan);
    ok = reject(data, size - 8, FVM_INVALID_ARGUMENT) && ok;
    data[last + 3] = 9;
    ok = reject(data, size, FVM_INVALID_ARGUMENT) && ok;
    pos = parameter(data, first, 3, 1, "input");
    size = load_value(data, pos, 3, 0x40000000UL);
    ok = reject(data, size, FVM_INVALID_ARGUMENT) && ok;
    return ok;
}


/* EN: Read a small independent fixture from external path; check output
 * arity and raw float cells. No file is written or required by base CTest.
 * RU: Прочитать маленькую независимую фикстуру из внешнего path; проверить
 * арность выхода и сырые float-ячейки. Базовый CTest не требует файлов.
 */
static int external(const char *path, size_t arity, int multiple)
{
    unsigned char data[4096];
    FVM_PbjFloatInfo info;
    FVM_PbjFloatPlan *plan;
    FILE *file;
    size_t size;
    size_t i;
    float output[4];
    float expected;
    int ok;

    file = fopen(path, "rb");
    if (!check(file != NULL, "open pinned external fixture")) {
        return 0;
    }
    size = fread(data, 1, sizeof(data), file);
    ok = check(!ferror(file) && size < sizeof(data) && feof(file),
               "complete bounded fixture");
    fclose(file);
    if (!ok) {
        return 0;
    }
    plan = create(data, size, &info);
    if (!check(plan != NULL, "external PBJ compile")) {
        return 0;
    }
    ok = check(info.input_count == 0 && info.output_count == arity &&
               fvm_pbj_float_plan_run(plan, NULL, 0, output, arity) == FVM_OK,
               "external raw output arity");
    if (ok) {
        for (i = 0; i < arity; ++i) {
            expected = multiple ? (i == 3 ? 1.0f : 0.6f) :
                ((arity >= 3 && i == 1) ? 0.0f : 1.0f);
            ok = check(output[i] == expected, "external output value") && ok;
        }
    }
    fvm_pbj_float_plan_destroy(plan);
    if (ok) {
        printf("External PBJ: %lu float cells passed\n", (unsigned long)arity);
    }
    return ok;
}


/* EN: Run native cases; optional pinned multiple-output path, or four arity
 * paths plus optional multiple-output path.
 * RU: Запустить нативные случаи; необязательный внешний путь нескольких выходов, или четыре пути по арности
 * плюс необязательный путь нескольких выходов.
 */
int main(int argc, char **argv)
{
    int ok;
    int i;

    ok = evaluate();
    ok = semantic_rejection() && ok;
    ok = declarations() && ok;
    if (argc != 1 && argc != 2 && argc != 5 && argc != 6) {
        return 1;
    }
    if (argc >= 5) {
        for (i = 1; i <= 4; ++i) {
            ok = external(argv[i], (size_t)i, 0) && ok;
        }
    }
    if (argc == 2 || argc == 6) {
        ok = external(argv[argc - 1], 4, 1) && ok;
    }
    if (!ok) {
        return 1;
    }
    puts("PBJ float plan, aliased swizzle and transactional evaluation passed");
    return 0;
}
