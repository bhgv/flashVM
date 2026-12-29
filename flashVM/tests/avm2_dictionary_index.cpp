/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise typed hashing, private slot reuse, Watch pagination and native probe costs.
 * RU: Проверить типизированное хеширование, возврат ячеек, страницы Watch и стоимость запросов.
 */
#include "../src/avm2/dictionary_index.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/core/debug_snapshot.h"
#include "../src/core/object_root_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../ports/monotonic_port.h"
#include "flashvm/gc.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>

namespace
{
using namespace fvm_avm2;
using fvm_movieclip_storage::number;
using fvm_movieclip_storage::object;


/* [GC:] EN: Create an owner-local Dictionary with the selected weak-key policy.
 * RU: Создать в context словарь с выбранной политикой слабых ключей. */
FVM_Object *create(FVM_Context *context, bool weak)
{
    FVM_Value map;
    if (new_library_value(context, NativeDictionary, map) != FVM_OK)
    {
        return 0;
    }
    fvm_value_boolean(&map.object->indexed[LibraryFirst], weak);
    return map.object;
}


/* EN: Match an exact key in map against a numeric value.
 * RU: Проверить числовое значение в map по точному ключу key. */
bool reads(FVM_Object &map, const FVM_Value &key, double value)
{
    bool found = false;
    FVM_Value out;
    return dictionary_read(map, key, out, found) == FVM_OK && found &&
        out.type == FVM_VALUE_NUMBER && out.number == value;
}


/* EN: Two unequal doubles with equal folded halves force a full hash collision.
 * Verify overwrite, erase, NaN and signed zero separately in context.
 * RU: Два разных числа с совпадающей свёрткой половин дают коллизию хеша.
 * Проверить замену, удаление, NaN и знаки нуля в context. */
bool typed(FVM_Context *context)
{
    FVM_Object *map = create(context, false);
    FVM_ObjectRootScope root(context, map);
    const uint64_t bits = (uint64_t(0x3ff00000) << 32) | 0x3ff00000;
    double collision;
    std::memcpy(&collision, &bits, sizeof(bits));
    const double nan = std::numeric_limits<double>::quiet_NaN();
    FVM_Value keys[10];
    keys[0] = number(0);
    keys[1] = number(collision);
    keys[2] = number(nan);
    keys[3] = object(0);
    fvm_value_undefined(&keys[4]);
    fvm_value_boolean(&keys[5], 0);
    fvm_value_boolean(&keys[6], 1);
    if (!map || keys[3].type != FVM_VALUE_NULL || dictionary_hash(keys[0]) != dictionary_hash(keys[1]) ||
        fvm_value_string(&keys[7], "0") != FVM_OK || fvm_value_string_bytes(&keys[8], "0\0a", 3) != FVM_OK ||
        fvm_value_string_bytes(&keys[9], "0\0b", 3) != FVM_OK)
    {
        return false;
    }
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        if (dictionary_write(*map, keys[i], number(i)) != FVM_OK)
        {
            return false;
        }
    }
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        if (!reads(*map, keys[i], i))
        {
            return false;
        }
    }
    if (dictionary_write(*map, number(-0.0), number(90)) != FVM_OK ||
        dictionary_write(*map, number(-nan), number(99)) != FVM_OK ||
        map->indexed.size() != LibrarySecond + 10 || !reads(*map, keys[0], 90) || !reads(*map, keys[2], 99))
    {
        return false;
    }
    const double *hit = DictionaryIndex::number(map, collision);
    if (!hit || *hit != 1)
    {
        return false;
    }
    dictionary_erase(*map, keys[1]);
    return !DictionaryIndex::number(map, collision) && reads(*map, number(-0.0), 90) &&
        dictionary_write(*map, keys[1], number(42)) == FVM_OK && reads(*map, keys[1], 42);
}


/* [GC:] EN: Expire several keys after a resize. Refill the holes in ascending order,
 * then walk a Watch page both continuously and starting at a saved ordinal.
 * RU: Освободить несколько ключей после роста таблицы и занять ячейки по возрастанию.
 * Проверить страницу Watch целиком и с сохранённой позиции. */
bool retire(FVM_Context *context)
{
    FVM_Object *map = create(context, true);
    FVM_ObjectRootScope root(context, map);
    if (!map)
    {
        return false;
    }
    for (unsigned int i = 0; i < 80; ++i)
    {
        FVM_Object *key = 0;
        if (fvm_object_create(context, &key) != FVM_OK ||
            (i % 2 && fvm_gc_pin(context, key) != FVM_OK) ||
            dictionary_write(*map, object(key), number(i)) != FVM_OK)
        {
            return false;
        }
    }
    if (fvm_gc_collect(context, 0) != FVM_OK || dictionary_next(*map, 0) != LibrarySecond + 1)
    {
        return false;
    }
    for (unsigned int i = 0; i < 80; i += 2)
    {
        if (dictionary_write(*map, number(i), number(i)) != FVM_OK ||
            dictionary_element(*map, LibrarySecond + i, true).number != i)
        {
            return false;
        }
    }
    unsigned long cursor = 0;
    const void *next = 0;
    FVM_Value key, pair, out;
    for (unsigned long i = 0; i < LibrarySecond + 80; ++i)
    {
        if (i == 45)
        {
            next = 0;
        }
        const int status = fvm_debug_dictionary_next(map, &cursor, &next, &key, &pair);
        if (cursor != i + 1 || status != (i < LibrarySecond ? -1 : 1))
        {
            return false;
        }
        if (status > 0 && (!fvm_debug_dictionary_pair(pair.object, &key, &out) ||
            out.number != i - LibrarySecond || !reads(*map, key, out.number)))
        {
            return false;
        }
    }
    return !fvm_debug_dictionary_next(map, &cursor, &next, &key, &pair);
}


/* EN: Verify lazy append, every growth step, the existing pair limit and lowest-hole reuse.
 * RU: Проверить отложенную индексацию, рост, прежний предел пар и возврат младшей ячейки. */
bool capacity(FVM_Context *context)
{
    FVM_Object *map = create(context, false);
    FVM_ObjectRootScope root(context, map);
    if (!map || dictionary_append(*map, 0, number(0), number(0)) != FVM_OK ||
        !reads(*map, number(0), 0) || dictionary_append(*map, 1, number(1), number(1)) != FVM_OK)
    {
        return false;
    }
    const unsigned int count = FVM_AVM2_DICTIONARY_ENTRY_LIMIT;
    for (unsigned int i = 2; i < count; ++i)
    {
        if (dictionary_write(*map, number(i), number(i)) != FVM_OK)
        {
            return false;
        }
    }
    if (dictionary_write(*map, number(count), number(0)) != FVM_UNSUPPORTED ||
        dictionary_write(*map, number(17), number(17)) != FVM_OK)
    {
        return false;
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        if (!reads(*map, number(i), i))
        {
            return false;
        }
    }
    dictionary_erase(*map, number(57));
    dictionary_erase(*map, number(12));
    return dictionary_write(*map, number(count), number(45)) == FVM_OK &&
        dictionary_element(*map, LibrarySecond + 12, false).number == count &&
        dictionary_write(*map, number(count + 1), number(46)) == FVM_OK &&
        dictionary_element(*map, LibrarySecond + 57, false).number == count + 1;
}


/* EN: Time direct hits and misses separately from VM dispatch using the SWF benchmark key range.
 * RU: Замерить попадания и промахи отдельно от диспетчеризации VM с диапазоном ключей теста SWF. */
bool benchmark(FVM_Context *context)
{
    FVM_Object *map = create(context, false);
    FVM_ObjectRootScope root(context, map);
    if (!map)
    {
        return false;
    }
    const unsigned int count = 1024;
    for (unsigned int i = 0; i < count; ++i)
    {
        if (dictionary_write(*map, number(i), number(i)) != FVM_OK)
        {
            return false;
        }
    }
    for (unsigned int miss = 0; miss < 2; ++miss)
    {
        double times[7];
        for (size_t sample = 0; sample < 7; ++sample)
        {
            double begin, end;
            if (!fvm_port_monotonic_ms(&begin))
            {
                return false;
            }
            for (unsigned int i = 0; i < 8 * count; ++i)
            {
                const double key = miss * count + i % count;
                bool found = false;
                FVM_Value out;
                if (dictionary_read(*map, number(key), out, found) != FVM_OK ||
                    found == (miss != 0) || (found && out.number != key))
                {
                    return false;
                }
            }
            if (!fvm_port_monotonic_ms(&end))
            {
                return false;
            }
            times[sample] = end - begin;
        }
        std::sort(times, times + 7);
        std::printf("Dictionary native %s %.4f ms for 8192 probes\n", miss ? "miss" : "hit", times[3]);
    }
    return true;
}
}


/* EN: Run the owner-local regressions or the optional --benchmark, releasing the context on exit.
 * RU: Выполнить проверки владельца либо замер --benchmark и освободить контекст. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK;
    if (ok)
    {
        if (argc == 2 && std::strcmp(argv[1], "--benchmark") == 0)
        {
            ok = benchmark(context);
        }
        else
        {
            ok = typed(context) && retire(context) && capacity(context);
        }
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    std::puts(ok ? "PASS Dictionary index" : "FAIL Dictionary index");
    return ok ? 0 : 1;
}
