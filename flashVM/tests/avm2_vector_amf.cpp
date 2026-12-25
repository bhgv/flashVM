/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise SWF 10 AMF3 Vector wire bytes, identities and error paths in both engines.
 * RU: Проверить байты AMF3 Vector для SWF 10, ссылки и ошибки в обоих режимах исполнения.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/avm2/amf3.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/script.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/object_root_scope.hpp"
#include <cmath>
#include <cstdio>

namespace
{
using namespace avm2_test;


/* EN: Independent network-order bytes. Object IDs are root, int, uint, Number,
 * Object and empty wildcard. String IDs are "*" and the three-byte payload.
 * RU: Независимый эталон в сетевом порядке. Номера объектов идут от корня
 * через int, uint, Number и Object к пустому Vector.<*>. Строки идут с "*". */
const unsigned char graph[] = {
    0x10, 21, 0, 3, '*', /* Variable Vector.<*> with ten children. */
    0x0d, 5, 1, 0x80, 0, 0, 0, 0x7f, 0xff, 0xff, 0xff,
    0x0e, 5, 0, 0x80, 0, 0, 0, 0xff, 0xff, 0xff, 0xff,
    0x0f, 5, 1, 0x80, 0, 0, 0, 0, 0, 0, 0, 0x3f, 0xf8, 0, 0, 0, 0, 0, 0,
    0x10, 7, 1, 1, 1, 0x10, 8, 0x10, 0, /* Anonymous Object element type. */
    0x0d, 2, 0x10, 0, 0,
    6, 7, 'k', 0, 'z', 6, 2,
    0x10, 1, 0, 0 /* Reuse the type name from string slot zero. */
};


/* EN: Build a movie of the requested version that loads raw wire into a
 * ByteArray, reads a value and writes it to a second buffer. Retain both
 * the value and the output in script slots for inspection after collection.
 * RU: Сделать фильм версии version, записывающий исходные байты wire в
 * ByteArray, читающий значение и переносящий его во второй буфер. Оставить
 * значение и результат в слотах скрипта для проверки после сборки мусора. */
Bytes movie_with_payload(unsigned char version, const unsigned char *wire, size_t size)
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
bool engine(FVM_Context *context, FVM_ExecutionMode mode)
{
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    return fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries == 1 && !stats.interpreter_entries :
            stats.interpreter_entries == 1 && !stats.native_entries);
}


/* EN: Check the rooted decoded value against the independent graph and numeric limits.
 * RU: Сверить удерживаемое значение с эталонным графом и граничными числами. */
bool check_graph(FVM_Context *context, const FVM_Value &decoded)
{
    using namespace fvm_avm2;
    const VectorValue *root = vector_value(context, decoded);
    if (!root || root->type != VectorAnyType || root->fixed || root->elements.size() != 10)
    {
        return false;
    }
    const fvm_detail::vector<FVM_Value> &items = root->elements;
    const VectorValue *ints = vector_value(context, items[0]);
    const VectorValue *uints = vector_value(context, items[1]);
    const VectorValue *numbers = vector_value(context, items[2]);
    const VectorValue *objects = vector_value(context, items[3]);
    const VectorValue *empty = vector_value(context, items[9]);
    return ints && ints->type == VectorIntType && ints->fixed && ints->elements.size() == 2 &&
        ints->elements[0].number == -2147483648.0 && ints->elements[1].number == 2147483647.0 &&
        uints && uints->type == VectorUIntType && !uints->fixed && uints->elements.size() == 2 &&
        uints->elements[0].number == 2147483648.0 && uints->elements[1].number == 4294967295.0 &&
        numbers && numbers->type == VectorNumberType && numbers->fixed && numbers->elements.size() == 2 &&
        numbers->elements[0].number == 0 && std::signbit(numbers->elements[0].number) &&
        numbers->elements[1].number == 1.5 &&
        objects && objects->type == VectorObjectType && objects->fixed && objects->elements.size() == 3 &&
        objects->elements[0].type == FVM_VALUE_NULL && objects->elements[1].object == items[3].object &&
        objects->elements[2].object == decoded.object &&
        items[4].object == items[0].object && items[5].object == decoded.object &&
        items[6].type == FVM_VALUE_UNDEFINED && items[7].type == FVM_VALUE_STRING &&
        items[8].type == FVM_VALUE_STRING && fvm_value_string_size(&items[7]) == 3 &&
        !std::memcmp(items[7].string, "k\0z", 3) && items[7].string == items[8].string &&
        empty && empty->type == VectorAnyType && !empty->fixed && empty->elements.empty();
}


/* EN: Verify that rejected wire never publishes a value or its consumed length.
 * RU: Проверить, что отказ чтения wire не меняет ни результат, ни длину записи. */
bool reject(fvm_avm2::Script &script, const unsigned char *wire, size_t size, FVM_Result expected,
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


/* EN: Check a two-octet U29 count in script, leave trailing bytes unread,
 * and fail when depth, execution or unversioned transport disallows a value.
 * RU: Проверить двухбайтовую длину U29 и остаток входа в script, отказ
 * при превышении глубины, бюджета работы и в транспорте без версии. */
bool limits(fvm_avm2::Script &script)
{
    const unsigned char header[] = {0x0d, 0x81, 1, 0};
    Bytes payload(header, header + sizeof(header));
    for (unsigned char i = 0; i < 64; ++i)
    {
        const unsigned char word[] = {0, 0, 0, i};
        payload.insert(payload.end(), word, word + sizeof(word));
    }
    payload.push_back(1);
    FVM_Value out;
    size_t used = 0;
    if (fvm_avm2::read_amf3(script, &payload[0], payload.size(), 3, FVM_SWF_DEFAULT_LIMIT, 0, out, used) != FVM_OK ||
        used != payload.size() - 1 || out.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    FVM_ObjectRootScope root(script.context, out.object);
    const fvm_avm2::VectorValue *typed = fvm_avm2::vector_value(script.context, out);
    fvm_avm2::Bytes bytes;
    FVM_Value unused;
    if (!typed || typed->elements.size() != 64 || typed->elements[63].number != 63 ||
        fvm_avm2::write_amf3(script, out, FVM_SWF_DEFAULT_LIMIT, used, 0, bytes) != FVM_OK ||
        bytes.size() != used || std::memcmp(&payload[0], bytes.begin(), used) ||
        fvm_avm2::write_amf3_transport(script.context, out, payload.size(), bytes) != FVM_UNSUPPORTED ||
        fvm_avm2::read_amf3_transport(script.context, &payload[0], payload.size(), unused, used) != FVM_UNSUPPORTED)
    {
        return false;
    }
    Bytes deep;
    for (unsigned int i = 0; i <= FVM_AMF3_DEPTH_LIMIT; ++i)
    {
        const unsigned char item[] = {0x10, 3, 0, 1};
        deep.insert(deep.end(), item, item + sizeof(item));
    }
    deep.push_back(1);
    if (!reject(script, &deep[0], deep.size(), FVM_UNSUPPORTED))
    {
        return false;
    }
    const unsigned long previous = script.context->avm1_steps;
    script.context->avm1_steps = script.context->runtime->config.instruction_limit - 1;
    const bool exhausted = reject(script, &payload[0], payload.size(), FVM_ERROR);
    script.context->avm1_steps = previous;
    return exhausted;
}


/* EN: Test incomplete headers and payloads, wrong marker references, type coercion
 * and atomic read/write failure under small budgets in the active script.
 * RU: Проверить неполные записи, ошибочные типы ссылок, приведение и атомарный
 * отказ чтения и записи при малых бюджетах в активном скрипте. */
bool boundaries(fvm_avm2::Script &script, const FVM_Value &decoded)
{
    const unsigned char fixed[] = {0x0d, 1, 2};
    const unsigned char alias[] = {0x10, 1, 0, 3, 'X'};
    const unsigned char missing[] = {0x10, 1, 0, 0};
    const unsigned char absent[] = {0x0d, 0};
    const unsigned char mixed[] = {0x10, 3, 0, 1, 0x0e, 0};
    const unsigned char wrong[] = {9, 3, 1, 0x10, 0};
    const unsigned char huge[] = {0x0f, 0xff, 0xff, 0xff, 0xff, 1};
    const unsigned char one[] = {0x0e, 3, 0, 1, 2, 3, 4};
    const unsigned char object[] = {0x10, 3, 1, 1, 0};
    if (!reject(script, fixed, sizeof(fixed), FVM_INVALID_ARGUMENT) ||
        !reject(script, alias, sizeof(alias), FVM_UNSUPPORTED) ||
        !reject(script, missing, sizeof(missing), FVM_INVALID_ARGUMENT) ||
        !reject(script, absent, sizeof(absent), FVM_INVALID_ARGUMENT) ||
        !reject(script, mixed, sizeof(mixed), FVM_INVALID_ARGUMENT) ||
        !reject(script, wrong, sizeof(wrong), FVM_INVALID_ARGUMENT) ||
        !reject(script, huge, sizeof(huge), FVM_NOT_FOUND) ||
        !reject(script, one, sizeof(one), FVM_OUT_OF_MEMORY,
            sizeof(FVM_Object) + sizeof(fvm_avm2::VectorValue) + sizeof(FVM_Value)))
    {
        return false;
    }
    for (size_t size = 0; size < sizeof(graph); ++size)
    {
        if (!reject(script, graph, size, FVM_NOT_FOUND))
        {
            return false;
        }
    }
    FVM_Value out;
    size_t used = 0;
    if (fvm_avm2::read_amf3(script, object, sizeof(object), 3, FVM_SWF_DEFAULT_LIMIT, 0, out, used) != FVM_OK ||
        used != sizeof(object))
    {
        return false;
    }
    const fvm_avm2::VectorValue *typed = fvm_avm2::vector_value(script.context, out);
    if (!typed || typed->type != fvm_avm2::VectorObjectType || typed->elements.size() != 1 ||
        typed->elements[0].type != FVM_VALUE_NULL)
    {
        return false;
    }
    fvm_avm2::Bytes bytes;
    bytes.push_back(81);
    if (fvm_avm2::write_amf3(script, decoded, FVM_SWF_DEFAULT_LIMIT, sizeof(graph) - 1, 0, bytes) != FVM_OUT_OF_MEMORY ||
        bytes.size() != 1 || bytes[0] != 81)
    {
        return false;
    }
    fvm_avm2::ByteArray source(3);
    source.data.assign(one, one + sizeof(one) - 1);
    return fvm_avm2::byte_array_object(script, source, 0, out, FVM_SWF_DEFAULT_LIMIT, 0) == FVM_EXCEPTION &&
        source.position == 0 && fvm_exception_clear(script.context) == FVM_OK;
}


/* EN: Run the graph or its version-gate rejection in a fresh context and
 * check the engine, native resources after GC and the re-encoded bytes.
 * RU: Выполнить граф или проверку версии в новом контексте и сверить движок,
 * нативные ресурсы после сборки мусора и повторно записанные байты. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode, unsigned char version)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace;
    const Bytes swf = movie_with_payload(version, graph, sizeof(graph));
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result status = ready ? first_frame(swf, trace, context) : FVM_ERROR;
    bool ok = engine(context, mode);
    if (version == 9)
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
                check_graph(context, decoded) && limits(script) && boundaries(script, decoded);
        }
    }
    else
    {
        ok = false;
    }
    if (!ok)
    {
        std::fprintf(stderr, "Vector AMF3 SWF %u mode %d, status %d\n", version, mode, status);
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Execute both SWF versions under the interpreter and requested native JIT.
 * RU: Выполнить обе версии SWF в интерпретаторе и с запрошенным нативным JIT. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return 1;
    }
    config.instruction_limit = 1000000;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = playback(runtime, FVM_EXECUTION_INTERPRETER, 10) &&
        playback(runtime, FVM_EXECUTION_INTERPRETER, 9) &&
        playback(runtime, FVM_EXECUTION_JIT, 10) && playback(runtime, FVM_EXECUTION_JIT, 9);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS AMF3 five Vector types, aliases, cycles, bounds, GC and version gate%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
