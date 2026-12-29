/* Copyright (c) 2026 bhgv
 * EN: Play original ABC TextField Unicode assignments through interpreter and native JIT.
 * RU: Выполнить оригинальный ABC с Unicode-присваиваниями TextField интерпретатором и JIT.
 */
#include "avm2_fixture.hpp"
#include "flashvm/standard_text.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "fixtures/font_data.h"
#include <cstdio>

#ifdef FVM_HAS_FONTS
namespace
{
using namespace avm2_test;


/* EN: Assemble a versioned movie using split UTF-16 halves from String.fromCharCode.
 * RU: Собрать фильм заданной версии из раздельных половин String.fromCharCode. */
Bytes film(unsigned char version)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "TextField", "text", "length", "replaceText",
        "String", "fromCharCode", "charCodeAt", "flash.text", "A"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 9, 0};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, 9);
    for (unsigned char i = 1; i < 9; ++i)
    {
        abc.push_back(7);
        abc.push_back(i == 2 ? 2 : 1);
        abc.push_back(i);
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30,                        /* scope */
        0x60, 2, 0x42, 0, 0xd5,            /* field = new TextField() */
        0x60, 6, 0x25, 0xbd, 0xb0, 0x03, 0x46, 7, 1, /* high surrogate */
        0x60, 6, 0x25, 0x80, 0xbc, 0x03, 0x46, 7, 1, /* low surrogate */
        0xa0, 0xd6,                        /* pair = high + low */
        0xd1, 0xd2, 0x61, 3,               /* field.text = pair */
        0x5d, 1, 0xd1, 0x66, 3, 0x4f, 1, 1, /* trace field.text */
        0x5d, 1, 0xd1, 0x66, 4, 0x4f, 1, 1, /* trace field.length */
        0xd1, 0x24, 0, 0x24, 2, 0x2c, 10, 0x4f, 5, 3, /* replace with A */
        0xd1, 0x24, 1, 0x24, 1, 0xd2, 0x4f, 5, 3,    /* append pair */
        0x5d, 1, 0xd1, 0x66, 3, 0x4f, 1, 1, /* trace A + pair */
        0x5d, 1, 0xd1, 0x66, 4, 0x4f, 1, 1, /* trace length */
        0x47
    };
    body(abc, 0, 5, 3, 0, 1, code, sizeof(code));
    return movie(abc, 0, false, version);
}


/* EN: Verify exact counted traces, then collect traced strings and inspect engine statistics.
 * RU: Сверить строки trace, собрать строки GC и проверить статистику движка. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, unsigned char version)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace captured;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_standard_text_register_font(context, "UnicodeFixture", fvm_test_font, sizeof(fvm_test_font), 0) == FVM_OK;
    const Bytes image = film(version);
    const FVM_Result result = ready ? first_frame(image, captured, context) : FVM_ERROR;
    const char *expected[] = {"\xf0\x9f\x98\x80", "2", "A\xf0\x9f\x98\x80", "3"};
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK &&
        captured.lines == std::vector<std::string>(expected, expected + 4) &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries);
    if (!passed)
    {
        std::fprintf(stderr, "AVM2 Unicode SWF %u mode %d status %d\n", version, mode, result);
        for (size_t i = 0; i < captured.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", captured.lines[i].c_str());
        }
    }
    else
    {
        std::printf("AVM2 Unicode SWF %u mode %d, native entries %lu\n", version, mode, stats.native_entries);
    }
    fvm_context_destroy(context);
    return passed;
}
}
#endif


/* EN: Check both sides of the FP13 SWF version boundary in both engines.
 * RU: Проверить версии до и после границы FP13 в обоих движках. */
int main()
{
#ifdef FVM_HAS_FONTS
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool passed = true;
    for (unsigned char version = 23; version <= 24; ++version)
    {
        passed = verify(runtime, FVM_EXECUTION_INTERPRETER, version) && passed;
        passed = verify(runtime, FVM_EXECUTION_JIT, version) && passed;
    }
    fvm_runtime_destroy(runtime);
    return passed ? 0 : 1;
#else
    std::puts("AVM2 Unicode: skipped (NO_FONTS)");
    return 0;
#endif
}
