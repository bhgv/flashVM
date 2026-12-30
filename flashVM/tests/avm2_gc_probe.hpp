/* Copyright (c) 2026 bhgv
 * [GC:] EN: Observe a background collection in a live ABC execution test.
 * RU: Наблюдать фоновую сборку во время исполнения ABC в тесте.
 */
#ifndef FVM_TEST_AVM2_GC_PROBE_HPP
#define FVM_TEST_AVM2_GC_PROBE_HPP
#include "avm2_fixture.hpp"
#include "flashvm/gc.h"
#include "../ports/channel_sync.h"
#include "../ports/thread_port.h"
#include "../src/gc/background/background.h"
#include <cstdio>

namespace avm2_test
{


/* [GC:] EN: Track an asynchronous GC notification and owner-side trace output.
 * RU: Учитывать асинхронный сигнал GC и вывод trace в потоке владельца. */
struct Probe
{
    FVM_PortSync *sync;             /* Guards awake across owner and collector. */
    bool awake;                     /* The collector finished tracing a snapshot. */
    std::vector<std::string> lines; /* Owned output checked by the owner after execution. */
};


/* [GC:] EN: Wake the test owner from the tracing lane without calling into its VM.
 * RU: Разбудить владельца из потока обхода без обращения к его VM. */
inline void wake(void *state)
{
    Probe &probe = *static_cast<Probe *>(state);
    fvm_port_sync_lock(probe.sync);
    probe.awake = true;
    fvm_port_sync_signal_all(probe.sync);
    fvm_port_sync_unlock(probe.sync);
}


/* [GC:] EN: Wait in the test for the worker's trace notification, with a
 * bounded timeout. RU: Дождаться в тесте сигнала обхода с тайм-аутом. */
inline bool await_trace(Probe &probe)
{
    fvm_port_sync_lock(probe.sync);
    for (unsigned int attempt = 0; !probe.awake && attempt < 30; ++attempt)
    {
        fvm_port_sync_wait_ms(probe.sync, 100);
    }
    const bool ready = probe.awake;
    fvm_port_sync_unlock(probe.sync);
    return ready;
}


/* [GC:] EN: Poll one notified result until the owner commits it. The test
 * retries queue contention and requires a new detached count.
 * RU: Дождаться принятия полученного результата владельцем. Тест повторяет
 * опрос при занятой очереди и требует увеличения числа отсоединённых объектов. */
inline bool await_collection(FVM_Context *context, Probe &probe, const FVM_GCBackgroundStats &before)
{
    if (!await_trace(probe))
    {
        return false;
    }
    for (unsigned int attempt = 0; attempt < 3000; ++attempt)
    {
        if (fvm_gc_background_step(context, 0) != FVM_OK)
        {
            return false;
        }
        FVM_GCBackgroundStats after;
        fvm_gc_background_stats(context, &after);
        if (after.completed != before.completed)
        {
            return !after.pending && after.completed == before.completed + 1 && after.detached > before.detached;
        }
        fvm_port_thread_sleep_us(1000);
    }
    return false;
}


/* [GC:] EN: Add garbage while the tables are live only in AVM2.
 * Wait for the worker's notification without actively running owner-side collection.
 * RU: Создать мусор, когда таблицы удерживаются только в AVM2.
 * Дождаться сигнала сборщика без запуска сборки у владельца. */
inline FVM_Result observe(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *, void *data)
{
    Probe &probe = *static_cast<Probe *>(data);
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    const std::string message(args[0].string, fvm_value_string_size(args));
    if (message == "allocate")
    {
        for (size_t i = 0; i < FVM_GC_CAPTURE_ROW_LIMIT * 2; ++i)
        {
            FVM_Object *garbage;
            const FVM_Result result = fvm_object_create(context, &garbage);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return fvm_gc_mode(context, 100);
    }
    if (message == "await")
    {
        FVM_GCBackgroundStats stats;
        fvm_gc_background_stats(context, &stats);
        if (stats.submitted == 0 || stats.workers != 2)
        {
            unsigned long debt = 0;
            fvm_gc_pending_allocations(context, &debt);
            std::fprintf(stderr, "No worker submission while AVM2 was active (debt %lu, pending %d)\n",
                         debt, stats.pending);
            return FVM_ERROR;
        }
        const bool observed = await_trace(probe);
        /* EN: The notification runs inside the worker queue lock. Wait for
         * publication to leave that lock before resuming the guest polls.
         * RU: Сигнал приходит под мьютексом очереди. Перед возобновлением
         * опросов дождаться выхода потока из секции публикации. */
        if (observed)
        {
            fvm_gc_background_stats(context, &stats);
        }
        return observed ? FVM_OK : FVM_ERROR;
    }
    probe.lines.push_back(message);
    return FVM_OK;
}
}
#endif
