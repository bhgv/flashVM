/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise reference publication during capture and stale-result rejection.
 * RU: Проверить публикацию ссылок при копировании и отклонение устаревшего результата.
 */
#include "../src/core/runtime.hpp"
#include "../src/core/value_vector_root_scope.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/avm2/domain_references.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/gc/common/edges.hpp"
#include "../src/standard/bitmap_state.hpp"
#include "../src/gc/background/epoch.hpp"
#include "../src/gc/background/interactive.h"
#include "../src/gc/background/workers.hpp"
#include "../ports/channel_sync.h"
#include "../ports/thread_port.h"
#include "flashvm/gc.h"
#include "flashvm/stack.h"
#include "flashvm/userdata.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{


/* [GC:] EN: Keep the worker's publication lock busy until the owner probes it.
 * RU: Удержать мьютекс публикации потока до проверки владельцем. */
struct Gate
{
    FVM_PortSync *sync; /* Guards entered and leave. */
    bool entered;      /* Trace worker is inside its wake. */
    bool leave;        /* Owner has probed all three queue operations. */
};


/* [GC:] EN: Stall a test wake with a bounded escape for a blocking regression.
 * RU: Задержать тестовый сигнал с тайм-аутом на случай блокировки. */
void hold_wake(void *state)
{
    Gate &gate = *static_cast<Gate *>(state);
    fvm_port_sync_lock(gate.sync);
    gate.entered = true;
    fvm_port_sync_signal_all(gate.sync);
    for (unsigned int attempt = 0; !gate.leave && attempt < 30; ++attempt)
    {
        fvm_port_sync_wait_ms(gate.sync, 100);
    }
    fvm_port_sync_unlock(gate.sync);
}


/* [GC:] EN: Verify that polling, submission and retirement return while the
 * trace lane still owns the queue lock.
 * RU: Проверить возврат опроса, отправки и освобождения, пока очередь
 * заблокирована потоком обхода. */
bool queue_contention(FVM_Runtime *runtime)
{
    Gate gate = {fvm_port_sync_create(), false, false};
    if (!gate.sync)
    {
        return false;
    }
    FVM_GCWorkers *workers = fvm_gc_runtime_workers(runtime);
    if (!workers)
    {
        fvm_port_sync_destroy(gate.sync);
        return false;
    }
    FVM_GCGraph *probe = new FVM_GCGraph(0, 0, 0, 0, false);
    probe->wake = hold_wake;
    probe->wake_state = &gate;
    bool submitted = false;
    for (unsigned int attempt = 0; !submitted && attempt < 3000; ++attempt)
    {
        submitted = fvm_gc_workers_submit(workers, probe);
        if (!submitted)
        {
            fvm_port_thread_sleep_us(1000);
        }
    }
    bool passed = false;
    if (submitted)
    {
        fvm_port_sync_lock(gate.sync);
        for (unsigned int attempt = 0; !gate.entered && attempt < 30; ++attempt)
        {
            fvm_port_sync_wait_ms(gate.sync, 100);
        }
        const bool entered = gate.entered;
        fvm_port_sync_unlock(gate.sync);
        if (entered)
        {
            FVM_GCGraph *next = new FVM_GCGraph(0, 0, 0, 0, false);
            FVM_GCRetirement *batch = new FVM_GCRetirement;
            const int status = fvm_gc_workers_ready(workers, probe);
            const bool queued = fvm_gc_workers_submit(workers, next);
            const bool retired = fvm_gc_workers_retire(workers, batch);
            passed = status < 0 && !queued && !retired;
            if (!queued)
            {
                delete next;
            }
            if (!retired)
            {
                delete batch;
            }
            fvm_port_sync_lock(gate.sync);
            gate.leave = true;
            fvm_port_sync_signal_all(gate.sync);
            fvm_port_sync_unlock(gate.sync);
            if (queued)
            {
                fvm_gc_workers_cancel(workers, next);
            }
        }
        fvm_gc_workers_cancel(workers, probe);
    }
    else
    {
        delete probe;
    }
    fvm_port_sync_destroy(gate.sync);
    return passed;
}


/* [GC:] EN: Create one same-context object and return its tagged value.
 * RU: Создать объект context и вернуть значение с его ссылкой. */
FVM_Value object(FVM_Context *context)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    if (fvm_object_create(context, &value.object) != FVM_OK)
    {
        std::fputs("could not create fixture object\n", stderr);
        std::exit(EXIT_FAILURE);
    }
    value.type = FVM_VALUE_OBJECT;
    return value;
}


/* [GC:] EN: Drive the audited checkpoint or idle owner turn if frame is null.
 * Only the harness yields. Return once the desired result is installed.
 * RU: Продвигать проверенную точку или свободный проход при нулевом frame.
 * Ожидает только тест. Вернуть управление после принятия результата. */
bool finish(FVM_Context *context, const void *frame, unsigned long completed, FVM_GCBackgroundStats &stats)
{
    for (unsigned int attempt = 0; attempt < 3000; ++attempt)
    {
        const FVM_Result result = frame ? fvm_gc_background_activation(context, frame) :
            fvm_gc_background_step(context, 0);
        if (result != FVM_OK)
        {
            return false;
        }
        fvm_gc_background_stats(context, &stats);
        if (stats.completed >= completed)
        {
            return true;
        }
        fvm_port_thread_sleep_us(1000);
    }
    return false;
}


/* [GC:] EN: Verify that branching after rollback cannot overwrite an older
 * view. Keep the records of both branches past destruction of their writer.
 * RU: Убедиться, что запись после отката не меняет старый снимок. Прочитать
 * записи обеих ветвей после уничтожения владельца. */
bool string_pages()
{
    char bytes[] = "abc";
    FVM_GCStringPages prior, latest;
    {
        FVM_GCStringPages writer;
        for (size_t i = 0; i < 95; ++i)
        {
            writer.append(bytes, 3);
        }
        if (writer.size() != 95)
        {
            return writer.size() == static_cast<size_t>(-1);
        }
        FVM_GCStringPages checkpoint(writer);
        writer.append(bytes + 1, 2);
        FVM_GCStringPages first_branch(writer);
        first_branch.swap(prior);
        writer.swap(checkpoint);
        writer.append(bytes + 2, 1);
        writer.swap(latest);
    }
    fvm_detail::vector<FVM_ContextString> first, second;
    FVM_StringGCRanges first_ranges, second_ranges;
    const size_t origin = reinterpret_cast<size_t>(bytes);
    prior.materialize(origin, first_ranges, &first);
    latest.materialize(origin, second_ranges, &second);
    return first.size() == 96 && second.size() == 96 &&
        first[0].data == bytes && second[64].length == 3 &&
        first[95].data == bytes + 1 && first[95].length == 2 &&
        second[95].data == bytes + 2 && second[95].length == 1 &&
        first_ranges[95].offset == 1 && second_ranges[95].offset == 2;
}


/* [GC:] EN: Move the only edge to target from an uncopied row to a copied row.
 * Keep neither a host pin nor an activation root for the moved value. In the
 * stale case revoke the frame and rely on current-heap validation instead.
 * RU: Перенести единственную ссылку на target из нескопированной записи в
 * скопированную, без удержания снаружи. В режиме отзыва проверить обычную приёмку. */
bool exercise(FVM_Context *context, bool audited)
{
    if (fvm_gc_mode(context, 100) != FVM_OK || fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) != FVM_OK)
    {
        return false;
    }
    const FVM_Value early = object(context);
    for (unsigned int i = 0; i < FVM_GC_CAPTURE_ROW_LIMIT * 3 / 2; ++i)
    {
        const FVM_Value first = object(context);
        const FVM_Value second = object(context);
        first.object->indexed[0] = second;
        second.object->indexed[0] = first;
    }
    const FVM_Value late = object(context);
    const FVM_Value target = object(context);
    if (fvm_set_global(context, "early", &early) != FVM_OK || fvm_set_global(context, "late", &late) != FVM_OK ||
        fvm_gc_pin(context, late.object) != FVM_OK)
    {
        return false;
    }
    late.object->indexed[0] = target;
    FVM_Value text;
    const unsigned short units[] = {'s', 'a', 0, 'f', 'e'};
    if (fvm_value_string_utf16(context, units, sizeof(units) / sizeof(*units), &text) != FVM_OK)
    {
        return false;
    }
    for (size_t i = 0; i <= FVM_GC_CAPTURE_ENTRY_LIMIT; ++i)
    {
        FVM_Value unused;
        if (fvm_value_string_utf16(context, units, sizeof(units) / sizeof(*units), &unused) != FVM_OK)
        {
            return false;
        }
    }
    ++text.string;
    --text.string_size;
    target.object->indexed[0] = text;
    const unsigned int token = 0;
    if (fvm_gc_background_activation(context, &token) != FVM_OK || context->gc_background.frame != &token)
    {
        return false;
    }
    const FVM_GCGraph &draft = *context->gc_background.graph;
    if (context->string_pages.size() == context->strings.size() &&
        (draft.string_pages.size() != context->strings.size() || !draft.ranges.empty()))
    {
        return false;
    }
    FVM_Object *newborn = 0;
    if (fvm_gc_create_newborn(context, &newborn) != FVM_OK)
    {
        return false;
    }
    if (audited)
    {
        fvm_gc_background_store(context, target);
    }
    else
    {
        context->gc_background.frame = 0;
    }
    early.object->indexed[0] = target;
    late.object->indexed.erase(0);
    FVM_GCBackgroundStats stats;
    if (!finish(context, &token, 1, stats) || stats.exact != (audited ? 1UL : 0UL) ||
        stats.detached != FVM_GC_CAPTURE_ROW_LIMIT * 3)
    {
        return false;
    }
    const FVM_Value retained = early.object->indexed.find(0)->second.object->indexed.find(0)->second;
    if (retained.type != FVM_VALUE_STRING || retained.string_size != 4 || std::memcmp(retained.string, "a\0fe", 4))
    {
        return false;
    }
    if (!audited)
    {
        return true;
    }
    /* A newborn stays in the heap beyond the sampled prefix. Use it through
     * the normal owner API only after replacing the heap descriptor. */
    FVM_Value keep;
    fvm_value_undefined(&keep);
    keep.type = FVM_VALUE_OBJECT;
    keep.object = newborn;
    if (fvm_set_global(context, "newborn", &keep) != FVM_OK)
    {
        return false;
    }
    FVM_Value undefined;
    fvm_value_undefined(&undefined);
    if (fvm_set_global(context, "late", &undefined) != FVM_OK)
    {
        return false;
    }
    for (unsigned int i = 0; i < FVM_GC_CAPTURE_ROW_LIMIT; ++i)
    {
        object(context);
    }
    /* The retained pin lies above a gap left by exact publication. */
    if (!finish(context, &token, 2, stats) || stats.exact != 2 ||
        stats.detached != FVM_GC_CAPTURE_ROW_LIMIT * 4 || fvm_gc_unpin(context, late.object) != FVM_OK)
    {
        return false;
    }
    for (unsigned int i = 0; i < FVM_GC_CAPTURE_ROW_LIMIT * 2; ++i)
    {
        object(context);
    }
    if (fvm_gc_background_activation(context, &token) != FVM_OK)
    {
        return false;
    }
    for (unsigned int i = 0; i < FVM_GC_EXACT_TAIL_LIMIT; ++i)
    {
        if (fvm_gc_create_newborn(context, &newborn) != FVM_OK || context->gc_background.frame != &token)
        {
            return false;
        }
    }
    return fvm_gc_create_newborn(context, &newborn) == FVM_OK && !context->gc_background.frame &&
        finish(context, &token, 3, stats) && stats.exact == 2;
}

/* [GC:] EN: Reach a wide Vector solely through a published frame root. On a
 * revoked epoch, preserve the old string in one unchanged vector and discover
 * both late references in the changed vector through current-heap validation.
 * RU: Удержать широкий Vector только через опубликованный корень кадра. После
 * отзыва допуска сохранить строку в неизменном векторе и найти обе поздние
 * ссылки в изменённом векторе через проверку текущей кучи. */
bool published_vectors(FVM_Context *context, bool audited)
{
    using namespace fvm_avm2;
    FVM_GCValueBuffer registers;
    if (!registers.references().valid())
    {
        return true;
    }
    if (fvm_gc_mode(context, 100) != FVM_OK || fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) != FVM_OK)
    {
        return false;
    }
    const size_t length = FVM_GC_CAPTURE_ENTRY_LIMIT + 5;
    FVM_Value stable, changing, garbage;
    if (new_vector(context, VectorObjectType, length, false, stable) != FVM_OK ||
        new_vector(context, VectorObjectType, length, false, changing) != FVM_OK ||
        new_vector(context, VectorObjectType, length, false, garbage) != FVM_OK)
    {
        return false;
    }
    FVM_ValueVectorRootScope roots(context, registers.values());
    roots.publish(registers.references());
    registers.push_back(stable);
    registers.push_back(changing);
    VectorValue &unchanged = *vector_value(context, stable);
    VectorValue &writer = *vector_value(context, changing);
    FVM_Value owned, late_text;
    const unsigned short units[] = {'a', 'b', 'c'};
    if (fvm_value_string_utf16(context, units, 3, &owned) != FVM_OK ||
        fvm_value_string_utf16(context, units, 3, &late_text) != FVM_OK)
    {
        return false;
    }
    ++owned.string;
    --owned.string_size;
    unchanged.elements.set(length - 1, owned);
    unchanged.elements.set(1, object(context));
    const FVM_Value late = object(context);
    const FVM_Value marker = object(context);
    late.object->indexed[0] = marker;
    writer.elements.set(1, stable);
    for (size_t i = 0; i < FVM_GC_CAPTURE_ROW_LIMIT * 2; ++i)
    {
        object(context);
    }

    const int token = 0;
    for (size_t i = 0; i < 1000 && (!context->gc_background.graph || !context->gc_background.graph->submitted); ++i)
    {
        if (fvm_gc_background_activation(context, &token) != FVM_OK)
        {
            return false;
        }
    }
    if (!context->gc_background.graph || !context->gc_background.graph->submitted)
    {
        return false;
    }
    if (!audited)
    {
        context->gc_background.frame = 0;
        writer.elements.set(length - 1, late);
        writer.elements.set(length - 2, late_text);
    }
    FVM_GCBackgroundStats stats;
    if (!finish(context, &token, 1, stats) || stats.omitted_rows || stats.versioned_roots == 0 ||
        stats.versioned_edges < 2 || stats.exact != (audited ? 1UL : 0UL) ||
        stats.validation_passes != (audited ? 0UL : 1UL) || (!audited && stats.reused_versions == 0))
    {
        return false;
    }
    const FVM_Value &text = unchanged.elements[length - 1];
    if (text.type != FVM_VALUE_STRING || text.string_size != 2 ||
        context->string_allocations.find(reinterpret_cast<size_t>(owned.string - 1)) == context->string_allocations.end() ||
        std::memcmp(text.string, "bc", 2))
    {
        return false;
    }
    if (audited)
    {
        return true;
    }
    const fvm_detail::vector<FVM_Object *> &heap = context->objects;
    return std::find(heap.begin(), heap.end(), late.object) != heap.end() &&
        std::find(heap.begin(), heap.end(), marker.object) != heap.end() &&
        writer.elements[length - 1].object == late.object &&
        context->string_allocations.find(reinterpret_cast<size_t>(late_text.string)) != context->string_allocations.end();
}

#include "gc_background_properties.inc"

}


/* [GC:] EN: Use both accepted and revoked certificates in separate Contexts.
 * RU: Проверить сохранённый и отозванный допуск в отдельных контекстах. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = string_pages();
    if (!passed)
    {
        std::fputs("background string page regression\n", stderr);
    }
    passed = queue_contention(runtime) && passed;
    if (!passed)
    {
        std::fputs("background queue contention regression\n", stderr);
    }
    FVM_Context *domain_context = 0;
    const bool domain = fvm_context_create(runtime, &domain_context) == FVM_OK && domain_versions(domain_context);
    if (!domain)
    {
        std::fputs("background domain version regression\n", stderr);
    }
    fvm_context_destroy(domain_context);
    passed = passed && domain;
    for (unsigned int audited = 0; audited < 2; ++audited)
    {
        FVM_Context *context = 0;
        const bool ran = fvm_context_create(runtime, &context) == FVM_OK && exercise(context, audited != 0);
        if (!ran)
        {
            std::fprintf(stderr, "background publication regression (audited=%u)\n", audited);
        }
        passed = passed && ran;
        if (context)
        {
            fvm_context_destroy(context);
        }
    }
    for (unsigned int audited = 0; audited < 2; ++audited)
    {
        FVM_Context *context = 0;
        const bool ran = fvm_context_create(runtime, &context) == FVM_OK && published_vectors(context, audited != 0);
        if (!ran)
        {
            std::fprintf(stderr, "published Vector regression (audited=%u)\n", audited);
        }
        passed = passed && ran;
        if (context)
        {
            fvm_context_destroy(context);
        }
    }
    for (unsigned int deferred = 0; deferred < 2; ++deferred)
    {
        FVM_Context *context = 0;
        FVM_Stack *stack = 0;
        const bool properties = fvm_context_create(runtime, &context) == FVM_OK &&
            fvm_stack_create(context, &stack) == FVM_OK && published_properties(context, stack, deferred != 0);
        if (!properties)
        {
            std::fprintf(stderr, "published properties and release remark regression (deferred=%u)\n", deferred);
        }
        fvm_stack_destroy(stack);
        fvm_context_destroy(context);
        passed = passed && properties;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
