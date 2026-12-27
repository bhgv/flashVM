/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise SWF 10 AMF3 Vector wire bytes, identities and error paths in both engines.
 * RU: Проверить байты AMF3 Vector для SWF 10, ссылки и ошибки в обоих режимах исполнения.
 */
#include "avm2_amf_fixture.hpp"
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


/* EN: Verify the Vector graph, limits and failure cases in the current movie.
 * RU: Проверить граф Vector, ограничения и ошибочные случаи в текущем фильме. */
bool verify(fvm_avm2::Script &script, const FVM_Value &decoded)
{
    return check_graph(script.context, decoded) && limits(script) && boundaries(script, decoded);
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
    const bool ok = amf_playback(runtime, FVM_EXECUTION_INTERPRETER, 10, graph, verify) &&
        amf_playback(runtime, FVM_EXECUTION_INTERPRETER, 9, graph, verify) &&
        amf_playback(runtime, FVM_EXECUTION_JIT, 10, graph, verify) &&
        amf_playback(runtime, FVM_EXECUTION_JIT, 9, graph, verify) &&
        amf_playback(runtime, FVM_EXECUTION_INTERPRETER, 10, graph, verify, FVM_AVM2_API_FP9) &&
        amf_playback(runtime, FVM_EXECUTION_JIT, 10, graph, verify, FVM_AVM2_API_FP9);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS AMF3 five Vector types, aliases, cycles, bounds, GC and version gate%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
