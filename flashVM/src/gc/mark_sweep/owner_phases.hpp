/* Copyright (c) 2026 bhgv
 * [GC:] EN: Attribute the owner time of individual background acceptances.
 * RU: Измерять этапы каждой приёмки фонового результата владельцем.
 */
#ifndef FVM_GC_OWNER_PHASES_HPP
#define FVM_GC_OWNER_PHASES_HPP

#include "../../../ports/monotonic_port.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>


/* [GC:] EN: Optional per-pass timings. Each phase boundary is timed only when
 * FVM_GC_OWNER_TIMING is enabled. The native CPU clock excludes descheduling.
 * RU: Необязательные замеры фаз при FVM_GC_OWNER_TIMING. Часы CPU учитывают
 * лишь время, когда поток выполнялся. */
class FVM_GCOwnerPhases
{
    const bool enabled_; /* Diagnostics requested for this ordinary acceptance. */
    double start_;       /* Monotonic start time, or zero when disabled. */
    double cpu_;         /* Initial per-thread CPU time, or negative when unavailable. */
    double previous_;    /* Most recent sampled wall boundary. */
    double times_[7];    /* String index, validation, finalization, release, remark and both sweeps. */


    /* EN: Return CPU milliseconds for this thread when the port supplies them.
     * RU: Вернуть миллисекунды CPU данного потока, если порт их поддерживает. */
    static double thread_time()
    {
#ifdef CLOCK_THREAD_CPUTIME_ID
        struct timespec value;
        if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &value) == 0)
        {
            return value.tv_sec * 1000.0 + value.tv_nsec / 1000000.0;
        }
#endif
        return -1;
    }

public:

    enum Phase
    {
        StringIndex, /* Adopt the worker prefix and index only late strings. */
        Validate, /* Trace current roots or changed rows. */
        Finalize, /* Invoke user finalizers and check resurrection. */
        Release,  /* Invoke owner-affine resource callbacks. */
        Remark,   /* Recheck effects when a new worker trace cannot be requested. */
        Sweep,    /* Remove weak entries and compact the object table. */
        StringSweep /* Return unmarked strings and compact the string table. */
    };


    /* [GC:] EN: Start a sample when this is a traced background acceptance.
     * RU: Начать замер обычной фоновой приёмки при включённой диагностике. */
    explicit FVM_GCOwnerPhases(bool background)
        : enabled_(background && std::getenv("FVM_GC_OWNER_TIMING") != 0), start_(0), cpu_(-1), previous_(0), times_()
    {
        if (enabled_ && fvm_port_monotonic_ms(&start_))
        {
            cpu_ = thread_time();
            previous_ = start_;
        }
    }


    /* EN: Complete one measured phase. / RU: Завершить замер одной фазы. */
    void done(Phase phase)
    {
        double now;
        if (previous_ && fvm_port_monotonic_ms(&now))
        {
            times_[phase] = now - previous_;
            previous_ = now;
        }
    }


    /* EN: Print one bounded record together with the size of its accepted candidate set.
     * RU: Вывести одну ограниченную запись вместе с размером принятого списка кандидатов. */
    void report(size_t objects, size_t candidates, bool finalized, bool released,
        unsigned long reused, size_t detached_payloads, unsigned queued,
        size_t string_slots = 0, size_t dead_strings = 0) const
    {
        if (!previous_)
        {
            return;
        }
        const double current_cpu = cpu_ >= 0 ? thread_time() : -1;
        const double elapsed_cpu = current_cpu >= 0 ? current_cpu - cpu_ : -1;
        std::fprintf(stderr, "FVM_GC_OWNER ms=%.3f cpu=%.3f string_index=%.3f validate=%.3f finalize=%.3f release=%.3f "
            "remark=%.3f sweep=%.3f string_sweep=%.3f objects=%lu candidates=%lu finalize_remark=%d release_remark=%d "
            "reused=%lu detached_payloads=%lu queued=%u string_slots=%lu dead_strings=%lu\n",
            previous_ - start_, elapsed_cpu, times_[StringIndex], times_[Validate], times_[Finalize], times_[Release],
            times_[Remark], times_[Sweep], times_[StringSweep],
            static_cast<unsigned long>(objects), static_cast<unsigned long>(candidates), finalized, released,
            reused, static_cast<unsigned long>(detached_payloads), queued,
            static_cast<unsigned long>(string_slots), static_cast<unsigned long>(dead_strings));
    }
};

#endif
