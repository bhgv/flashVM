/* Copyright (c) 2026 bhgv
 * EN: Exercise SWF 10 sign extension and retained render hints with real ABC.
 * RU: Проверить расширение знака SWF 10 и сохранение подсказок рендера в ABC.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <zlib.h>

namespace
{
using namespace avm2_test;


/* EN: One value-producing bytecode sequence and its independently expected trace.
 * RU: Один фрагмент байткода со значением и независимо заданный ожидаемый вывод. */
struct Case
{
    const char *expression; /* ABC bytes, not a NUL-terminated string. */
    size_t size;            /* Byte count. */
    const char *expected;   /* Trace result. */
};

#define CASE(code, expected) {code, sizeof(code) - 1, expected}
const Case cases[] = {
    CASE("\x24\x00\x50", "0"),
    CASE("\x24\x01\x50", "-1"),
    CASE("\x24\x02\x50", "0"),
    CASE("\x24\xff\x50", "-1"),
    CASE("\x24\x7f\x51", "127"),
    CASE("\x25\x80\x01\x51", "-128"),
    CASE("\x25\xff\x01\x51", "-1"),
    CASE("\x25\x81\x03\x51", "-127"),
    CASE("\x25\xff\xff\x01\x52", "32767"),
    CASE("\x25\x80\x80\x02\x52", "-32768"),
    CASE("\x25\xff\xff\x03\x52", "-1"),
    CASE("\x24\x01\x24\x10\xa5\x24\x07\xa0\x52", "7"),
    CASE("\x24\xff\x24\x10\xa5\x51", "0"),
    CASE("\x2c\x02\x51", "-1"),
    CASE("\x28\x52", "0"),
    CASE("\x24\x01\x24\x00\xa3\x51", "0"),
    CASE("\x24\xff\x24\x02\xa3\x50", "0")
}; /* Low-bit boundaries, discarded high bits and primitive coercions. */
#undef CASE


/* EN: Wrap initializer code in a trace-enabled ABC with one numeric string.
 * RU: Поместить код инициализатора в ABC с trace и одной строкой-числом. */
Bytes image(const Bytes &code, unsigned char version, unsigned char flags)
{
    const unsigned char prefix[] = {
        16, 0, 46, 0, 0, 0, 0,
        3, 5, 't', 'r', 'a', 'c', 'e', 3, '2', '5', '5',
        2, 0x16, 0, 2, 1, 1, 2, 0x09, 1, 1,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1
    };
    Bytes abc(prefix, prefix + sizeof(prefix));
    body(abc, 0, 4, 1, 0, 1, &code[0], code.size());
    Bytes swf = movie(abc, 0, false, version);
    swf[16] = flags; /* First tag is FileAttributes; low byte follows the UI16 tag header. */
    return swf;
}


/* EN: Build a single initializer tracing every scalar case.
 * RU: Собрать один инициализатор с выводом каждого скалярного теста. */
Bytes program(unsigned char flags)
{
    const unsigned char scope[] = {0xd0, 0x30};
    const unsigned char trace_receiver[] = {0x5d, 1};
    const unsigned char trace_call[] = {0x4f, 1, 1};
    Bytes code(scope, scope + sizeof(scope));
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        code.insert(code.end(), trace_receiver, trace_receiver + sizeof(trace_receiver));
        code.insert(code.end(), cases[i].expression, cases[i].expression + cases[i].size);
        code.insert(code.end(), trace_call, trace_call + sizeof(trace_call));
    }
    code.push_back(0x47);
    return image(code, 10, flags);
}


/* EN: Compress only the SWF body; retain the uncompressed length field.
 * RU: Сжать только тело SWF, сохранить исходное поле полной длины. */
Bytes compressed(const Bytes &swf)
{
    Bytes result(swf.begin(), swf.begin() + 8);
    uLongf length = compressBound(swf.size() - 8);
    result.resize(8 + length);
    result[0] = 'C';
    if (compress2(&result[8], &length, &swf[8], swf.size() - 8, Z_BEST_COMPRESSION) != Z_OK)
    {
        return Bytes();
    }
    result.resize(8 + length);
    return result;
}


/* EN: Verify exact retained flags and absence of metadata on a rooted clip.
 * RU: Проверить точные сохранённые флаги и отсутствие метаданных удержанного клипа. */
bool flags_match(FVM_Context *context, FVM_Object *clip, unsigned char flags)
{
    FVM_SWFDocumentInfo info;
    info.struct_size = sizeof(info);
    return fvm_movieclip_swf_document_info(context, clip, &info) == FVM_OK &&
        info.file_attributes_present && info.file_attributes == flags &&
        info.metadata.type == FVM_VALUE_UNDEFINED;
}


/* EN: Verify native/interpreter execution, root and detached flags, GC and
 * the complete trace for one container and mode. Context owns all VM values.
 * RU: Проверить нативное/интерпретируемое исполнение, флаги корня и отдельного
 * клипа, GC и полный вывод для контейнера и режима. Значениями владеет контекст. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &swf, unsigned char flags)
{
    FVM_Context *context = 0;
    FVM_Object *detached = 0;
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = !swf.empty() && fvm_swf_inspect(&swf[0], swf.size(), &info) == FVM_OK && info.version == 10 &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(swf, output, context) == FVM_OK && flags_match(context, output.root, flags) &&
        fvm_movieclip_load_swf(context, &swf[0], swf.size(), "renderHints", &detached) == FVM_OK &&
        fvm_gc_pin(context, detached) == FVM_OK && fvm_gc_collect(context, 0) == FVM_OK &&
        flags_match(context, output.root, flags) && flags_match(context, detached, flags) &&
        fvm_movieclip_advance(context, detached, 1) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK;
    const size_t count = sizeof(cases) / sizeof(cases[0]);
    if (ok)
    {
        ok = output.lines.size() == count * 2 && !stats.fallbacks &&
            (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                stats.native_entries == 2 && !stats.interpreter_entries :
                stats.interpreter_entries == 2 && !stats.native_entries);
    }
    if (ok)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            if (output.lines[i] != cases[i % count].expected)
            {
                std::fprintf(stderr, "mode %d case %lu: got %s, expected %s\n", mode,
                    (unsigned long)i, output.lines[i].c_str(), cases[i % count].expected);
                ok = false;
            }
        }
    }
    if (detached)
    {
        fvm_gc_unpin(context, detached);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Reject old-profile instructions/render hints, underflow and reserved bits.
 * A failed import preserves the active root and clears the detached output.
 * RU: Отклонить инструкции/флаги старого профиля, underflow и резервные биты.
 * Ошибка импорта сохраняет исходный корень и обнуляет отдельный выход. */
bool rejects(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    const Bytes valid = program(8);
    FVM_Result status = fvm_context_create(runtime, &context);
    if (status == FVM_OK)
    {
        status = fvm_load_memory(context, &valid[0], valid.size());
        if (status != FVM_OK)
        {
            std::fprintf(stderr, "load_memory: %d\n", status);
        }
    }
    if (status == FVM_OK)
    {
        status = fvm_standard_install(context);
    }
    if (status == FVM_OK)
    {
        status = fvm_swf_root(context, &root);
    }
    bool ok = status == FVM_OK;
    if (!ok)
    {
        std::fprintf(stderr, "Valid baseline load returned %d\n", status);
    }
    for (unsigned int i = 0; ok && i < 9; ++i)
    {
        unsigned char code[] = {0x24, 1, 0x50, 0x29, 0x47};
        code[2] += static_cast<unsigned char>(i % 3);
        const unsigned char ordinary[] = {0x47};
        const Bytes operation(code + (i >= 3 && i < 6 ? 2 : 0), code + sizeof(code));
        const Bytes no_operation(ordinary, ordinary + sizeof(ordinary));
        unsigned char flags = 8;
        if (i == 6 || i == 7)
        {
            flags = static_cast<unsigned char>(i == 6 ? 0x28 : 0x48);
        }
        else if (i == 8)
        {
            flags = 0x88;
        }
        const unsigned char version = i < 3 || i == 6 || i == 7 ? 9 : 10;
        const Bytes bad = image(i < 6 ? operation : no_operation, version, flags);
        const FVM_Result expected = i < 3 || i == 6 || i == 7 ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
        FVM_SWFInfo info;
        info.struct_size = sizeof(info);
        FVM_Object *out = root, *current = 0;
        ok = fvm_swf_inspect(&bad[0], bad.size(), &info) == expected &&
            fvm_load_memory(context, &bad[0], bad.size()) == expected &&
            fvm_movieclip_load_swf(context, &bad[0], bad.size(), "invalid", &out) == expected &&
            !out && fvm_swf_root(context, &current) == FVM_OK && current == root;
        if (!ok)
        {
            std::fprintf(stderr, "Expected rejection for case %u\n", i);
        }
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Run both engines with every hint combination in FWS and CWS.
 * RU: Запустить оба движка со всеми сочетаниями подсказок в FWS и CWS. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool ok = rejects(runtime);
    for (unsigned int i = 0; ok && i < 4; ++i)
    {
        const unsigned char flags = static_cast<unsigned char>(8 | (i << 5));
        const Bytes fws = program(flags), cws = compressed(fws);
        ok = run(runtime, FVM_EXECUTION_INTERPRETER, fws, flags) &&
            run(runtime, FVM_EXECUTION_JIT, fws, flags) &&
            run(runtime, FVM_EXECUTION_INTERPRETER, cws, flags) &&
            run(runtime, FVM_EXECUTION_JIT, cws, flags);
        if (!ok)
        {
            std::fprintf(stderr, "SWF 10 scalar/hints failed for flags 0x%x\n", flags);
        }
    }
    fvm_runtime_destroy(runtime);
    if (!ok)
    {
        return 1;
    }
    std::printf("PASS %lu sign-extension cases, 4 hint combinations, both formats and engines, 9 rejections%s\n",
        (unsigned long)(sizeof(cases) / sizeof(cases[0])),
        fvm_jit_available() ? ", native JIT" : ", interpreter only");
    return 0;
}
