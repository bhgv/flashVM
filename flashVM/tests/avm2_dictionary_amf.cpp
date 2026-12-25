/* Copyright (c) 2026 bhgv
 * [GC:] EN: Check AMF3 Dictionary wire identity, weak keys, cycles and failures.
 * RU: Сверить ссылки, слабые ключи, циклы и ошибки Dictionary в AMF3.
 */
#include "avm2_amf_fixture.hpp"
#include "../src/avm2/library_dictionary.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/gc/common/weak_object.hpp"

namespace
{
using namespace avm2_test;
using fvm_avm2::dictionary_read;
using fvm_avm2::dictionary_write;


/* EN: Independent fixture. Object slots are root, plain object, nested
 * Dictionary and Vector. The first String contains an embedded zero.
 * RU: Эталонные байты. Номера объектов соответствуют корню, обычному объекту,
 * вложенному Dictionary и Vector. Первая строка содержит встроенный ноль. */
const unsigned char graph[] = {
    0x11, 11, 1, /* Five pairs with weak object keys. */
    6, 7, 'o', 0, 'k', 10, 11, 1, 3, 'p', 4, 42, 1,
    10, 2, 0x11, 0, /* The plain object is a weak key mapped to the root. */
    6, 3, 'm', 0x11, 3, 0, 0x11, 0, 0x0d, 3, 0, 255, 255, 255, 255,
    6, 3, 'r', 0x11, 4,
    6, 1, 6, 0 /* Empty key mapped to the first String by reference. */
};


/* EN: Look up a live, borrowed key in dictionary and copy the result into out.
 * RU: Найти живой заимствованный key в dictionary и скопировать значение в out. */
bool lookup(const FVM_Value &dictionary, const FVM_Value &key, FVM_Value &out)
{
    bool found = false;
    return dictionary.type == FVM_VALUE_OBJECT &&
        dictionary_read(*dictionary.object, key, out, found) == FVM_OK && found;
}


/* [GC:] EN: Check both kinds of key, repeated references and cycles after
 * collection in context. The first object is still live through a string key.
 * RU: После сборки в context проверить оба вида ключей, повторные ссылки и циклы.
 * Первый объект всё ещё достижим через строковый ключ. */
bool check_graph(FVM_Context *context, const FVM_Value &root)
{
    FVM_Value key, plain, number, nested, repeated, vector;
    if (!fvm_avm2::dictionary_value(context, root) ||
        fvm_value_string_bytes(&key, "o\0k", 3) != FVM_OK || !lookup(root, key, plain) ||
        plain.type != FVM_VALUE_OBJECT || fvm_object_get(context, plain.object, "p", &number) != FVM_OK ||
        number.type != FVM_VALUE_NUMBER || number.number != 42 ||
        !lookup(root, plain, repeated) || repeated.object != root.object ||
        fvm_value_string(&key, "m") != FVM_OK || !lookup(root, key, nested) ||
        !fvm_avm2::dictionary_value(context, nested) ||
        fvm_value_string(&key, "r") != FVM_OK || !lookup(root, key, repeated) ||
        repeated.object != nested.object || !lookup(nested, root, vector))
    {
        return false;
    }
    const fvm_avm2::VectorValue *typed = fvm_avm2::vector_value(context, vector);
    return typed && typed->type == fvm_avm2::VectorIntType && typed->elements.size() == 1 &&
        typed->elements[0].number == -1 && fvm_value_string(&key, "") == FVM_OK &&
        lookup(root, key, repeated) && repeated.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&repeated) == 3 && !std::memcmp(repeated.string, "o\0k", 3);
}


/* [GC:] EN: Read otherwise unreachable object keys using the selected weak
 * flag. Compare the next encoding with the original or an empty weak dictionary.
 * RU: Прочитать иначе недостижимый объектный ключ при заданном weak. Сверить
 * повторную запись с оригиналом либо пустым слабым словарём. */
bool lifetime(fvm_avm2::Script &script, unsigned char weak)
{
    const unsigned char pair[] = {0x11, 3, weak, 10, 11, 1, 1, 10, 1, 1};
    const unsigned char empty[] = {0x11, 1, 1};
    FVM_Value out;
    size_t used = 0;
    if (fvm_avm2::read_amf3(script, pair, sizeof(pair), 3, FVM_SWF_DEFAULT_LIMIT, 0, out, used) != FVM_OK ||
        used != sizeof(pair) || !fvm_avm2::dictionary_value(script.context, out))
    {
        return false;
    }
    FVM_ObjectRootScope root(script.context, out.object);
    const size_t slot = fvm_avm2::dictionary_next(*out.object, 0);
    const FVM_Value key = fvm_avm2::dictionary_element(*out.object, slot, false);
    const FVM_Value value = fvm_avm2::dictionary_element(*out.object, slot, true);
    if (!slot || key.type != FVM_VALUE_OBJECT || value.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    FVM_WeakObjectRef observed(*key.object);
    FVM_WeakObjectRef payload(*value.object);
    fvm_avm2::Bytes bytes;
    const size_t expected = weak ? sizeof(empty) : sizeof(pair);
    return fvm_gc_collect(script.context, 0) == FVM_OK && (observed.get() == 0) == (weak != 0) &&
        fvm_gc_collect(script.context, 0) == FVM_OK && (payload.get() == 0) == (weak != 0) &&
        fvm_avm2::write_amf3(script, out, FVM_SWF_DEFAULT_LIMIT, sizeof(pair), 0, bytes) == FVM_OK &&
        bytes.size() == expected && !std::memcmp(bytes.begin(), weak ? empty : pair, expected);
}


/* EN: Verify that unsupported input leaves a destination's existing bytes
 * and position unchanged, with the expected guest error ID.
 * RU: Проверить неизменность байтов и позиции назначения и точный код
 * ошибки скрипта при неподдерживаемом входном значении. */
bool refused(fvm_avm2::Script &script, const FVM_Value &input)
{
    fvm_avm2::ByteArray output(3);
    output.data.push_back(81);
    output.data.push_back(73);
    output.position = 1;
    FVM_Value unused, error, id;
    return fvm_avm2::byte_array_object(script, output, &input, unused, FVM_SWF_DEFAULT_LIMIT, 0) == FVM_EXCEPTION &&
        output.position == 1 && output.data.size() == 2 && output.data[0] == 81 && output.data[1] == 73 &&
        fvm_exception_get(script.context, &error) == FVM_OK && error.type == FVM_VALUE_OBJECT &&
        fvm_object_get(script.context, error.object, "errorID", &id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == 2004 && fvm_exception_clear(script.context) == FVM_OK;
}


/* EN: Exercise integer-to-decimal wire conversion. Distinct in-memory keys 123
 * and "123" must survive an ambiguous write attempt unchanged in either order.
 * RU: Проверить запись целого как десятичной строки. Различные ключи 123 и
 * "123" должны сохраниться при отказе записи в обоих порядках. */
bool collision(fvm_avm2::Script &script, bool string_first)
{
    const unsigned char only_number[] = {0x11, 3, 0, 6, 7, '1', '2', '3', 4, 42};
    FVM_Value out, text, number, first, second, check;
    if (fvm_avm2::new_library_value(script.context, fvm_avm2::NativeDictionary, out) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope root(script.context, out.object);
    FVM_Object &map = *out.object;
    fvm_value_boolean(&map.indexed[fvm_avm2::LibraryFirst], 0);
    fvm_value_number(&number, 123);
    fvm_value_number(&first, 42);
    fvm_value_number(&second, 7);
    if (fvm_value_string(&text, "123") != FVM_OK ||
        dictionary_write(map, string_first ? text : number, first) != FVM_OK ||
        dictionary_write(map, string_first ? number : text, second) != FVM_OK ||
        !refused(script, out) || !lookup(out, number, check) || check.number != (string_first ? 7 : 42) ||
        !lookup(out, text, check) || check.number != (string_first ? 42 : 7))
    {
        return false;
    }
    fvm_avm2::dictionary_erase(map, text);
    fvm_avm2::Bytes bytes;
    if (dictionary_write(map, number, first) != FVM_OK ||
        fvm_avm2::write_amf3(script, out, FVM_SWF_DEFAULT_LIMIT, sizeof(only_number), 0, bytes) != FVM_OK ||
        bytes.size() != sizeof(only_number) || std::memcmp(bytes.begin(), only_number, sizeof(only_number)))
    {
        return false;
    }
    fvm_value_number(&number, 1.5);
    fvm_value_boolean(&text, 1);
    return dictionary_write(map, string_first ? text : number, first) == FVM_OK && refused(script, out);
}


/* EN: Use 64 one-byte names to span a two-byte pair count. Ensure the next
 * record is unread, and that failed writes publish no partial result.
 * RU: Использовать 64 однобайтовых имени для двухбайтового счётчика пар.
 * Проверить остаток входа и отсутствие частичного результата при отказах. */
bool many(fvm_avm2::Script &script)
{
    const unsigned char header[] = {0x11, 0x81, 1, 0};
    Bytes payload(header, header + sizeof(header));
    for (unsigned char i = 0; i < 64; ++i)
    {
        const unsigned char pair[] = {6, 3, i, 4, i};
        payload.insert(payload.end(), pair, pair + sizeof(pair));
    }
    payload.push_back(1);
    FVM_Value out;
    size_t used = 0;
    if (fvm_avm2::read_amf3(script, &payload[0], payload.size(), 3, FVM_SWF_DEFAULT_LIMIT, 0, out, used) != FVM_OK ||
        used != payload.size() - 1 || !fvm_avm2::dictionary_value(script.context, out))
    {
        return false;
    }
    FVM_ObjectRootScope root(script.context, out.object);
    fvm_avm2::Bytes bytes;
    if (fvm_avm2::write_amf3(script, out, FVM_SWF_DEFAULT_LIMIT, used, 0, bytes) != FVM_OK ||
        bytes.size() != used || std::memcmp(&payload[0], bytes.begin(), used))
    {
        return false;
    }
    bytes.resize(1);
    bytes[0] = 73;
    const unsigned long previous = script.context->avm1_steps;
    script.context->avm1_steps = script.context->runtime->config.instruction_limit - 16;
    const FVM_Result failed = fvm_avm2::write_amf3(script, out, FVM_SWF_DEFAULT_LIMIT, used, 0, bytes);
    script.context->avm1_steps = previous;
    return failed == FVM_ERROR &&
        fvm_avm2::write_amf3(script, out, sizeof(FVM_Value), used, 0, bytes) == FVM_OUT_OF_MEMORY &&
        bytes.size() == 1 && bytes[0] == 73;
}


/* EN: Verify bad keys, duplicate names and references, malformed flags,
 * truncation, resource limits and unversioned transport refusal in script.
 * RU: Проверить ошибочные ключи, повторные имена и ссылки, неверные флаги,
 * усечение, лимиты и отказ транспорта без версии в script. */
bool boundaries(fvm_avm2::Script &script, const FVM_Value &decoded)
{
    const unsigned char flag[] = {0x11, 1, 2};
    const unsigned char missing[] = {0x11, 0};
    const unsigned char wrong[] = {9, 3, 1, 0x11, 0};
    const unsigned char number[] = {0x11, 3, 0, 4, 1, 1};
    const unsigned char null_key[] = {0x11, 3, 0, 1, 1};
    const unsigned char duplicate[] = {0x11, 5, 0, 6, 3, 'k', 1, 6, 0, 2};
    const unsigned char twice[] = {0x11, 5, 0, 0x11, 0, 1, 0x11, 0, 2};
    const unsigned char too_many[] = {0x11, 0x88, 0x80, 3, 1};
    if (!reject(script, flag, sizeof(flag), FVM_INVALID_ARGUMENT) ||
        !reject(script, missing, sizeof(missing), FVM_INVALID_ARGUMENT) ||
        !reject(script, wrong, sizeof(wrong), FVM_INVALID_ARGUMENT) ||
        !reject(script, number, sizeof(number), FVM_UNSUPPORTED) ||
        !reject(script, null_key, sizeof(null_key), FVM_UNSUPPORTED) ||
        !reject(script, duplicate, sizeof(duplicate), FVM_INVALID_ARGUMENT) ||
        !reject(script, twice, sizeof(twice), FVM_INVALID_ARGUMENT) ||
        !reject(script, too_many, sizeof(too_many), FVM_UNSUPPORTED) ||
        !reject(script, graph, sizeof(graph), FVM_OUT_OF_MEMORY, sizeof(FVM_Object)))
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
    Bytes nested;
    for (unsigned int i = 0; i <= FVM_AMF3_DEPTH_LIMIT; ++i)
    {
        const unsigned char dictionary[] = {0x11, 3, 0, 6, 1};
        nested.insert(nested.end(), dictionary, dictionary + sizeof(dictionary));
    }
    nested.push_back(1);
    if (!reject(script, &nested[0], nested.size(), FVM_UNSUPPORTED))
    {
        return false;
    }
    fvm_avm2::Bytes bytes;
    bytes.push_back(77);
    size_t used = 0;
    FVM_Value unused;
    if (fvm_avm2::write_amf3_transport(script.context, decoded, sizeof(graph), bytes) != FVM_UNSUPPORTED ||
        fvm_avm2::read_amf3_transport(script.context, graph, sizeof(graph), unused, used) != FVM_UNSUPPORTED ||
        fvm_avm2::write_amf3(script, decoded, FVM_SWF_DEFAULT_LIMIT, sizeof(graph) - 1, 0, bytes) != FVM_OUT_OF_MEMORY ||
        bytes.size() != 1 || bytes[0] != 77)
    {
        return false;
    }
    const unsigned long previous = script.context->avm1_steps;
    script.context->avm1_steps = script.context->runtime->config.instruction_limit - 1;
    const bool exhausted = reject(script, graph, sizeof(graph), FVM_ERROR);
    script.context->avm1_steps = previous;
    return exhausted;
}


/* EN: Check the borrowed graph and run independent codec probes in its script.
 * RU: Проверить переданный граф и отдельные случаи кодека в его скрипте. */
bool verify(fvm_avm2::Script &script, const FVM_Value &decoded)
{
    return check_graph(script.context, decoded) && lifetime(script, 0) && lifetime(script, 1) &&
        collision(script, false) && collision(script, true) && many(script) && boundaries(script, decoded);
}
}


/* EN: Run both SWF versions under the interpreter and native JIT when available.
 * RU: Запустить обе версии SWF в интерпретаторе и нативном JIT при его наличии. */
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
        amf_playback(runtime, FVM_EXECUTION_JIT, 9, graph, verify);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS AMF3 Dictionary bytes, keys, cycles, weak GC, collisions, bounds and version gate%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
