/* Copyright (c) 2026 bhgv
 * EN: Verify AVM2 domain-memory instructions and ByteArray bindings in real SWF.
 * RU: Проверить инструкции памяти домена и привязки ByteArray в настоящем SWF.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/core/runtime.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/domain_memory.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/avm2/byte_array.hpp"
#include <cstdio>
#include <zlib.h>

namespace
{
using namespace avm2_test;


/* EN: Assemble an untyped initializer with public domain and byte-array names.
 * RU: Собрать нетипизированный инициализатор с публичными именами домена и массива. */
Bytes image(const Bytes &code, unsigned char version = 10)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {
        "trace", "ApplicationDomain", "currentDomain", "domainMemory", "MIN_DOMAIN_MEMORY_LENGTH",
        "ByteArray", "length", "position", "readUnsignedByte", "writeByte", "compress",
        "flash.system", "flash.utils"
    };
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {4, 0x16, 0, 0x16, 12, 0x16, 13, 0};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, 12);
    for (unsigned int i = 1; i < 12; ++i)
    {
        abc.push_back(7); /* QName, packaged only for ApplicationDomain and ByteArray. */
        abc.push_back(i == 2 ? 2 : i == 6 ? 3 : 1);
        u30(abc, i);
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    body(abc, 0, 5, 3, 0, 1, &code[0], code.size());
    return movie(abc, 0, false, version);
}


/* EN: Compress the body, retaining the canonical uncompressed length field.
 * RU: Сжать тело, сохраняя каноническое поле несжатой длины. */
Bytes compressed(const Bytes &fws)
{
    Bytes result(fws.begin(), fws.begin() + 8);
    uLongf length = compressBound(fws.size() - 8);
    result.resize(8 + length);
    result[0] = 'C';
    if (compress2(&result[8], &length, &fws[8], fws.size() - 8, Z_BEST_COMPRESSION) != Z_OK)
    {
        return Bytes();
    }
    result.resize(8 + length);
    return result;
}


/* EN: Emit a program covering implicit scratch, all memory operations, explicit
 * ByteArray identity, cursor/endian independence, growth and null reset.
 * RU: Собрать программу с внутренним буфером, всеми операциями памяти, явным
 * ByteArray, независимыми курсором/порядком байтов, ростом и сбросом null. */
Bytes roundtrip()
{
    const unsigned char code[] = {
        0xd0, 0x30,                              /* Scope. */
        0x60, 2, 0x66, 3, 0xd5,                  /* var domain = ApplicationDomain.currentDomain */
        0x5d, 1, 0x60, 2, 0x66, 5, 0x4f, 1, 1,  /* trace(minimum) */
        0x5d, 1, 0xd1, 0x66, 4, 0x20, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x24, 0, 0x37, 0x4f, 1, 1,    /* Fresh scratch is zero-filled. */
        0x24, 127, 0x25, 0xff, 7, 0x3a,         /* si8(127, 1023) */
        0x5d, 1, 0x25, 0xff, 7, 0x35, 0x4f, 1, 1,
        0x24, 0xff, 0x24, 1, 0x3b,              /* si16(-1, 1), unaligned. */
        0x5d, 1, 0x24, 1, 0x36, 0x4f, 1, 1,
        0x5d, 1, 0x24, 2, 0x35, 0x51, 0x4f, 1, 1,
        0x24, 0xff, 0x24, 3, 0x3c,              /* si32(-1, 3) */
        0x5d, 1, 0x24, 3, 0x37, 0x4f, 1, 1,
        0x24, 3, 0x24, 2, 0xa3, 0x24, 7, 0x3d, /* sf32(1.5, 7) */
        0x5d, 1, 0x24, 7, 0x38, 0x4f, 1, 1,
        0x24, 0xf9, 0x24, 4, 0xa3, 0x24, 11, 0x3e, /* sf64(-1.75, 11) */
        0x5d, 1, 0x24, 11, 0x39, 0x4f, 1, 1,
        0x25, 0x80, 0x80, 1, 0x2a, 0xa2, 0x2a, 0xa2,
        0x2a, 0xa2, 0x2a, 0xa2, 0x24, 24, 0x3d, /* Finite Number overflowing binary32. */
        0x5d, 1, 0x24, 24, 0x38, 0x4f, 1, 1,
        0x28, 0x24, 24, 0x3d,                   /* NaN round trip. */
        0x5d, 1, 0x24, 24, 0x38, 0x4f, 1, 1,
        0x24, 0, 0x90, 0x24, 24, 0x3d,          /* sf32(-0, 24). */
        0x5d, 1, 0x24, 1, 0x24, 24, 0x38, 0xa3, 0x4f, 1, 1,
        0x60, 6, 0x42, 0, 0xd6,                 /* var bytes = new ByteArray */
        0xd2, 0x25, 0x80, 8, 0x61, 7,           /* bytes.length = 1024 */
        0xd2, 0x24, 12, 0x61, 8,                /* bytes.position = 12 */
        0xd1, 0xd2, 0x61, 4,                    /* domain.domainMemory = bytes */
        0x5d, 1, 0xd1, 0x66, 4, 0xd2, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x24, 1, 0x36, 0x4f, 1, 1,     /* Independent zero-filled memory. */
        0x25, 0xb4, 0x24, 0x24, 12, 0x3b,       /* si16(0x1234, 12) */
        0x5d, 1, 0xd2, 0x66, 8, 0x4f, 1, 1,    /* Cursor is unchanged. */
        0x5d, 1, 0xd2, 0x46, 9, 0, 0x4f, 1, 1, /* LE low byte. */
        0x5d, 1, 0xd2, 0x46, 9, 0, 0x4f, 1, 1, /* LE high byte. */
        0xd2, 0x25, 0x80, 16, 0x61, 7,          /* Grow to 2048. */
        0x24, 42, 0x25, 0xff, 15, 0x3a,
        0x5d, 1, 0x25, 0xff, 15, 0x35, 0x4f, 1, 1,
        0x5d, 1, 0x24, 12, 0x36, 0x4f, 1, 1,    /* Old bytes persisted. */
        0xd2, 0x24, 20, 0x61, 8,
        0xd2, 0x24, 99, 0x4f, 10, 1,
        0x5d, 1, 0x24, 20, 0x35, 0x4f, 1, 1,
        0xd1, 0x20, 0x61, 4,                    /* Reset to private scratch. */
        0x5d, 1, 0xd1, 0x66, 4, 0x20, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x25, 0xff, 7, 0x35, 0x4f, 1, 1,
        0xd2, 0x24, 0, 0x61, 7,                 /* Unsubscribed bytes can shrink. */
        0x5d, 1, 0xd2, 0x66, 7, 0x4f, 1, 1,
        0x47
    };
    return image(Bytes(code, code + sizeof(code)));
}


const char *const expected[] = {
    "1024", "true", "0", "127", "65535", "-1", "-1", "1.5", "-1.75",
    "Infinity", "NaN", "-Infinity",
    "true", "0", "12", "52", "18", "42", "4660", "99", "true", "127", "0"
}; /* Independently computed round-trip trace. */


/* EN: Test both engines and compression modes with exact trace and native entry counts.
 * RU: Проверить оба движка и форматы сжатия по выводу и числу нативных входов. */
bool test_roundtrip(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &swf)
{
    FVM_Context *context = 0;
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ready = !swf.empty() && fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    const FVM_Result status = ready ? first_frame(swf, output, context) : FVM_ERROR;
    const bool ok = status == FVM_OK &&
        output.lines == std::vector<std::string>(expected, expected + sizeof(expected) / sizeof(*expected)) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries == 1 && !stats.interpreter_entries :
            stats.interpreter_entries == 1 && !stats.native_entries) &&
        fvm_gc_collect(context, 0) == FVM_OK;
    if (!ok)
    {
        std::fprintf(stderr, "Roundtrip mode %d returned %d\n", mode, status);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Prepare a domain with a bound ByteArray filled with one sentinel byte.
 * RU: Подготовить домен с привязанным ByteArray и одним контрольным байтом. */
Bytes fault_image(const unsigned char *tail, size_t count)
{
    const unsigned char setup[] = {
        0xd0, 0x30, 0x60, 2, 0x66, 3, 0xd5,
        0x60, 6, 0x42, 0, 0xd6,
        0xd2, 0x25, 0x80, 8, 0x61, 7,
        0xd1, 0xd2, 0x61, 4,
        0x24, 77, 0x25, 0xff, 7, 0x3a
    };
    Bytes code(setup, setup + sizeof(setup));
    code.insert(code.end(), tail, tail + count);
    code.push_back(0x47);
    return image(code);
}


/* EN: Verify one failed operation leaves the assigned ByteArray unchanged.
 * RU: Проверить, что ошибочная операция сохраняет назначенный ByteArray. */
bool fault(FVM_Runtime *runtime, FVM_ExecutionMode mode, const unsigned char *tail, size_t count, int error_id)
{
    const Bytes swf = fault_image(tail, count);
    FVM_Context *context = 0;
    Trace trace;
    FVM_Value error, id, scope;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(swf, trace, context) == FVM_EXCEPTION &&
        fvm_exception_get(context, &error) == FVM_OK && error.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, error.object, "errorID", &id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == error_id &&
        fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ? stats.native_entries == 1 : stats.interpreter_entries == 1);
    if (ok)
    {
        FVM_Object *domain = fvm_avm2_bound_domain(trace.root->resource_result.object);
        ok = domain && fvm_avm2::application_domain(*domain, scope) == FVM_OK &&
            fvm_gc_collect(context, 0) == FVM_OK;
        if (ok)
        {
            const fvm_avm2::ByteArray *bytes = fvm_avm2::byte_array(context, fvm_avm2::domain_memory_value(*scope.object));
            ok = bytes && bytes->data.size() == 1024U && bytes->position == 0;
            for (size_t i = 0; ok && i < bytes->data.size(); ++i)
            {
                ok = bytes->data[i] == (i == 1023 ? 77 : 0);
            }
        }
    }
    if (!ok)
    {
        std::fprintf(stderr, "Fault fixture failed, mode %d, opcode 0x%x, expected error %d\n",
            mode, tail[count - 1], error_id);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Reject all memory opcodes in SWF 9, and underflow in SWF 10.
 * RU: Отклонить все инструкции памяти в SWF 9 и нехватку операндов в SWF 10. */
bool reject_invalid()
{
    for (unsigned char opcode = 0x35; opcode <= 0x3e; ++opcode)
    {
        Bytes code;
        if (opcode >= 0x3a)
        {
            code.push_back(0x24);
            code.push_back(1);
        }
        code.push_back(0x24);
        code.push_back(0);
        code.push_back(opcode);
        if (opcode < 0x3a)
        {
            code.push_back(0x29);
        }
        code.push_back(0x47);
        const Bytes old = image(code, 9);
        code.erase(code.begin(), code.begin() + 2);
        const Bytes underflow = image(code);
        FVM_SWFInfo info;
        info.struct_size = sizeof(info);
        if (fvm_swf_inspect(&old[0], old.size(), &info) != FVM_UNSUPPORTED ||
            fvm_swf_inspect(&underflow[0], underflow.size(), &info) != FVM_INVALID_ARGUMENT)
        {
            std::fprintf(stderr, "Admission mismatch for opcode 0x%x\n", opcode);
            return false;
        }
    }
    return true;
}


/* EN: Compare independent plans with plans sharing the same application facade.
 * The detached movie sees the writer's bytes only when explicitly bound.
 * RU: Сравнить независимые планы и планы с общим представлением домена.
 * Отдельный фильм видит данные записывающего только при явной привязке. */
bool domain_isolation(FVM_Runtime *runtime, FVM_ExecutionMode mode, bool shared)
{
    const unsigned char writer[] = {0xd0, 0x30, 0x24, 77, 0x24, 13, 0x3a, 0x47};
    const unsigned char reader[] = {0xd0, 0x30, 0x5d, 1, 0x24, 13, 0x35, 0x4f, 1, 1, 0x47};
    const Bytes first = image(Bytes(writer, writer + sizeof(writer)));
    const Bytes second = image(Bytes(reader, reader + sizeof(reader)));
    FVM_Context *context = 0;
    FVM_Object *clip = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    Trace trace;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(first, trace, context) == FVM_OK &&
        fvm_movieclip_load_swf(context, &second[0], second.size(), "reader", &clip) == FVM_OK &&
        fvm_gc_pin(context, clip) == FVM_OK;
    if (ok)
    {
        if (shared)
        {
            FVM_Object *owner = fvm_avm2_bound_domain(trace.root->resource_result.object);
            FVM_Object *reader_domain = fvm_avm2_bound_domain(clip->resource_result.object);
            FVM_Value scope;
            ok = owner && reader_domain && owner != reader_domain &&
                fvm_avm2::application_domain(*owner, scope) == FVM_OK &&
                fvm_avm2::bind_application_domain(*reader_domain, *scope.object) == FVM_OK;
        }
        ok = ok && fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_movieclip_advance(context, clip, 1) == FVM_OK &&
            trace.lines.size() == 1 && trace.lines[0] == (shared ? "77" : "0") &&
            fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
            (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                stats.native_entries == 2 && !stats.interpreter_entries :
                stats.interpreter_entries == 2 && !stats.native_entries);
        fvm_gc_unpin(context, clip);
    }
    if (!ok)
    {
        std::fprintf(stderr, "Domain isolation fixture failed, mode %d, shared %d\n", mode, shared);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Bind one buffer to two independent facades, release one explicitly and
 * the other through GC; the weak subscribers must not keep either domain alive.
 * RU: Привязать буфер к двум доменам, освободить один явно, второй через GC;
 * слабые подписки не должны удерживать представления доменов. */
bool subscriptions(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    FVM_Value a, b, memory, empty;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_avm2::new_byte_array(context, 3, memory) == FVM_OK &&
        fvm_gc_pin(context, memory.object) == FVM_OK;
    if (ok)
    {
        fvm_avm2::ByteArray *bytes = fvm_avm2::byte_array(context, memory);
        bytes->data.resize(fvm_avm2::MinDomainMemory);
        fvm_value_undefined(&empty);
        empty.type = FVM_VALUE_NULL;
        ok = fvm_avm2::new_library_value(context, fvm_avm2::NativeApplicationDomain, a) == FVM_OK &&
            fvm_gc_pin(context, a.object) == FVM_OK &&
            fvm_avm2::new_library_value(context, fvm_avm2::NativeApplicationDomain, b) == FVM_OK &&
            fvm_gc_pin(context, b.object) == FVM_OK;
        if (ok)
        {
            ok = fvm_avm2::set_domain_memory(*a.object, memory) == FVM_OK &&
                fvm_avm2::set_domain_memory(*b.object, memory) == FVM_OK && bytes->domain_subscribed() &&
                fvm_avm2::set_domain_memory(*a.object, empty) == FVM_OK && bytes->domain_subscribed() &&
                fvm_avm2::check_domain_memory_length(context, *bytes, 1023) == FVM_EXCEPTION &&
                fvm_exception_clear(context) == FVM_OK;
            fvm_gc_unpin(context, b.object);
            ok = ok && fvm_gc_collect(context, 0) == FVM_OK && !bytes->domain_subscribed() &&
                fvm_avm2::check_domain_memory_length(context, *bytes, 1023) == FVM_OK;
            fvm_gc_unpin(context, a.object);
        }
        fvm_gc_unpin(context, memory.object);
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Exercise scratch/bound memory, all ten opcodes, and failed transactions.
 * RU: Проверить внутреннюю/назначенную память, десять инструкций и ошибки транзакций. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const unsigned char negative[] = {0x24, 0xff, 0x35, 0x29};
    const unsigned char overrun[] = {0x25, 0xff, 7, 0x36, 0x29};
    const unsigned char store_overrun[] = {0x24, 99, 0x25, 0xff, 7, 0x3c};
    const unsigned char too_short[] = {0xd2, 0x25, 0xff, 7, 0x61, 7};
    const unsigned char compress_short[] = {0xd2, 0x4f, 11, 0};
    const unsigned char replace_short[] = {0xd1, 0x60, 6, 0x42, 0, 0x61, 4};
    const unsigned char wrong_type[] = {0xd1, 0x24, 1, 0x61, 4};
    const Bytes fws = roundtrip(), cws = compressed(fws);
    bool ok = reject_invalid();
    if (ok && !subscriptions(runtime))
    {
        std::fprintf(stderr, "Weak domain subscription fixture failed\n");
        ok = false;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    for (size_t i = 0; ok && i < sizeof(modes) / sizeof(modes[0]); ++i)
    {
        const FVM_ExecutionMode mode = modes[i];
        ok = test_roundtrip(runtime, mode, fws) && test_roundtrip(runtime, mode, cws) &&
            fault(runtime, mode, negative, sizeof(negative), 1506) &&
            fault(runtime, mode, overrun, sizeof(overrun), 1506) &&
            fault(runtime, mode, store_overrun, sizeof(store_overrun), 1506) &&
            fault(runtime, mode, too_short, sizeof(too_short), 1506) &&
            fault(runtime, mode, compress_short, sizeof(compress_short), 1506) &&
            fault(runtime, mode, replace_short, sizeof(replace_short), 1506) &&
            fault(runtime, mode, wrong_type, sizeof(wrong_type), 1034) &&
            domain_isolation(runtime, mode, false) && domain_isolation(runtime, mode, true);
    }
    fvm_runtime_destroy(runtime);
    if (!ok)
    {
        return 1;
    }
    std::printf("PASS 10 domain memory opcodes, 23 trace values, FWS/CWS, 20 admission failures, 7 runtime faults per mode and domain isolation%s\n",
        fvm_jit_available() ? ", native JIT" : ", interpreter only");
    return 0;
}
