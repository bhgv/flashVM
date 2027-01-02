/* Copyright (c) 2026 bhgv
 * [GC:] EN: Check multiple heap owners, late roots, callbacks and cancellation.
 * RU: Проверить разных владельцев, поздние корни, колбэки и отмену заданий.
 */
#include "flashvm/gc.h"
#include "flashvm/gc_roots.h"
#include "flashvm/metamethod.h"
#include "flashvm/table.h"
#include "flashvm/userdata.h"
#include "flashvm/value.h"
#include "../ports/channel_sync.h"
#include "../ports/thread_port.h"
#include "../src/gc/background/interactive.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REQUIRE(check) do { if (!(check)) { fail(#check, __LINE__); } } while (0) /* Report a failed contract. */


/* [GC:] EN: One mutator test. Only owner publication and wake count are shared.
 * RU: Тест одного владельца. Общие поля — публикация потока и счётчик сигналов. */
typedef struct Probe
{
    FVM_Runtime *runtime;   /* Shared test runtime. */
    FVM_Context *context;   /* Heap accessed only by this probe's owner. */
    FVM_PortThread *owner;  /* Published under sync before starting the context. */
    FVM_PortSync *sync;     /* Protects the startup gate and wake observations. */
    FVM_Object *anchor;     /* Global survivor used for late writes. */
    FVM_Object *late;       /* Candidate published during native release. */
    unsigned int wakes;     /* Completed native trace notifications. */
    unsigned int finalized; /* Owner-side finalizer calls. */
    unsigned int released;  /* Owner-side userdata release calls. */
} Probe;


/* [GC:] EN: Report check and line before terminating the fixture.
 * RU: Вывести проверку и строку перед завершением теста. */
static void fail(const char *check, int line)
{
    fprintf(stderr, "background GC at line %d: %s\n", line, check);
    exit(EXIT_FAILURE);
}


/* [GC:] EN: Record completion from the tracing lane without entering the VM.
 * RU: Отметить завершение потока обхода без входа в VM. */
static void wake(void *state)
{
    Probe *probe = state;
    fvm_port_sync_lock(probe->sync);
    REQUIRE(!fvm_port_thread_is_current(probe->owner));
    ++probe->wakes;
    fvm_port_sync_unlock(probe->sync);
}


/* [GC:] EN: Wait for the first copied graph before publishing late roots.
 * RU: Дождаться обхода первой копии перед публикацией поздних корней. */
static void await_trace(Probe *probe)
{
    unsigned int turn, seen = 0;
    for (turn = 0; turn < 3000 && !seen; ++turn)
    {
        fvm_port_sync_lock(probe->sync);
        seen = probe->wakes;
        fvm_port_sync_unlock(probe->sync);
        if (!seen)
        {
            fvm_port_thread_sleep_us(1000);
        }
    }
    REQUIRE(seen == 1);
}


/* [GC:] EN: Allocate one object on context's thread.
 * RU: Выделить один объект в потоке context. */
static FVM_Object *object(FVM_Context *context)
{
    FVM_Object *value;
    REQUIRE(fvm_object_create(context, &value) == FVM_OK);
    return value;
}


/* [GC:] EN: Set a strong owner property or global if parent is null.
 * RU: Установить сильную ссылку либо глобальное значение при нулевом parent. */
static void edge(FVM_Context *context, FVM_Object *parent, const char *name, FVM_Object *child)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = child;
    REQUIRE((parent ? fvm_object_set(context, parent, name, &value) :
        fvm_set_global(context, name, &value)) == FVM_OK);
}


/* [GC:] EN: Retrieve the retained child or global on the owner.
 * RU: Прочитать удержанный объект или глобальную переменную у владельца. */
static FVM_Object *child(FVM_Context *context, FVM_Object *parent, const char *name)
{
    FVM_Value value;
    REQUIRE((parent ? fvm_object_get(context, parent, name, &value) :
        fvm_get_global(context, name, &value)) == FVM_OK && value.type == FVM_VALUE_OBJECT);
    return value.object;
}


/* [GC:] EN: Make a property table wider than one capture turn. Its final
 * edge is published through the checked C API, which retains the target.
 * RU: Создать таблицу свойств шире одной порции. Её последнее ребро
 * публикуется через проверяемый C API и удерживает целевой объект. */
static FVM_Object *make_wide(FVM_Context *context, FVM_Object *parent)
{
    FVM_Object *wide = object(context);
    FVM_Object *target = object(context);
    FVM_Value value;
    unsigned int i;
    char name[32];
    edge(context, parent, "wide", wide);
    fvm_value_number(&value, 1);
    for (i = 0; i < FVM_GC_CAPTURE_ENTRY_LIMIT; ++i)
    {
        sprintf(name, "wide%u", i);
        REQUIRE(fvm_object_set(context, wide, name, &value) == FVM_OK);
    }
    edge(context, wide, "target", target);
    edge(context, target, "wide", wide);
    return wide;
}


/* [GC:] EN: Resurrect args[0] through its owner context's global.
 * RU: Восстановить достижимость args[0] через глобальную переменную context. */
static FVM_Result finalize(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    Probe *probe = state;
    (void)receiver;
    REQUIRE(argc >= 1 && args[0].type == FVM_VALUE_OBJECT && fvm_port_thread_is_current(probe->owner));
    ++probe->finalized;
    edge(context, NULL, "revived", args[0].object);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* [GC:] EN: Publish a late edge during owner-side native resource release.
 * RU: Записать позднюю ссылку при нативном освобождении у владельца. */
static void release(void *state)
{
    Probe *probe = state;
    REQUIRE(fvm_port_thread_is_current(probe->owner));
    ++probe->released;
    edge(probe->context, probe->anchor, "late", probe->late);
}


/* [GC:] EN: Create unreachable cycles that require multiple capture slices.
 * RU: Создать недостижимые циклы для проверки копирования порциями. */
static void fill(FVM_Context *context)
{
    unsigned int i;
    for (i = 0; i < 160; ++i)
    {
        FVM_Object *first = object(context);
        FVM_Object *second = object(context);
        edge(context, first, "next", second);
        edge(context, second, "next", first);
    }
}


/* [GC:] EN: Advance the owner until submitted increases exactly once.
 * RU: Продвинуть владельца до публикации ровно одного нового снимка. */
static void submit(FVM_Context *context, unsigned long previous)
{
    FVM_GCBackgroundStats stats;
    int more = 0, sliced = 0;
    do
    {
        REQUIRE(fvm_gc_background_step(context, &more) == FVM_OK);
        sliced |= more;
    } while (more);
    fvm_gc_background_stats(context, &stats);
    REQUIRE(sliced && stats.pending && stats.submitted == previous + 1 && stats.workers == 2);
}


/* [GC:] EN: Accept the first result through a normal or pressured owner turn.
 * The harness retries when another owner holds the runtime queue metadata.
 * RU: Принять первый результат в обычном проходе или под давлением выделений.
 * Тест повторяет попытку, если метаданные очереди заняты другим владельцем. */
static void accept_first(FVM_Context *context, int pressured, FVM_GCBackgroundStats *stats)
{
    unsigned int turn;
    for (turn = 0; turn < 3000; ++turn)
    {
        REQUIRE((pressured ? fvm_gc_background_interactive(context, NULL) :
            fvm_gc_background_step(context, NULL)) == FVM_OK);
        fvm_gc_background_stats(context, stats);
        if (stats->completed)
        {
            return;
        }
        fvm_port_thread_sleep_us(1000);
    }
}


/* [GC:] EN: Check both retirement phases and mutations after trace completion.
 * RU: Проверить обе фазы освобождения и изменения после завершения обхода. */
static void exercise(Probe *probe)
{
    FVM_Context *context = probe->context;
    FVM_Object *head = object(context), *tail = object(context);
    FVM_Object *pinned = object(context), *new_target = object(context);
    FVM_Object *revived = object(context), *meta = object(context);
    FVM_Object *fresh, *wide;
    FVM_Value value;
    FVM_GCBackgroundStats stats;
    unsigned int turn;
    probe->anchor = object(context);
    probe->late = object(context);
    edge(context, NULL, "anchor", probe->anchor);
    edge(context, head, "next", tail);
    edge(context, tail, "next", head);
    REQUIRE(fvm_value_string(&value, "preserved string") == FVM_OK);
    REQUIRE(fvm_object_set(context, tail, "text", &value) == FVM_OK);
    REQUIRE(fvm_meta_register(context, meta, "__gc", finalize, probe) == FVM_OK);
    REQUIRE(fvm_table_set_metatable(context, revived, meta) == FVM_OK);
    REQUIRE(fvm_userdata_attach(context, object(context), probe, release) == FVM_OK);
    wide = make_wide(context, probe->anchor);
    fill(context);
    submit(context, 0);
    await_trace(probe);
    for (turn = 0; turn < 32; ++turn)
    {
        int followup = 0;
        REQUIRE(fvm_gc_background_slice_allowed(context));
        REQUIRE(fvm_gc_background_interactive(context, NULL) == FVM_OK);
        REQUIRE(fvm_gc_background_interactive(context, &followup) == FVM_OK && followup);
    }
    fvm_gc_background_stats(context, &stats);
    REQUIRE(!stats.completed && stats.pending && !probe->finalized && !probe->released);
    edge(context, probe->anchor, "late_head", head);
    REQUIRE(fvm_gc_pin(context, pinned) == FVM_OK);
    fresh = object(context);
    edge(context, fresh, "new_target", new_target);
    accept_first(context, 0, &stats);
    REQUIRE(stats.completed == 1 && !stats.pending);
    REQUIRE(stats.detached == 321);
    REQUIRE(stats.omitted_rows == 0 && stats.versioned_edges != 0);
    REQUIRE(probe->finalized == 1 && probe->released == 1);
    REQUIRE(child(context, NULL, "revived") == revived);
    REQUIRE(child(context, probe->anchor, "late") == probe->late);
    REQUIRE(child(context, probe->anchor, "late_head") == head);
    REQUIRE(child(context, head, "next") == tail && child(context, tail, "next") == head);
    REQUIRE(child(context, fresh, "new_target") == new_target);
    REQUIRE(child(context, child(context, wide, "target"), "wide") == wide);
    REQUIRE(fvm_object_get(context, tail, "text", &value) == FVM_OK &&
        value.type == FVM_VALUE_STRING && strcmp(value.string, "preserved string") == 0);
    REQUIRE(fvm_gc_unpin(context, pinned) == FVM_OK);
    for (turn = 0; turn < 3000 && stats.released < stats.detached; ++turn)
    {
        fvm_port_thread_sleep_us(1000);
        REQUIRE(fvm_gc_background_interactive(context, NULL) == FVM_OK);
        fvm_gc_background_stats(context, &stats);
    }
    REQUIRE(stats.released >= stats.detached);
}


/* [GC:] EN: Accept a graph with every object live, including a strings-only sweep.
 * RU: Принять граф, где все объекты живы, в том числе при очистке только строк. */
static void no_object_candidates(FVM_Runtime *runtime, int string_mode)
{
    FVM_Context *context;
    FVM_Object *previous = NULL, *last = NULL;
    FVM_Value text, prefix, tail, terminator;
    FVM_GCRootScope *roots;
    unsigned short payload[3] = {'A', 0, 'B'};
    FVM_GCBackgroundStats stats;
    FVM_GCStringStats strings;
    unsigned int i;
    REQUIRE(fvm_context_create(runtime, &context) == FVM_OK);
    REQUIRE(fvm_gc_mode(context, 100) == FVM_OK);
    REQUIRE(fvm_gc_string_mode(context, string_mode) == FVM_OK);
    REQUIRE(fvm_value_string(&text, "live string") == FVM_OK);
    for (i = 0; i < 320; ++i)
    {
        last = object(context);
        edge(context, previous, "next", last);
        REQUIRE(fvm_object_set(context, last, "text", &text) == FVM_OK);
        previous = last;
    }
    REQUIRE(fvm_value_string(&text, "overwrite this string") == FVM_OK);
    REQUIRE(fvm_object_set(context, last, "text", &text) == FVM_OK);
    REQUIRE(fvm_value_string(&text, "live string") == FVM_OK);
    REQUIRE(fvm_object_set(context, last, "text", &text) == FVM_OK);
    /* [GC:] EN: Keep interior views across the worker/owner split. Leave an
     * unrelated allocation unmarked on each side.
     * RU: Сохранить срезы по обе стороны разделения между потоками.
     * С каждой стороны оставить также недостижимый буфер. */
    REQUIRE(fvm_gc_roots_begin(context, &roots) == FVM_OK);
    REQUIRE(fvm_value_string_utf16(context, payload, 3, &text) == FVM_OK);
    REQUIRE(fvm_value_string_bytes(&prefix, text.string + 1, 2) == FVM_OK);
    REQUIRE(fvm_gc_roots_add(roots, &prefix) == FVM_OK);
    submit(context, 0);
    REQUIRE(fvm_value_string_utf16(context, payload, 3, &text) == FVM_OK);
    REQUIRE(fvm_value_string_utf16(context, payload, 3, &text) == FVM_OK);
    REQUIRE(fvm_value_string_bytes(&tail, text.string + 2, 1) == FVM_OK);
    REQUIRE(fvm_gc_roots_add(roots, &tail) == FVM_OK);
    REQUIRE(fvm_value_string_utf16(context, payload, 3, &text) == FVM_OK);
    REQUIRE(fvm_value_string_bytes(&terminator, text.string + 3, 0) == FVM_OK);
    REQUIRE(fvm_gc_roots_add(roots, &terminator) == FVM_OK);
    for (i = 0; i < 3000; ++i)
    {
        REQUIRE(fvm_gc_background_step(context, NULL) == FVM_OK);
        fvm_gc_background_stats(context, &stats);
        if (!stats.pending)
        {
            break;
        }
        fvm_port_thread_sleep_us(1000);
    }
    REQUIRE(stats.completed == 1 && stats.detached == 0);
    REQUIRE(fvm_object_get(context, last, "text", &text) == FVM_OK && strcmp(text.string, "live string") == 0);
    REQUIRE(fvm_gc_string_stats(context, &strings) == FVM_OK);
    if (string_mode == FVM_GC_STRINGS_TRACED)
    {
        REQUIRE(strings.buffers == 323);
    }
    REQUIRE(prefix.string[0] == 0 && prefix.string[1] == 'B' && tail.string[0] == 'B');
    REQUIRE(terminator.string[0] == 0);
    fvm_gc_roots_end(roots);
    fvm_context_destroy(context);
}


/* [GC:] EN: Suspend, force a precise pass, and leave work to cancel at teardown.
 * RU: Приостановить фон, выполнить точный проход и оставить задание для отмены. */
static void cancel_jobs(FVM_Context *context)
{
    FVM_GCBackgroundStats stats;
    unsigned long freed;
    fill(context);
    submit(context, 1);
    REQUIRE(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    REQUIRE(fvm_gc_background_step(context, NULL) == FVM_OK);
    fvm_gc_background_stats(context, &stats);
    REQUIRE(!stats.pending && stats.completed == 1);
    REQUIRE(fvm_gc_mode(context, 100) == FVM_OK);
    submit(context, 2);
    REQUIRE(fvm_gc_collect(context, &freed) == FVM_OK && freed >= 320);
    fvm_gc_background_stats(context, &stats);
    REQUIRE(!stats.pending && stats.completed == 1);
    fill(context);
    submit(context, 3);
}


/* [GC:] EN: Keep the hosted owner busy after submission. New allocations
 * force progress even without an idle turn. The next cycle must collect the
 * tail retained during the first pass. The caller owns probe and its heap.
 * RU: После отправки снимка не давать владельцу свободного прохода.
 * Новые выделения должны продвинуть сборку. Следующий цикл освобождает
 * сохранённый хвост. Вызывающий владеет probe и кучей. */
static void pressure(Probe *probe)
{
    FVM_Context *context = probe->context;
    FVM_GCBackgroundStats stats;
    unsigned int turn;
    fill(context);
    submit(context, 0);
    await_trace(probe);
    fill(context);
    fill(context);
    fill(context);
    REQUIRE(!fvm_gc_background_slice_allowed(context));
    {
        const double capture = fvm_gc_background_capture_ms(context);
        const double commit = fvm_gc_background_accept_ms(context);
        const int previous = fvm_gc_background_set_input(context, 1);
        for (turn = 0; turn < 64; ++turn)
        {
            REQUIRE(fvm_gc_background_slice_allowed(context));
            REQUIRE(fvm_gc_background_activation(context, &turn) == FVM_OK);
            REQUIRE(fvm_gc_background_interactive(context, NULL) == FVM_OK);
        }
        REQUIRE(fvm_gc_background_capture_ms(context) == capture);
        REQUIRE(fvm_gc_background_accept_ms(context) == commit);
        REQUIRE(fvm_gc_background_set_input(context, previous));
    }
    accept_first(context, 1, &stats);
    REQUIRE(stats.completed == 1 && stats.detached == 320 && !stats.pending);
    for (turn = 0; turn < 3000 && stats.completed == 1; ++turn)
    {
        REQUIRE(fvm_gc_background_step(context, NULL) == FVM_OK);
        fvm_gc_background_stats(context, &stats);
        if (stats.completed == 1)
        {
            fvm_port_thread_sleep_us(1000);
        }
    }
    REQUIRE(stats.completed == 2 && stats.detached == 1280);
}


/* [GC:] EN: Run one heap on its own OS thread and retire it before returning.
 * RU: Обслужить одну кучу в её потоке ОС и завершить перед выходом. */
static void run_owner(void *state)
{
    Probe *probe = state;
    fvm_port_sync_lock(probe->sync);
    while (!probe->owner)
    {
        fvm_port_sync_wait(probe->sync);
    }
    fvm_port_sync_unlock(probe->sync);
    REQUIRE(fvm_context_create(probe->runtime, &probe->context) == FVM_OK);
    REQUIRE(fvm_gc_mode(probe->context, 100) == FVM_OK);
    REQUIRE(fvm_gc_string_mode(probe->context, FVM_GC_STRINGS_TRACED) == FVM_OK);
    fvm_gc_background_notify(probe->context, wake, probe);
    exercise(probe);
    cancel_jobs(probe->context);
    fvm_context_destroy(probe->context);
    probe->wakes = 0;
    REQUIRE(fvm_context_create(probe->runtime, &probe->context) == FVM_OK);
    REQUIRE(fvm_gc_mode(probe->context, 100) == FVM_OK);
    fvm_gc_background_notify(probe->context, wake, probe);
    pressure(probe);
    fvm_context_destroy(probe->context);
}


/* [GC:] EN: Retain a large heap across minor allocation bursts, then collect
 * amortized debt. Destroying the context cancels the draft.
 * RU: Сохранить большую живую кучу при малых выделениях, затем начать сборку
 * накопленного долга. Уничтожение контекста отменяет черновик. */
static void check_large_heap(FVM_Runtime *runtime)
{
    FVM_Context *context = NULL;
    FVM_GCBackgroundStats stats;
    FVM_Object *object;
    unsigned long threshold;
    unsigned int at;
    REQUIRE(fvm_context_create(runtime, &context) == FVM_OK && fvm_gc_mode(context, 100) == FVM_OK);
    for (at = 0; at < 512; ++at)
    {
        REQUIRE(fvm_object_create(context, &object) == FVM_OK && fvm_gc_pin(context, object) == FVM_OK);
    }
    REQUIRE(fvm_gc_collect(context, NULL) == FVM_OK && fvm_gc_threshold(context, &threshold) == FVM_OK);
    for (at = 0; at < threshold; ++at)
    {
        REQUIRE(fvm_object_create(context, &object) == FVM_OK);
    }
    REQUIRE(fvm_gc_background_step(context, NULL) == FVM_OK);
    fvm_gc_background_stats(context, &stats);
    REQUIRE(!stats.pending && !stats.submitted);
    for (at = 0; at < 512; ++at)
    {
        REQUIRE(fvm_object_create(context, &object) == FVM_OK);
    }
    REQUIRE(fvm_gc_background_step(context, NULL) == FVM_OK);
    fvm_gc_background_stats(context, &stats);
    REQUIRE(stats.pending);
    fvm_context_destroy(context);
}


/* [GC:] EN: Run two independent owners against one runtime's native workers.
 * RU: Запустить двух независимых владельцев с общими нативными потоками runtime. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime;
    Probe probes[2];
    unsigned int i;
    REQUIRE(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    check_large_heap(runtime);
    memset(probes, 0, sizeof(probes));
    for (i = 0; i < 2; ++i)
    {
        FVM_PortThread *owner;
        probes[i].runtime = runtime;
        probes[i].sync = fvm_port_sync_create();
        REQUIRE(probes[i].sync);
        owner = fvm_port_thread_start(run_owner, &probes[i]);
        REQUIRE(owner);
        fvm_port_sync_lock(probes[i].sync);
        probes[i].owner = owner;
        fvm_port_sync_signal_all(probes[i].sync);
        fvm_port_sync_unlock(probes[i].sync);
    }
    for (i = 0; i < 2; ++i)
    {
        fvm_port_thread_join(probes[i].owner);
        fvm_port_sync_destroy(probes[i].sync);
    }
    no_object_candidates(runtime, FVM_GC_STRINGS_ARENA);
    no_object_candidates(runtime, FVM_GC_STRINGS_TRACED);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
