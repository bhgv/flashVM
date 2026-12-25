/* Copyright (c) 2026 bhgv
 * EN: Shared actual SWF 10 fixture for Vector operations and fault paths.
 * RU: Общий тестовый SWF 10 для операций Vector и обработки ошибок.
 */
#ifndef FVM_TEST_AVM2_VECTOR_FIXTURE_HPP
#define FVM_TEST_AVM2_VECTOR_FIXTURE_HPP
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <cstdio>

namespace
{
using namespace avm2_test;


/* EN: Assemble an initializer with a typed global slot and public late names.
 * RU: Собрать инициализатор с типизированным глобальным слотом и поздними именами. */
Bytes image(const unsigned char *code, size_t count, unsigned char version = 10, unsigned char slot_type = 14)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Vector", "int", "uint", "Number", "Object",
        "length", "fixed", "push", "pop", "__AS3__.vec", "payload", "kept", "0", "holder", "shift", "unshift"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 11, 2, 1, 1};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, slot_type == 14 ? 22 : 30);
    for (unsigned int i = 1; i <= 10; ++i)
    {
        const unsigned char qname[] = {7, static_cast<unsigned char>(i == 2 ? 2 : 1), static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char generics[] = {
        0x1d, 2, 1, 3, 0x1d, 2, 1, 4, 0x1d, 2, 1, 5,
        0x1d, 2, 1, 0, 0x1d, 2, 1, 6,
        0x1b, 1, /* 16: public MultinameL. */
        7, 1, 12, 7, 1, 15, 7, 1, 14, /* 17: payload, 18: holder, 19: "0". */
        7, 1, 16, 7, 1, 17 /* 20: shift, 21: unshift. */
    };
    abc.insert(abc.end(), generics, generics + sizeof(generics));
    if (slot_type != 14)
    {
        const unsigned char nested[] = {
            0x1d, 2, 1, 23, 0x1d, 2, 1, 0, /* 22: forward Vector.<Vector.<*>>, 23: Vector.<*>. */
            0x1d, 2, 1, 11, 0x1d, 2, 1, 12, /* 24: nested int, 25: nested uint. */
            0x1d, 2, 1, 13, 0x1d, 2, 1, 15, /* 26: nested Number, 27: nested Object. */
            0x1d, 2, 1, 14, 0x1d, 2, 1, 24 /* 28: alias of 22, 29: three levels. */
        };
        abc.insert(abc.end(), nested, nested + sizeof(nested));
    }
    const unsigned char script[] = {
        1, 0, 0, 0, 0, /* One method. */
        0, 0, 1, 0, 1, /* No metadata/classes; one script with one trait. */
        18, 0, 1, slot_type, 0, /* holder: typed Vector, default null. */
        1 /* One method body. */
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    body(abc, 0, 8, 4, 0, 1, code, count);
    return movie(abc, 0, false, version);
}


/* EN: Require actual native entries with no fallback when JIT is supported.
 * RU: Требовать нативных входов без fallback при доступном JIT. */
bool engine(FVM_Context *context, FVM_ExecutionMode mode)
{
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    return fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries == 1 && !stats.interpreter_entries :
            stats.interpreter_entries == 1 && !stats.native_entries);
}


/* EN: Check error IDs, not just failure return codes, for real executed ABC.
 * RU: Проверить идентификаторы ошибок при фактическом исполнении ABC. */
bool fault(FVM_Runtime *runtime, FVM_ExecutionMode mode, const unsigned char *tail, size_t count, int error_id)
{
    const unsigned char prefix[] = {0xd0, 0x30};
    Bytes code(prefix, prefix + sizeof(prefix));
    code.insert(code.end(), tail, tail + count);
    code.push_back(0x47);
    const Bytes swf = image(&code[0], code.size());
    FVM_Context *context = 0;
    Trace trace;
    FVM_Value error, id;
    FVM_Result status = FVM_ERROR;
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == FVM_EXCEPTION &&
        fvm_exception_get(context, &error) == FVM_OK && error.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, error.object, "errorID", &id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == error_id && engine(context, mode);
    if (!ok)
    {
        std::fprintf(stderr, "Vector error %d mode %d status %d\n", error_id, mode, status);
    }
    fvm_context_destroy(context);
    return ok;
}
}
#endif
