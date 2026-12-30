/* Copyright (c) 2026 bhgv
 * EN: Check exact 32-bit FRE reads and Number creation in a bounded frame.
 * RU: Проверить точное чтение 32-битных целых и создание Number в кадре
 * FRE с ограниченным бюджетом.
 */
#include "../src/capi/fre_values_private.hpp"
#include <cstdio>
#include <limits>

/* EN: Keep the failing expression visible in release builds.
 * RU: Показывать нарушенное условие и в релизных сборках. */
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FRE integers %d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{


/* EN: Independent expectations for the two integer ranges. No floating-point
 * input is cast to an integer by the test oracle.
 * RU: Независимые ожидания для двух целочисленных диапазонов. Эталон не
 * приводит входные числа с плавающей точкой к целому типу. */
struct Expect
{
    double number;       /* Exact result on success / Точный результат при успехе. */
    bool fits_signed;    /* Valid Int32 / Допустимое значение Int32. */
    bool fits_unsigned;  /* Valid Uint32 / Допустимое значение Uint32. */
};


/* EN: Retain a token across calls solely to test its rejection.
 * RU: Хранить токен между вызовами только для проверки отказа. */
struct Probe
{
    const Expect *expected; /* Current conversion / Текущее преобразование. */
    FREObject stale;        /* Handle from an earlier frame / Токен прошлого кадра. */
    bool make_unsigned;     /* Which constructor to call / Выбор конструктора. */
    bool passed;            /* Checks reached completion / Проверки завершены. */
};


/* EN: Neither failed read may change the output, including for stale handles.
 * RU: Ошибки чтения, в том числе старого токена, не меняют результат. */
bool bad_reads(FREObject object, FREResult expected)
{
    int32_t s = -37;
    uint32_t u = 73;
    CHECK(FREGetObjectAsInt32(object, &s) == expected && s == -37);
    CHECK(FREGetObjectAsUint32(object, &u) == expected && u == 73);
    return true;
}


/* EN: Inactive frame takes precedence even over a missing destination.
 * RU: Отсутствие активного кадра проверяется до выходного указателя. */
bool outside(FREObject object)
{
    CHECK(bad_reads(object, FRE_WRONG_THREAD));
    CHECK(FREGetObjectAsInt32(object, 0) == FRE_WRONG_THREAD);
    CHECK(FREGetObjectAsUint32(object, 0) == FRE_WRONG_THREAD);
    FREObject out = &object;
    CHECK(FRENewObjectFromInt32(-1, &out) == FRE_WRONG_THREAD && out == &object);
    CHECK(FRENewObjectFromUint32(1, &out) == FRE_WRONG_THREAD && out == &object);
    CHECK(FRENewObjectFromInt32(0, 0) == FRE_WRONG_THREAD);
    CHECK(FRENewObjectFromUint32(0, 0) == FRE_WRONG_THREAD);
    return true;
}


/* EN: Compare integer outputs as doubles, exact for every Int32 and Uint32.
 * RU: Сравнить результаты в double, точно представляющем все Int32 и Uint32. */
bool read_pair(FREObject object, const Expect &expected, int32_t &s, uint32_t &u)
{
    s = -37;
    u = 73;
    const FREResult signed_result = FREGetObjectAsInt32(object, &s);
    const FREResult unsigned_result = FREGetObjectAsUint32(object, &u);
    CHECK(signed_result == (expected.fits_signed ? FRE_OK : FRE_TYPE_MISMATCH));
    CHECK(unsigned_result == (expected.fits_unsigned ? FRE_OK : FRE_TYPE_MISMATCH));
    CHECK(expected.fits_signed ? static_cast<double>(s) == expected.number : s == -37);
    CHECK(expected.fits_unsigned ? static_cast<double>(u) == expected.number : u == 73);
    return true;
}


/* EN: Validate an argument, consume the final allocation on a new Number, then
 * verify that all getters still work after both constructors run out of space.
 * RU: Проверить аргумент, израсходовать остаток на новый Number и убедиться,
 * что после отказа обоих конструкторов чтение всё ещё работает. */
bool convert(FREContext ctx, Probe *probe, FREObject input, FREObject *out)
{
    CHECK(FREGetObjectAsInt32(input, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FREGetObjectAsUint32(input, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromInt32(0, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromUint32(0, 0) == FRE_INVALID_ARGUMENT);
    CHECK(bad_reads(ctx, FRE_INVALID_OBJECT));
    CHECK(bad_reads(probe, FRE_INVALID_OBJECT));
    if (probe->stale)
    {
        CHECK(input != probe->stale && bad_reads(probe->stale, FRE_INVALID_OBJECT));
    }
    const Expect &expected = *probe->expected;
    int32_t s;
    uint32_t u;
    CHECK(read_pair(input, expected, s, u));
    if (!expected.fits_signed && !expected.fits_unsigned)
    {
        *out = 0;
        return true;
    }
    if (probe->make_unsigned)
    {
        CHECK(expected.fits_unsigned && FRENewObjectFromUint32(u, out) == FRE_OK);
    }
    else
    {
        CHECK(expected.fits_signed && FRENewObjectFromInt32(s, out) == FRE_OK);
    }
    CHECK(*out && *out != input && *out != probe->stale);
    probe->stale = *out;
    CHECK(FRENewObjectFromInt32(-1, out) == FRE_INSUFFICIENT_MEMORY && *out == probe->stale);
    CHECK(FRENewObjectFromUint32(1, out) == FRE_INSUFFICIENT_MEMORY && *out == probe->stale);
    FREObjectType type;
    double number = 0;
    CHECK(FREGetObjectType(*out, &type) == FRE_OK && type == FRE_TYPE_NUMBER);
    CHECK(FREGetObjectAsDouble(*out, &number) == FRE_OK && number == expected.number);
    CHECK(read_pair(*out, expected, s, u));
    CHECK(read_pair(input, expected, s, u));
    return true;
}


/* EN: Return only a successful constructor result, or AS null on rejection.
 * RU: Вернуть результат успешного конструктора или null AS при отказе. */
FREObject callback(FREContext ctx, void *data, uint32_t argc, FREObject argv[])
{
    Probe *probe = static_cast<Probe *>(data);
    FREObject result = 0;
    probe->passed = argc == 1 && argv && convert(ctx, probe, argv[0], &result);
    return probe->passed ? result : 0;
}


/* EN: Values common to both ranges exercise both constructors on fresh frames.
 * RU: Общие для двух диапазонов значения проверяют оба конструктора в новых кадрах. */
bool exercise(FVM_Context *owner, FREContext ctx, Probe &probe, const FVM_Value &arg,
    const Expect &expected)
{
    probe.expected = &expected;
    const unsigned int count = expected.fits_signed && expected.fits_unsigned ? 2 : 1;
    for (unsigned int i = 0; i < count; ++i)
    {
        probe.make_unsigned = !expected.fits_signed || i != 0;
        probe.passed = false;
        FVM_Value out;
        CHECK(fvm_fre_invoke(owner, ctx, callback, &probe, 1, &arg, &out) == FVM_OK);
        CHECK(probe.passed && outside(probe.stale));
        if (expected.fits_signed || expected.fits_unsigned)
        {
            CHECK(out.type == FVM_VALUE_NUMBER && out.number == expected.number);
        }
        else
        {
            CHECK(out.type == FVM_VALUE_NULL);
        }
    }
    return true;
}


/* EN: Distinguish exact conversion from truncation, wrapping, saturation and
 * text coercion. Include integers that would lose precision through float.
 * RU: Отличить точное преобразование от усечения, переполнения, насыщения
 * и разбора строк. Проверить и числа, которые теряют точность в типе float. */
bool scenario(FVM_Context *owner)
{
    const FREContext ctx = reinterpret_cast<FREContext>(fvm_fre_next_token());
    Probe probe = {0, 0, false, false};
    CHECK(ctx && outside(0));
    const double inf = std::numeric_limits<double>::infinity();
    const double tiny = std::numeric_limits<double>::min();
    const double huge = std::numeric_limits<double>::max();
    const double step = std::numeric_limits<double>::epsilon();
    const Expect numbers[] = {
        {0.0, true, true}, {-0.0, true, true},
        {1.0, true, true}, {-1.0, true, false},
        {16777217.0, true, true}, {-16777217.0, true, false},
        {-2147483649.0, false, false}, {-2147483648.5, false, false},
        {-2147483648.0, true, false}, {-2147483647.5, false, false},
        {-2147483647.0, true, false}, {2147483646.0, true, true},
        {2147483646.5, false, false}, {2147483647.0, true, true},
        {2147483647.5, false, false}, {2147483648.0, false, true},
        {2147483649.0, false, true}, {4294967294.0, false, true},
        {4294967294.5, false, false}, {4294967295.0, false, true},
        {4294967295.5, false, false}, {4294967296.0, false, false},
        {4294967297.0, false, false}, {-4294967296.0, false, false},
        {-0.5, false, false}, {0.5, false, false},
        {1.0 + step, false, false}, {-1.0 - step, false, false},
        {tiny, false, false}, {-tiny, false, false},
        {huge, false, false}, {-huge, false, false},
        {inf, false, false}, {-inf, false, false},
        {std::numeric_limits<double>::quiet_NaN(), false, false}
    };
    FVM_Value arg;
    for (size_t i = 0; i < sizeof(numbers) / sizeof(numbers[0]); ++i)
    {
        fvm_value_number(&arg, numbers[i].number);
        if (!exercise(owner, ctx, probe, arg, numbers[i]))
        {
            std::fprintf(stderr, "FRE integer input %.17g\n", numbers[i].number);
            return false;
        }
    }
    const Expect zero = {0, true, true};
    const Expect one = {1, true, true};
    const Expect no = {0, false, false};
    fvm_value_boolean(&arg, 0);
    CHECK(exercise(owner, ctx, probe, arg, zero));
    fvm_value_boolean(&arg, 1);
    CHECK(exercise(owner, ctx, probe, arg, one));
    fvm_value_undefined(&arg);
    arg.type = FVM_VALUE_NULL;
    CHECK(exercise(owner, ctx, probe, arg, no));
    CHECK(fvm_value_string(&arg, "42") == FVM_OK && exercise(owner, ctx, probe, arg, no));
    CHECK(fvm_value_string(&arg, "") == FVM_OK && exercise(owner, ctx, probe, arg, no));
    return true;
}
}


/* EN: Budget exactly one argument token and two Number records per call.
 * RU: Выделить на вызов место ровно для токена аргумента и двух записей Number. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *owner = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return 1;
    }
    config.memory_limit_bytes = static_cast<unsigned long>(sizeof(FREObject) + 2 * sizeof(FVM_Value));
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool success = fvm_context_create(runtime, &owner) == FVM_OK && scenario(owner);
    if (owner)
    {
        fvm_context_destroy(owner);
    }
    fvm_runtime_destroy(runtime);
    if (!success)
    {
        return 1;
    }
    std::puts("PASS FRE exact Int32/Uint32, Number round trips, rejected inputs and call budget");
    return 0;
}
