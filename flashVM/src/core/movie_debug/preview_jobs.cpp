/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep joinable guest thread handles off the display owner.
 * RU: Хранить дескрипторы потоков гостей вне потока отображения.
 */
#include "preview_jobs.hpp"
#include "../runtime.hpp"
#include "../../../ports/channel_sync.h"
#include <new>

struct FVM_PreviewJob;


/* EN: Runtime-owned queue of finished guests. Only its reaper joins them.
 * RU: Очередь завершённых гостей среды. Присоединяет их только поток очистки. */
struct FVM_PreviewJobs
{
    FVM_PortSync *sync;        /* Protects the completed list, count and shutdown flag. */
    FVM_PortThread *reaper;    /* Joined when the parent runtime is destroyed. */
    FVM_PreviewJob *finished;  /* Owns records whose guest is returning. */
    size_t count;              /* Started records, including completed but unjoined threads. */
    bool closing;              /* Runtime shutdown has begun. */
};


/* EN: One native entry, transferred to the reaper after run returns.
 * RU: Один запуск, передаваемый потоку очистки после возврата run. */
struct FVM_PreviewJob
{
    FVM_PreviewJobs *jobs;    /* Parent queue outlives this entry. */
    FVM_PreviewJob *next;     /* Next completed entry. */
    FVM_PortThread *thread;   /* Joined by the reaper. */
    FVM_PortThreadFn run;     /* Guest entry point. */
    void *data;              /* Native guest state owned by the entry point. */
};


/* EN: Execute a borrowed job, then hand the job to its runtime's reaper.
 * RU: Исполнить заимствованный job, затем передать его потоку очистки среды. */
static void run_job(void *data)
{
    FVM_PreviewJob *job = static_cast<FVM_PreviewJob *>(data);
    job->run(job->data);
    FVM_PreviewJobs &jobs = *job->jobs;
    fvm_port_sync_lock(jobs.sync);
    job->next = jobs.finished;
    jobs.finished = job;
    fvm_port_sync_signal_all(jobs.sync);
    fvm_port_sync_unlock(jobs.sync);
}


/* EN: Sleep until a guest can be joined or the closed group is empty.
 * RU: Ожидать гостя для присоединения либо опустевшую закрытую группу. */
static void reap(void *data)
{
    FVM_PreviewJobs &jobs = *static_cast<FVM_PreviewJobs *>(data);
    fvm_port_sync_lock(jobs.sync);
    for (;;)
    {
        while (!jobs.finished && (!jobs.closing || jobs.count))
        {
            fvm_port_sync_wait(jobs.sync);
        }
        FVM_PreviewJob *job = jobs.finished;
        if (!job)
        {
            break;
        }
        jobs.finished = job->next;
        fvm_port_sync_unlock(jobs.sync);
        fvm_port_thread_join(job->thread);
        delete job;
        fvm_port_sync_lock(jobs.sync);
        --jobs.count;
    }
    fvm_port_sync_unlock(jobs.sync);
}


/* EN: Obtain the runtime queue, starting its reaper only on first use.
 * RU: Получить очередь среды, запустив поток очистки при первом обращении. */
static FVM_PreviewJobs *queue(FVM_Runtime &runtime)
{
    fvm_port_registry_lock();
    FVM_PreviewJobs *jobs = runtime.preview_jobs;
    if (!jobs)
    {
        jobs = new (std::nothrow) FVM_PreviewJobs();
        if (jobs)
        {
            jobs->sync = fvm_port_sync_create();
            jobs->reaper = jobs->sync ? fvm_port_thread_start(reap, jobs) : 0;
            if (!jobs->reaper)
            {
                if (jobs->sync)
                {
                    fvm_port_sync_destroy(jobs->sync);
                }
                delete jobs;
                jobs = 0;
            }
            runtime.preview_jobs = jobs;
        }
    }
    fvm_port_registry_unlock();
    return jobs;
}


/* EN/RU: See preview_jobs.hpp. / См. preview_jobs.hpp. */
bool fvm_preview_start(FVM_Runtime &runtime, FVM_PortThreadFn run, void *data)
{
    FVM_PreviewJobs *jobs = queue(runtime);
    if (!jobs)
    {
        return false;
    }
    FVM_PreviewJob *job = new (std::nothrow) FVM_PreviewJob();
    if (!job)
    {
        return false;
    }
    job->jobs = jobs;
    job->run = run;
    job->data = data;
    fvm_port_sync_lock(jobs->sync);
    job->thread = jobs->closing ? 0 : fvm_port_thread_start(run_job, job);
    const bool started = job->thread != 0;
    if (started)
    {
        ++jobs->count;
    }
    fvm_port_sync_unlock(jobs->sync);
    if (!started)
    {
        delete job;
    }
    return started;
}


/* EN/RU: See preview_jobs.hpp. / См. preview_jobs.hpp. */
void fvm_preview_jobs_destroy(FVM_PreviewJobs *jobs)
{
    if (jobs)
    {
        fvm_port_sync_lock(jobs->sync);
        jobs->closing = true;
        fvm_port_sync_signal_all(jobs->sync);
        fvm_port_sync_unlock(jobs->sync);
        fvm_port_thread_join(jobs->reaper);
        fvm_port_sync_destroy(jobs->sync);
        delete jobs;
    }
}
