/* Copyright (c) 2027 bhgv
 * [GC:] EN: Observe physical manual GC frees from a native heap owner.
 * RU: Проверить физическое освобождение при ручном GC из нативного владельца.
 */
#include "../src/core/runtime.hpp"
#include "../src/gc/common/edges.hpp"
#include "../src/gc/background/accept.hpp"
#include "../src/gc/background/capture.hpp"
#include "../src/gc/background/workers.hpp"
#include "../src/gc/common/weak_object.hpp"
#include "../ports/thread_port.h"
#include "../ports/channel_sync.h"
#include "flashvm/gc.h"
#include "flashvm/gc_roots.h"
#include "flashvm/table.h"
#include "flashvm/metamethod.h"
#include "flashvm/userdata.h"
#include <new>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(condition) do { if (!(condition)) { std::fprintf(stderr, "Explicit GC line %d: %s\n", __LINE__, #condition); std::exit(EXIT_FAILURE); } } while (0)

static FVM_PortThread *owner;   /* Native thread owning the test context. */
static void *object_watch;      /* Object shell until observed delete. */
static const void *string_watch; /* Buffer until observed delete[]. */
static unsigned object_freed;   /* Watched shell frees. */
static unsigned string_freed;   /* Watched buffer frees. */
static unsigned callbacks;      /* Arbitrary userdata callbacks. */
static FVM_PortSync *graph_sync; /* Protect the metadata watch across both lanes. */
static void *graph_watch;        /* One unaccepted or metadata-only snapshot. */

/* [GC:] EN: Replace normal allocation for observation, without allocating from
 * the delete hook. Receipt synchronization makes the final counter reads safe.
 * RU: Наблюдать обычное освобождение без выделений в delete. Сигнал завершения
 * синхронизирует чтение итоговых счётчиков. */
void *operator new(std::size_t size) throw(std::bad_alloc)
{
    void *p = std::malloc(size ? size : 1);
    if (!p)
    {
        throw std::bad_alloc();
    }
    return p;
}



/* EN: Observe a watched shell before freeing p. / RU: Проверить оболочку перед освобождением p. */
void operator delete(void *p) throw()
{
    if (p && p == object_watch)
    {
        CHECK(!fvm_port_thread_is_current(owner));
        object_watch = 0;
        ++object_freed;
    }
    if (p && graph_sync)
    {
        fvm_port_sync_lock(graph_sync);
        if (p == graph_watch)
        {
            CHECK(!fvm_port_thread_is_current(owner));
            graph_watch = 0;
        }
        fvm_port_sync_unlock(graph_sync);
    }
    std::free(p);
}



/* EN: Use the same allocation path for size bytes. / RU: Выделить size байт тем же способом. */
void *operator new[](std::size_t size) throw(std::bad_alloc)
{
    return ::operator new(size);
}



/* EN: Observe a watched string before releasing p. / RU: Проверить строку перед освобождением p. */
void operator delete[](void *p) throw()
{
    if (p && p == string_watch)
    {
        CHECK(!fvm_port_thread_is_current(owner));
        string_watch = 0;
        ++string_freed;
    }
    ::operator delete(p);
}

/* [GC:] EN: Userdata is not an audited leaf; it must still run on the owner.
 * RU: Произвольный userdata не является проверенным листом, нужен владелец. */
static void release_on_owner(void *data)
{
    CHECK(data && fvm_port_thread_is_current(owner));
    ++callbacks;
}

/* [GC:] EN: An explicit complete trace includes a deliberately unversioned
 * wide row, a sparse heap prefix, a cycle and a retained interior string view.
 * RU: Полный ручной обход включает широкую неверсионированную запись,
 * разреженный префикс кучи, цикл и внутреннее представление строки. */
static void exact_trace(FVM_Context *context)
{
    FVM_Object *wide = 0, *child = 0, *a = 0, *b = 0;
    CHECK(fvm_object_create(context, &wide) == FVM_OK);
    CHECK(fvm_object_create(context, &child) == FVM_OK);
    CHECK(fvm_object_create(context, &a) == FVM_OK);
    CHECK(fvm_object_create(context, &b) == FVM_OK);
    CHECK(fvm_gc_pin(context, wide) == FVM_OK);
    for (size_t i = 0; i <= FVM_GC_CAPTURE_ENTRY_LIMIT; ++i)
    {
        wide->implemented_interfaces.push_back(child);
    }
    CHECK(fvm_gc_edge_entries(wide, true) > FVM_GC_CAPTURE_ENTRY_LIMIT);
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = a;
    CHECK(fvm_object_set(context, b, "link", &value) == FVM_OK);
    value.object = b;
    CHECK(fvm_object_set(context, a, "link", &value) == FVM_OK);
    const unsigned short units[] = {'x', 'y', 'z'};
    CHECK(fvm_value_string_utf16(context, units, 3, &value) == FVM_OK);
    const char *retained = value.string;
    FVM_GCRootScope *roots = 0;
    CHECK(fvm_gc_roots_begin(context, &roots) == FVM_OK);
    FVM_Value interior;
    CHECK(fvm_value_string_bytes(&interior, retained + 1, 2) == FVM_OK);
    CHECK(fvm_gc_roots_add(roots, &interior) == FVM_OK);
    fvm_value_number(&value, 42);
    CHECK(fvm_object_set(context, child, "marker", &value) == FVM_OK);
    CHECK(fvm_value_string_utf16(context, units, 3, &value) == FVM_OK);
    string_watch = value.string;
    object_watch = a;
    FVM_GCBackgroundStats before, after;
    fvm_gc_background_stats(context, &before);
    unsigned long freed = 0;
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && freed == 2);
    fvm_gc_background_stats(context, &after);
    CHECK(after.manual_traces == before.manual_traces + 1);
    CHECK(after.manual_exact == before.manual_exact + 1);
    CHECK(after.omitted_rows == before.omitted_rows);
    CHECK(after.validation_passes == before.validation_passes);
    CHECK(object_freed == 3 && string_freed == 2);
    CHECK(fvm_object_get(context, child, "marker", &value) == FVM_OK && value.number == 42);
    CHECK(interior.string == retained + 1 && !std::memcmp(interior.string, "yz", 2));
    fvm_gc_roots_end(roots);
    CHECK(fvm_gc_unpin(context, wide) == FVM_OK);
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && freed == 2);
    fvm_gc_background_stats(context, &after);
    CHECK(after.manual_exact == before.manual_exact + 2);
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && !freed);
}


/* [GC:] EN: References used by the owner-affine test finalizer.
 * RU: Ссылки тестового финализатора владельца. */
struct RemarkFixture
{
    FVM_Object *old;   /* Initially pinned, dropped by finalizer. */
    FVM_Object *child; /* Initially dead, rescued by a newborn. */
    unsigned calls;   /* Owner-side callback executions. */
};


/* [GC:] EN: Restore the candidate, drop an old root, and allocate an unrooted
 * object pointing at another candidate. The newborn survives this collection.
 * RU: Восстановить кандидата, снять старое удержание и создать объект без
 * корня со ссылкой на другого кандидата. Новый объект переживает проход. */
static FVM_Result remark_finalizer(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *raw)
{
    CHECK(fvm_port_thread_is_current(owner) && argc && args[0].type == FVM_VALUE_OBJECT);
    RemarkFixture &fixture = *static_cast<RemarkFixture *>(raw);
    ++fixture.calls;
    CHECK(fvm_set_global(context, "manual_resurrected", args) == FVM_OK);
    CHECK(fvm_gc_unpin(context, fixture.old) == FVM_OK);
    FVM_Object *newborn = 0;
    CHECK(fvm_object_create(context, &newborn) == FVM_OK);
    FVM_Value v;
    fvm_value_undefined(&v);
    v.type = FVM_VALUE_OBJECT;
    v.object = fixture.child;
    CHECK(fvm_object_set(context, newborn, "child", &v) == FVM_OK);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* [GC:] EN: Full manual marking must preserve the historic newborn and
 * resurrection contract, even though trace and remark are worker jobs.
 * RU: Ручной обход сохраняет контракт новых и воскрешённых объектов,
 * хотя маркировка и перемаркировка выполнены в потоке GC. */
static void finalizer_remark(FVM_Context *context)
{
    RemarkFixture fixture = {0, 0, 0};
    FVM_Object *subject = 0, *meta = 0;
    CHECK(fvm_object_create(context, &fixture.old) == FVM_OK);
    CHECK(fvm_object_create(context, &fixture.child) == FVM_OK);
    CHECK(fvm_object_create(context, &subject) == FVM_OK);
    CHECK(fvm_object_create(context, &meta) == FVM_OK);
    CHECK(fvm_gc_pin(context, fixture.old) == FVM_OK);
    CHECK(fvm_meta_register(context, meta, "__gc", remark_finalizer, &fixture) == FVM_OK);
    CHECK(fvm_table_set_metatable(context, subject, meta) == FVM_OK);
    FVM_GCBackgroundStats before, after;
    fvm_gc_background_stats(context, &before);
    object_watch = fixture.old;
    unsigned long freed = 0;
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && freed == 1 && fixture.calls == 1);
    fvm_gc_background_stats(context, &after);
    CHECK(after.manual_traces == before.manual_traces + 2 && after.manual_exact == before.manual_exact);
    CHECK(!object_watch);
    FVM_Value v;
    CHECK(fvm_get_global(context, "manual_resurrected", &v) == FVM_OK && v.object == subject);
    fvm_value_undefined(&v);
    CHECK(fvm_set_global(context, "manual_resurrected", &v) == FVM_OK);
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && freed == 4 && fixture.calls == 1);
}


/* [GC:] EN: A live weak observer prevents direct table replacement, but
 * does not force a live graph walk. Dead targets are cleared before retirement.
 * RU: Слабый наблюдатель запрещает прямую замену таблиц, но не требует
 * обхода живого графа. Мёртвые цели очищаются до освобождения. */
static void weak_marks(FVM_Context *context)
{
    FVM_Object *first = 0, *second = 0;
    CHECK(fvm_object_create(context, &first) == FVM_OK);
    CHECK(fvm_object_create(context, &second) == FVM_OK);
    CHECK(fvm_gc_pin(context, second) == FVM_OK);
    FVM_WeakObjectRef dead(*first, 0, 0, 0), live(*second, 0, 0, 0);
    FVM_GCBackgroundStats before, after;
    fvm_gc_background_stats(context, &before);
    unsigned long freed = 0;
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && freed == 1);
    CHECK(!dead.get() && live.get() == second);
    CHECK(fvm_gc_unpin(context, second) == FVM_OK);
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && freed == 1 && !live.get());
    fvm_gc_background_stats(context, &after);
    CHECK(after.manual_traces == before.manual_traces + 2 && after.manual_exact == before.manual_exact);
}


/* [GC:] EN: Observe a graph allocation from before ownership handoff.
 * RU: Наблюдать выделение graph до передачи владения потоку. */
static void watch_graph(FVM_GCGraph *graph)
{
    fvm_port_sync_lock(graph_sync);
    CHECK(!graph_watch);
    graph_watch = graph;
    fvm_port_sync_unlock(graph_sync);
}


/* [GC:] EN: Verify that the watched graph has been destroyed on a worker.
 * The caller has already synchronized with the appropriate queue.
 * RU: Проверить удаление снимка в потоке GC после синхронизации с очередью. */
static void check_graph()
{
    fvm_port_sync_lock(graph_sync);
    CHECK(!graph_watch);
    fvm_port_sync_unlock(graph_sync);
}


/* [GC:] EN: Wait through an empty explicit trace behind prior discard jobs.
 * RU: Дождаться пустого ручного обхода после предыдущих отменённых заданий. */
static void trace_barrier(FVM_GCWorkers *workers)
{
    FVM_GCGraph *fence = new FVM_GCGraph(0, 0, 0, 0, false);
    fence->full = true;
    fvm_gc_workers_trace_wait(workers, fence);
    CHECK(fence->result == FVM_OK);
    delete fence;
    check_graph();
}


/* [GC:] EN: Cancel a draft and a completed snapshot, reject a failed result,
 * then accept an exact all-live result without owner-side graph destruction.
 * Use empty graphs to isolate metadata from actual object retirement.
 * RU: Отменить черновик и готовый снимок, отклонить ошибку обхода,
 * затем принять точный результат без мусора. Пустые графы изолируют
 * освобождение метаданных от удаления настоящих объектов. */
static void graph_cleanup(FVM_Context *context)
{
    FVM_GCBackground &background = context->gc_background;
    FVM_GCWorkers *workers = background.workers;
    CHECK(workers && !background.graph && !background.retirement);

    FVM_GCGraph *draft = new FVM_GCGraph(0, 0, 0, 0, false);
    watch_graph(draft);
    background.graph = draft;
    fvm_gc_background_cancel(context);
    CHECK(!background.graph);
    trace_barrier(workers);

    /* [GC:] A canceled replacement is only a draft: its object and string
     * handles still belong to the context, even when the worker marked them
     * dead. / Отменённая замена не владеет объектами и строками кучи. */
    FVM_Object *candidate = 0;
    CHECK(fvm_object_create(context, &candidate) == FVM_OK);
    FVM_Value marker;
    fvm_value_number(&marker, 3188);
    CHECK(fvm_object_set(context, candidate, "marker", &marker) == FVM_OK);
    FVM_GCGraph *complete = fvm_gc_trace_manual(context, true, context->objects.size(), false);
    CHECK(complete->result == FVM_OK && complete->exact && complete->retirement);
    CHECK(complete->retirement->objects.size() == 1 && complete->retirement->objects[0] == candidate);
    watch_graph(complete);
    fvm_gc_workers_cancel(workers, complete);
    trace_barrier(workers);
    CHECK(fvm_object_get(context, candidate, "marker", &marker) == FVM_OK && marker.number == 3188);
    unsigned long freed = 0;
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && freed == 1);

    FVM_GCGraph *failed = new FVM_GCGraph(0, 0, 0, 0, false);
    failed->full = true;
    fvm_gc_workers_trace_wait(workers, failed);
    /* Inject the published failure after receipt, before owner acceptance. */
    failed->result = FVM_OUT_OF_MEMORY;
    watch_graph(failed);
    CHECK(fvm_gc_commit_snapshot(context, failed, false) == FVM_OUT_OF_MEMORY);
    CHECK(background.retry_requested);
    trace_barrier(workers);
    background.retry_requested = false;

    FVM_GCGraph *all_live = new FVM_GCGraph(0, 0, 0, 0, true);
    bool submitted = false;
    for (unsigned attempt = 0; attempt < 1000 && !submitted; ++attempt)
    {
        submitted = fvm_gc_workers_submit(workers, all_live);
        if (!submitted)
        {
            fvm_port_thread_sleep_us(1000);
        }
    }
    CHECK(submitted);
    int ready = 0;
    for (unsigned attempt = 0; attempt < 1000 && ready != 1; ++attempt)
    {
        ready = fvm_gc_workers_ready(workers, all_live);
        if (ready != 1)
        {
            fvm_port_thread_sleep_us(1000);
        }
    }
    CHECK(ready == 1 && all_live->result == FVM_OK && all_live->exact);
    CHECK(all_live->retirement && !all_live->retirement->replacement);
    watch_graph(all_live);
    CHECK(fvm_gc_commit_snapshot(context, all_live, true) == FVM_OK);
    FVM_GCRetirement *prior = background.retirement;
    background.retirement = 0;
    fvm_gc_workers_retire_wait(workers, prior, new FVM_GCRetirement);
    check_graph();
}


/* [GC:] EN: Exercise manual full collection while automatic GC is suspended.
 * RU: Проверить полную ручную сборку при приостановленном автоматическом GC. */
static void collect(void *start)
{
    FVM_PortSync *sync = static_cast<FVM_PortSync *>(start);
    fvm_port_sync_lock(sync);
    fvm_port_sync_unlock(sync);
    CHECK(fvm_port_thread_is_current(owner));
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Config config;
    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    CHECK(fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK);

    unsigned long baseline = 0;
    CHECK(fvm_gc_object_count(context, &baseline) == FVM_OK);
    FVM_Object *dead = 0, *live = 0, *userdata = 0;
    CHECK(fvm_object_create(context, &dead) == FVM_OK);
    CHECK(fvm_object_create(context, &live) == FVM_OK);
    CHECK(fvm_object_create(context, &userdata) == FVM_OK);
    CHECK(fvm_gc_pin(context, live) == FVM_OK);
    CHECK(fvm_userdata_attach(context, userdata, &callbacks, release_on_owner) == FVM_OK);
    void *payload = std::malloc(4096);
    CHECK(payload);
    CHECK(fvm_userdata_attach(context, dead, payload, std::free) == FVM_OK);
    const unsigned short units[] = {'a', 0, 'b'};
    FVM_Value text;
    CHECK(fvm_value_string_utf16(context, units, 3, &text) == FVM_OK);
    string_watch = text.string;
    object_watch = dead;

    FVM_GCBackgroundStats before, after;
    fvm_gc_background_stats(context, &before);
    CHECK(!before.workers && !before.detached && !before.released);
    unsigned long freed = 0;
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && freed == 2);
    fvm_gc_background_stats(context, &after);
    CHECK(after.workers == 2 && after.detached == 2 && after.released == 2);
    CHECK(!after.submitted && !after.completed && !after.pending);
    CHECK(after.manual_traces == 2 && !after.manual_exact);
    CHECK(object_freed == 1 && string_freed == 1 && callbacks == 1);
    CHECK(!object_watch && !string_watch);
    FVM_GCStringStats strings;
    CHECK(fvm_gc_string_stats(context, &strings) == FVM_OK && !strings.buffers);
    unsigned long count = 0;
    CHECK(fvm_gc_object_count(context, &count) == FVM_OK && count == baseline + 1);
    CHECK(fvm_gc_collect(context, &freed) == FVM_OK && !freed);
    CHECK(fvm_gc_unpin(context, live) == FVM_OK);
    object_watch = live;
    CHECK(fvm_gc_mode(context, FVM_GC_FULL) == FVM_OK);
    fvm_gc_background_stats(context, &after);
    CHECK(object_freed == 2 && after.detached == 3 && after.released == 3);
    int mode = 0;
    CHECK(fvm_gc_state(context, &mode) == FVM_OK && mode == FVM_GC_SUSPENDED);
    exact_trace(context);
    finalizer_remark(context);
    weak_marks(context);
    graph_cleanup(context);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}



/* EN: Start and join the native owner under a startup handshake.
 * RU: Запустить нативного владельца с барьером старта, дождаться его. */
int main()
{
    FVM_PortSync *sync = fvm_port_sync_create();
    CHECK(sync);
    graph_sync = fvm_port_sync_create();
    CHECK(graph_sync);
    fvm_port_sync_lock(sync);
    owner = fvm_port_thread_start(collect, sync);
    CHECK(owner);
    fvm_port_sync_unlock(sync);
    fvm_port_thread_join(owner);
    FVM_PortSync *watch_sync = graph_sync;
    graph_sync = 0;
    fvm_port_sync_destroy(watch_sync);
    fvm_port_sync_destroy(sync);
    return 0;
}
