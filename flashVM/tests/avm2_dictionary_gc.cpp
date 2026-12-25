/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise Dictionary key identity, weak retirement and live values in both collectors.
 * RU: Сверить идентичность ключей Dictionary, слабые ссылки и время жизни значений в обоих GC.
 */
#include "avm2_gc_probe.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/metamethod.h"
#include "flashvm/table.h"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/library_dictionary.hpp"
#include "../src/core/runtime.hpp"
#include "../src/gc/common/weak_object.hpp"
#include "../src/standard/movieclip_storage.hpp"

namespace
{
using namespace avm2_test;
using fvm_avm2::dictionary_element;
using fvm_avm2::dictionary_next;
using fvm_avm2::dictionary_read;
using fvm_avm2::dictionary_write;
using fvm_movieclip_storage::object;


/* [GC:] EN: Publish Dictionary instances and a key in script globals of a SWF
 * of the requested version. Exercise late access and enumeration before GC.
 * RU: Поместить экземпляры Dictionary и ключ в глобальные слоты SWF заданной
 * версии. Проверить поздний доступ и перебор до сборки мусора. */
Bytes image(unsigned char version)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Dictionary", "weakMap", "strongMap", "anchor", "flash.utils",
        "untilExit", "retiring"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char script[] = {
        3, 0x16, 0, 0x16, 6, 2, 1, 1,
        9, 7, 1, 1, 7, 2, 2, 7, 1, 3, 7, 1, 4, 7, 1, 5, 0x1b, 1, 7, 1, 7, 7, 1, 8,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 5,
        3, 0, 1, 2, 0, 4, 0, 2, 2, 0, 5, 0, 3, 0, 0, 7, 0, 4, 2, 0, 8, 0, 5, 2, 0, 1
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30,
        0x5d, 3, 0x60, 2, 0x26, 0x42, 1, 0x68, 3,
        0x5d, 4, 0x60, 2, 0x42, 0, 0x68, 4,
        0x5d, 5, 0x55, 0, 0x68, 5,
        0x60, 3, 0xd5, 0x60, 5, 0xd6, 0x55, 0, 0xd7,
        0xd1, 0xd2, 0x24, 1, 0x61, 6, /* Replace a scalar with an object at the same key. */
        0xd1, 0xd2, 0xd3, 0x61, 6,
        0x5d, 1, 0xd1, 0xd2, 0x66, 6, 0xd3, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x55, 0, 0x66, 6, 0x21, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0xd1, 0xb4, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0xd1, 0x24, 0, 0x1f, 0x1e, 0xd2, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0xd1, 0x24, 0, 0x1f, 0x23, 0xd3, 0xac, 0x4f, 1, 1,
        0x60, 4, 0x55, 0, 0x55, 0, 0x61, 6,
        0x5d, 7, 0x60, 2, 0x26, 0x42, 1, 0x68, 7,
        0x60, 7, 0x60, 4, 0x60, 4, 0x61, 6, /* Keep an active handle until context destruction. */
        0x5d, 8, 0x60, 2, 0x26, 0x42, 1, 0x68, 8,
        0x47
    };
    body(abc, 0, 5, 4, 0, 1, code, sizeof(code));
    return movie(abc, 0, false, version);
}


/* [GC:] EN: Run one complete owner pass in context. For a non-null worker probe,
 * require a real submitted and committed job rather than a synchronous fallback.
 * RU: Провести один полный проход владельца context. Если задан worker, проверить
 * действительную отправку и применение задания без синхронного отката. */
bool collect(FVM_Context *context, Probe *worker)
{
    if (!worker)
    {
        return fvm_gc_collect(context, 0) == FVM_OK;
    }
    FVM_GCBackgroundStats before, after;
    fvm_gc_background_stats(context, &before);
    fvm_port_sync_lock(worker->sync);
    worker->awake = false;
    fvm_port_sync_unlock(worker->sync);
    for (size_t i = 0; i < 16 * FVM_GC_CAPTURE_ROW_LIMIT; ++i)
    {
        FVM_Object *garbage = 0;
        if (fvm_object_create(context, &garbage) != FVM_OK)
        {
            return false;
        }
    }
    int more = 0;
    do
    {
        if (fvm_gc_background_step(context, &more) != FVM_OK)
        {
            return false;
        }
    } while (more);
    fvm_gc_background_stats(context, &after);
    if (!after.pending || after.submitted != before.submitted + 1)
    {
        return false;
    }
    fvm_port_sync_lock(worker->sync);
    for (unsigned int attempt = 0; !worker->awake && attempt < 30; ++attempt)
    {
        fvm_port_sync_wait_ms(worker->sync, 100);
    }
    const bool ready = worker->awake;
    fvm_port_sync_unlock(worker->sync);
    if (!ready || fvm_gc_background_step(context, 0) != FVM_OK)
    {
        return false;
    }
    fvm_gc_background_stats(context, &after);
    return !after.pending && after.completed == before.completed + 1 && after.detached > before.detached;
}


/* [GC:] EN: Pin the dying key in args until the next pass. Ignore receiver
 * and state, return the pin status and no guest result in out.
 * RU: Удержать освобождаемый ключ из args до следующего прохода. Игнорировать
 * receiver и state, вернуть статус удержания и пустое значение в out. */
FVM_Result revive(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args,
                  FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    return count && args[0].type == FVM_VALUE_OBJECT ? fvm_gc_pin(context, args[0].object) : FVM_ERROR;
}


/* [GC:] EN: A finalizer can restore reachability during remark. Only after
 * unpinning the key may its value disappear on a subsequent collection.
 * RU: Финализатор может восстановить достижимость при перемаркировке.
 * Только после снятия удержания ключа значение может исчезнуть при следующей сборке. */
bool expiry(FVM_Context *context, Probe *worker, FVM_Object &weak, FVM_Value &anchor)
{
    const size_t slot = dictionary_next(weak, 0);
    const FVM_Value value = dictionary_element(weak, slot, true);
    FVM_Object *meta = 0;
    if (!slot || dictionary_next(weak, slot) || value.type != FVM_VALUE_OBJECT ||
        anchor.type != FVM_VALUE_OBJECT || fvm_object_create(context, &meta) != FVM_OK ||
        fvm_meta_register(context, meta, "__gc", revive, 0) != FVM_OK ||
        fvm_table_set_metatable(context, anchor.object, meta) != FVM_OK)
    {
        return false;
    }
    FVM_WeakObjectRef key(*anchor.object);
    FVM_WeakObjectRef watch(*value.object);
    fvm_value_undefined(&anchor);
    if (!collect(context, worker) || !key.get() || !watch.get() ||
        dictionary_element(weak, slot, false).object != key.get() ||
        dictionary_element(weak, slot, true).object != watch.get() ||
        fvm_gc_unpin(context, key.get()) != FVM_OK)
    {
        std::fputs("Dictionary lost a revived key or its value\n", stderr);
        return false;
    }
    if (!collect(context, worker) || key.get() || dictionary_next(weak, 0) ||
        dictionary_element(weak, slot, true).type != FVM_VALUE_UNDEFINED)
    {
        std::fputs("Dictionary still exposes a dead key\n", stderr);
        return false;
    }
    if (!collect(context, worker) || watch.get())
    {
        std::fputs("Dictionary retained the value after key expiry\n", stderr);
        return false;
    }
    return true;
}


/* [GC:] EN: Keep an erased pair pinned like a debugger while reusing its slot.
 * A strong link from the replacement value to its weak key must still be traced.
 * RU: Удержать удалённую пару как в отладчике и переиспользовать её ячейку.
 * Сильная ссылка из нового значения на слабый ключ должна обходиться сборщиком. */
bool reuse(FVM_Context *context, Probe *worker, FVM_Object &weak)
{
    FVM_Object *first = 0;
    FVM_Object *key = 0;
    FVM_Object *payload = 0;
    if (fvm_object_create(context, &first) != FVM_OK || fvm_object_create(context, &key) != FVM_OK ||
        fvm_object_create(context, &payload) != FVM_OK || dictionary_write(weak, object(first), object(payload)) != FVM_OK)
    {
        return false;
    }
    const size_t slot = dictionary_next(weak, 0);
    if (!slot)
    {
        return false;
    }
    FVM_Object *pair = weak.indexed[static_cast<unsigned long>(slot)].object;
    if (!pair || fvm_gc_pin(context, pair) != FVM_OK)
    {
        return false;
    }
    FVM_WeakObjectRef observed(*pair);
    FVM_WeakObjectRef previous(*first);
    FVM_WeakObjectRef active(*key);
    FVM_WeakObjectRef watch(*payload);
    fvm_avm2::dictionary_erase(weak, object(first));
    FVM_Value link = object(key);
    if (dictionary_write(weak, link, object(payload)) != FVM_OK || dictionary_next(weak, 0) != slot ||
        fvm_object_set(context, payload, "back", &link) != FVM_OK ||
        !collect(context, worker) || previous.get() || !active.get() || !watch.get() ||
        dictionary_element(weak, slot, true).object != payload || fvm_gc_unpin(context, pair) != FVM_OK)
    {
        return false;
    }
    fvm_value_undefined(&link);
    return fvm_object_set(context, payload, "back", &link) == FVM_OK && collect(context, worker) &&
        !observed.get() && !active.get() && !dictionary_next(weak, 0) && collect(context, worker) && !watch.get();
}


/* [GC:] EN: Retire owner and its pair together. If pinned, release the
 * key only after the pair is gone. An unlinked handle must never run again.
 * RU: Удалить owner вместе с парой. При pinned снять удержание ключа после
 * удаления пары. Отсоединённая ссылка не должна обрабатываться повторно. */
bool detach(FVM_Context *context, Probe *worker, FVM_Value &owner, bool pinned)
{
    FVM_Object *key = 0;
    FVM_Object *payload = 0;
    if (fvm_object_create(context, &key) != FVM_OK || fvm_object_create(context, &payload) != FVM_OK ||
        (pinned && fvm_gc_pin(context, key) != FVM_OK) || dictionary_write(*owner.object, object(key), object(payload)) != FVM_OK)
    {
        return false;
    }
    FVM_WeakObjectRef map(*owner.object);
    FVM_WeakObjectRef active(*key);
    FVM_WeakObjectRef watch(*payload);
    fvm_value_undefined(&owner);
    if (!collect(context, worker) || map.get() || watch.get() || (active.get() != 0) != pinned)
    {
        return false;
    }
    return (!pinned || fvm_gc_unpin(context, key) == FVM_OK) && collect(context, worker) && !active.get();
}


/* [GC:] EN: Inspect script globals under root and compare strong keys and
 * primitive keys with the weak object cases for this collector.
 * RU: Прочитать глобальные слоты root и сопоставить сильные и примитивные
 * ключи со слабыми объектными ключами в данном сборщике. */
bool inspect(FVM_Context *context, Probe *worker, FVM_Object *root)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != 6)
    {
        return false;
    }
    fvm_detail::vector<FVM_Value> &slots = plan->entries[0].state.values;
    if (!fvm_avm2::dictionary_value(context, slots[1]) || !fvm_avm2::dictionary_value(context, slots[2]) ||
        !fvm_avm2::dictionary_value(context, slots[4]) || !fvm_avm2::dictionary_value(context, slots[5]))
    {
        return false;
    }
    FVM_Object &weak = *slots[1].object;
    FVM_Object &strong = *slots[2].object;
    const size_t cursor = dictionary_next(strong, 0);
    const FVM_Value key = dictionary_element(strong, cursor, false);
    const FVM_Value payload = dictionary_element(strong, cursor, true);
    if (!cursor || key.type != FVM_VALUE_OBJECT || payload.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    FVM_WeakObjectRef strong_key(*key.object);
    FVM_WeakObjectRef strong_value(*payload.object);
    if (!expiry(context, worker, weak, slots[3]) || !reuse(context, worker, weak))
    {
        return false;
    }
    FVM_Value primitive, value, out;
    bool present = false;
    if (fvm_value_string(&primitive, "stable") != FVM_OK ||
        fvm_value_string(&value, "value") != FVM_OK || dictionary_write(weak, primitive, value) != FVM_OK ||
        !collect(context, worker) || dictionary_read(weak, primitive, out, present) != FVM_OK || !present ||
        out.type != FVM_VALUE_STRING || fvm_value_string_size(&out) != 5 || std::memcmp(out.string, "value", 5))
    {
        return false;
    }
    return detach(context, worker, slots[1], true) && detach(context, worker, slots[5], false) &&
        dictionary_read(*slots[4].object, slots[2], out, present) == FVM_OK && present &&
        out.type == FVM_VALUE_OBJECT && out.object == &strong && strong_key.get() && strong_value.get() &&
        dictionary_element(strong, cursor, false).object == strong_key.get() &&
        dictionary_element(strong, cursor, true).object == strong_value.get();
}


/* [GC:] EN: Run one combination of engine, collector and string policy. Destroy
 * the context only after native observers have left their lexical scopes.
 * RU: Проверить сочетание движка, сборщика и режима строк. Освободить контекст
 * после выхода нативных наблюдателей из областей видимости. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, bool background, int strings)
{
    Probe worker;
    worker.sync = fvm_port_sync_create();
    worker.awake = false;
    if (!worker.sync)
    {
        return false;
    }
    FVM_Context *context = 0;
    Trace trace;
    const Bytes swf = image(strings == FVM_GC_STRINGS_ARENA ? 9 : 10);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    FVM_Result status = FVM_ERROR;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_gc_string_mode(context, strings) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == FVM_OK &&
        trace.lines == std::vector<std::string>(5, "true") &&
        fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        stats.native_entries == (native ? 1U : 0U) && stats.interpreter_entries == (native ? 0U : 1U);
    if (ok && background)
    {
        fvm_gc_background_notify(context, wake, &worker);
        ok = fvm_gc_mode(context, 100) == FVM_OK;
    }
    if (ok)
    {
        ok = inspect(context, background ? &worker : 0, trace.root);
    }
    if (!ok)
    {
        std::fprintf(stderr, "Dictionary GC mode %d background %d strings %d status %d, %lu traces\n",
            mode, background, strings, status, static_cast<unsigned long>(trace.lines.size()));
    }
    fvm_context_destroy(context);
    fvm_port_sync_destroy(worker.sync);
    return ok;
}
}


/* EN: Check both execution engines, both collectors and both string policies.
 * RU: Проверить оба движка исполнения, оба сборщика и оба режима строк. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool ok = true;
    for (unsigned int background = 0; ok && background < 2; ++background)
    {
        for (int strings = FVM_GC_STRINGS_ARENA; ok && strings <= FVM_GC_STRINGS_TRACED; ++strings)
        {
            ok = run(runtime, FVM_EXECUTION_INTERPRETER, background != 0, strings) &&
                run(runtime, FVM_EXECUTION_JIT, background != 0, strings);
        }
    }
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS SWF 9/10 Dictionary weak key retirement, revival, reuse, owner teardown and both GC paths%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
