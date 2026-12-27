/* Copyright (c) 2026 bhgv
 * [GC:] EN: Run raw AMF3 byte fixtures through AVM2 ByteArray in a real SWF.
 * RU: Выполнять эталонные записи AMF3 через ByteArray AVM2 в настоящем SWF.
 */
#ifndef FVM_TEST_AVM2_AMF_FIXTURE_HPP
#define FVM_TEST_AVM2_AMF_FIXTURE_HPP
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/avm2/amf3.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/script.hpp"
#include <cstdio>

namespace avm2_test
{


/* EN: Build a movie of the requested version that loads raw wire into a
 * ByteArray, reads a value and writes it to a second buffer. Retain both
 * the value and the output in script slots for inspection after collection.
 * RU: Сделать фильм версии version, записывающий исходные байты wire в
 * ByteArray, читающий значение и переносящий его во второй буфер. Оставить
 * значение и результат в слотах скрипта для проверки после сборки мусора. */
inline Bytes movie_with_payload(unsigned char version, const unsigned char *wire, size_t size)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"ByteArray", "writeByte", "position", "readObject", "writeObject",
        "decoded", "encoded", "flash.utils"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 8, 0, 8};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    for (unsigned int i = 1; i <= 7; ++i)
    {
        const unsigned char qname[] = {7, static_cast<unsigned char>(i == 1 ? 2 : 1), static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char script[] = {
        1, 0, 0, 0, 0, 0, 0, 1, 0, 2,
        6, 0, 1, 0, 0, 7, 0, 2, 0, 0, 1
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char start[] = {0xd0, 0x30, 0x60, 1, 0x42, 0, 0xd5};
    Bytes code(start, start + sizeof(start));
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned char write[] = {0xd1, 0x24, wire[i], 0x4f, 2, 1};
        code.insert(code.end(), write, write + sizeof(write));
    }
    const unsigned char finish[] = {
        0xd1, 0x24, 0, 0x61, 3, /* input.position = 0 */
        0x5d, 6, 0xd1, 0x46, 4, 0, 0x68, 6,
        0x5d, 7, 0x60, 1, 0x42, 0, 0x68, 7,
        0x60, 7, 0x60, 6, 0x4f, 5, 1, 0x47
    };
    code.insert(code.end(), finish, finish + sizeof(finish));
    body(abc, 0, 3, 2, 0, 1, &code[0], code.size());
    return movie(abc, 0, false, version);
}


/* EN: Check both engine counters for a single execution in mode with no fallback.
 * RU: Проверить счётчики обоих движков при одном исполнении в mode без отката. */
inline bool engine(FVM_Context *context, FVM_ExecutionMode mode)
{
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    return fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries == 1 && !stats.interpreter_entries :
            stats.interpreter_entries == 1 && !stats.native_entries);
}


/* EN: Verify that rejected wire never publishes a value or its consumed length.
 * RU: Проверить, что отказ чтения wire не меняет ни результат, ни длину записи. */
inline bool reject(fvm_avm2::Script &script, const unsigned char *wire, size_t size, FVM_Result expected,
            size_t limit = FVM_SWF_DEFAULT_LIMIT)
{
    FVM_Value out;
    fvm_value_number(&out, 73);
    size_t used = 42;
    const FVM_Result result = fvm_avm2::read_amf3(script, wire, size, 3, limit, 0, out, used);
    if (result != expected || used != 42 || out.type != FVM_VALUE_NUMBER || out.number != 73)
    {
        std::fprintf(stderr, "AMF3 size %lu returned %d, expected %d\n", static_cast<unsigned long>(size), result, expected);
        return false;
    }
    return true;
}


/* EN: Run graph in a fresh SWF of the selected version and mode. Require
 * rejection in SWF 9 or explicit FP9, or compare all re-encoded bytes and verify the rooted value.
 * RU: Выполнить graph в новом SWF заданной версии и режима. Для SWF 9 или явного FP9 требовать
 * отказа, иначе сверить все записанные байты и проверить удерживаемое значение. */
template <size_t Size>
bool amf_playback(FVM_Runtime *runtime, FVM_ExecutionMode mode, unsigned char version,
                  const unsigned char (&graph)[Size], bool (*verify)(fvm_avm2::Script &, const FVM_Value &),
                  FVM_AVM2ApiProfile profile = FVM_AVM2_API_AUTO)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace;
    const Bytes swf = movie_with_payload(version, graph, sizeof(graph));
    const bool ready = fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result status = ready ? first_frame(swf, trace, context) : FVM_ERROR;
    bool ok = engine(context, mode);
    if (version == 9 || profile == FVM_AVM2_API_FP9)
    {
        FVM_Value error, id;
        ok = ok && status == FVM_EXCEPTION && fvm_exception_get(context, &error) == FVM_OK &&
            error.type == FVM_VALUE_OBJECT && fvm_object_get(context, error.object, "errorID", &id) == FVM_OK &&
            id.type == FVM_VALUE_NUMBER && id.number == 2004;
    }
    else if (ok && status == FVM_OK && fvm_gc_collect(context, 0) == FVM_OK)
    {
        FVM_Object *domain = fvm_avm2_bound_domain(trace.root->resource_result.object);
        FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
        ok = plan && plan->entries.size() == 1 && plan->entries[0].state.values.size() == 3;
        if (ok)
        {
            const FVM_Value &decoded = plan->entries[0].state.values[1];
            const fvm_avm2::ByteArray *encoded = fvm_avm2::byte_array(context, plan->entries[0].state.values[2]);
            FVM_ExecutionWorkScope work(context);
            fvm_avm2::Script script(context, *plan, 0, trace.root, work);
            ok = encoded && encoded->data.size() == sizeof(graph) && encoded->position == sizeof(graph) &&
                !std::memcmp(encoded->data.begin(), graph, sizeof(graph)) &&
                verify(script, decoded);
        }
    }
    else
    {
        ok = false;
    }
    if (!ok)
    {
        std::fprintf(stderr, "AMF3 SWF %u profile %d mode %d, status %d\n", version, profile, mode, status);
    }
    fvm_context_destroy(context);
    return ok;
}
}
#endif
