/* Copyright (c) 2026 bhgv
 * EN: Real SWF/mixer with a deterministic acknowledged worker double.
 * RU: Реальный SWF/микшер с детерминированным двойником подтверждаемого worker.
 */
#include "../../src/styxrpc/player_audio.h"
#include "../../src/styxrpc/playback_internal.h"
#include "flashvm/movieclip.h"
#include "flashvm/multimedia.h"
#include "flashvm/swf.h"
#include "flashvm/standard.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); exit(1); } } while (0)

struct FVM_StyxPcmQueueWorker
{
    FVM_StyxPcmQueueWorkerStatus status;
    short sent[8];
    size_t frames;
};
static FVM_StyxPcmQueueWorker worker;
static unsigned starts, destroys;

/* EN: Model only mailbox admission here; tests complete operations separately.
 * RU: Здесь только приём mailbox; тест завершает операции отдельно. */
FVM_Result fvm_styxrpc_pcm_queue_worker_start(struct StyxClient *session, const char *path,
    unsigned rate, unsigned channels, FVM_StyxPcmQueueWorker **out)
{
    (void)session;
    CHECK(!strcmp(path, "dev/queue") && rate == 44100 && channels == 1 && starts == destroys);
    ++starts;
    memset(&worker, 0, sizeof(worker));
    worker.status.state = FVM_STYX_QUEUE_OPENING;
    worker.status.info.rate = rate;
    worker.status.info.channels = channels;
    worker.status.info.capacity_frames = 8;
    worker.status.info.paused = 1;
    *out = &worker;
    return FVM_OK;
}

FVM_Result fvm_styxrpc_pcm_queue_worker_request(FVM_StyxPcmQueueWorker *w,
    FVM_StyxPcmQueueOp op, const short *samples, size_t frames)
{
    CHECK(w == &worker && w->status.state == FVM_STYX_QUEUE_IDLE);
    w->status.operation = op;
    w->status.state = FVM_STYX_QUEUE_PENDING;
    if (op == FVM_STYX_QUEUE_SEND)
    {
        CHECK(frames && frames <= 8 && samples);
        memcpy(w->sent, samples, frames * sizeof(short));
        w->frames = frames;
    }
    else
    {
        CHECK(!samples && !frames);
    }
    return FVM_OK;
}

FVM_Result fvm_styxrpc_pcm_queue_worker_poll(FVM_StyxPcmQueueWorker *w,
    FVM_StyxPcmQueueWorkerStatus *out)
{
    CHECK(w == &worker);
    *out = w->status;
    return FVM_OK;
}

FVM_Result fvm_styxrpc_pcm_queue_worker_take(FVM_StyxPcmQueueWorker *w,
    FVM_StyxPcmQueueWorkerStatus *out)
{
    CHECK(w == &worker && w->status.state == FVM_STYX_QUEUE_COMPLETE);
    *out = w->status;
    w->status.state = FVM_STYX_QUEUE_IDLE;
    return FVM_OK;
}

FVM_Result fvm_styxrpc_pcm_queue_worker_stop(FVM_StyxPcmQueueWorker *w)
{
    CHECK(w == &worker);
    if (!w->status.finished)
    {
        w->status.state = FVM_STYX_QUEUE_STOPPING;
    }
    return FVM_OK;
}

void fvm_styxrpc_pcm_queue_worker_destroy(FVM_StyxPcmQueueWorker *w)
{
    if (w)
    {
        CHECK(w == &worker && w->status.finished);
        ++destroys;
    }
}

/* EN: Complete one explicit remote operation with its new queue snapshot.
 * RU: Завершить одну удалённую операцию с новым снимком очереди. */
static void complete(FVM_StyxPcmQueueOp op, FVM_Result result, unsigned queued, int paused)
{
    CHECK(worker.status.state == FVM_STYX_QUEUE_PENDING && worker.status.operation == op);
    worker.status.state = FVM_STYX_QUEUE_COMPLETE;
    worker.status.result = result;
    worker.status.info.queued_frames = queued;
    worker.status.info.paused = paused;
}

static void ready(void)
{
    CHECK(worker.status.state == FVM_STYX_QUEUE_OPENING);
    worker.status.state = FVM_STYX_QUEUE_IDLE;
    worker.status.info_valid = 1;
}

static void closed(void)
{
    CHECK(worker.status.state == FVM_STYX_QUEUE_STOPPING);
    worker.status.state = FVM_STYX_QUEUE_STOPPED;
    worker.status.finished = 1;
}

/* EN: Build a one-frame source-only SWF containing 16 ramp samples and a
 * duplicate SyncNoMultiple event. No external asset or codec.
 * RU: Собрать однокадровый SWF из 16 отсчётов и повтора SyncNoMultiple.
 * Без внешнего ресурса или кодека. */
static void load(FVM_Runtime *runtime, FVM_StyxRpcPlayback *p, FVM_ExecutionMode mode)
{
    unsigned char swf[] = {
        'F','W','S',8, 67,0,0,0, 8,0, 0,12, 1,0,
        0xa7,0x03, 7,0,0x3e, 16,0,0,0,
        0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0,
        0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0,
        0xc3,0x03,7,0,0, 0xc3,0x03,7,0,16, 0x40,0, 0,0
    };
    unsigned i;
    swf[4] = sizeof(swf);
    for (i = 0; i < 16; ++i)
    {
        swf[23 + 2*i] = (unsigned char)(i + 1);
        swf[24 + 2*i] = 4;
    }
    CHECK(fvm_context_create(runtime, &p->context) == FVM_OK);
    CHECK(fvm_execution_set_mode(p->context, mode, 0) == FVM_OK);
    CHECK(fvm_load_memory(p->context, swf, sizeof(swf)) == FVM_OK);
    CHECK(fvm_standard_install(p->context) == FVM_OK);
    CHECK(fvm_swf_root(p->context, &p->root) == FVM_OK);
    ++p->scene_epoch;
    p->state = PLAYBACK_READY;
}

static int poll(FVM_PairedAudio *a, FVM_StyxRpcPlayback *p)
{
    int wait = -1;
    CHECK(fvm_paired_audio_poll(a, p, &wait) == FVM_OK);
    return wait;
}

static void first_frame(FVM_PairedAudio *a, FVM_StyxRpcPlayback *p)
{
    p->state = PLAYBACK_RUNNING;
    CHECK(fvm_movieclip_advance(p->context, p->root, 1) == FVM_OK);
    CHECK(poll(a, p) == 10);
}

static void expect_block(unsigned first)
{
    unsigned i;
    CHECK(worker.status.operation == FVM_STYX_QUEUE_SEND && worker.frames == 8);
    for (i = 0; i < 8; ++i)
    {
        CHECK(worker.sent[i] == (short)(1024 + first + i));
    }
}

static void suite(FVM_ExecutionMode mode)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_StyxRpcPlayback p = {0};
    FVM_PairedAudio a = {0};
    char *args[] = {"dev/queue", "44100", "1"};
    char *bad[] = {"dev/../queue", "44100", "1"};
    unsigned before = starts;
    CHECK(fvm_paired_audio_parse(&a.source, args) && !fvm_paired_audio_parse(&a.source, bad));
    CHECK(!strcmp(a.source.path, args[0]));
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    load(runtime, &p, mode);
    CHECK(poll(&a, &p) == -1 && starts == before);
    first_frame(&a, &p);
    CHECK(starts == before + 1 && worker.status.state == FVM_STYX_QUEUE_OPENING);
    ready();
    CHECK(poll(&a, &p) == 10);
    complete(FVM_STYX_QUEUE_RESUME, FVM_OK, 0, 0);
    poll(&a, &p);
    expect_block(1);
    /* Confirmed refusal must replay the copied block, not advance the mixer. */
    complete(FVM_STYX_QUEUE_SEND, FVM_NOT_FOUND, 8, 0);
    poll(&a, &p);
    complete(FVM_STYX_QUEUE_STATUS, FVM_OK, 0, 0);
    poll(&a, &p);
    expect_block(1);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    poll(&a, &p);
    expect_block(9);
    p.state = PLAYBACK_PAUSED;
    CHECK(poll(&a, &p) == 10 && worker.status.operation == FVM_STYX_QUEUE_SEND);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 8, 0);
    poll(&a, &p);
    CHECK(worker.status.operation == FVM_STYX_QUEUE_PAUSE);
    CHECK(fvm_audio_stop_all(p.context) == FVM_OK);
    complete(FVM_STYX_QUEUE_PAUSE, FVM_OK, 8, 1);
    poll(&a, &p);
    complete(FVM_STYX_QUEUE_CLEAR, FVM_OK, 0, 1);
    CHECK(poll(&a, &p) == -1 && !a.pending_frames);
    /* New generation does not wait on I/O or open while the old fid retires. */
    fvm_context_destroy(p.context);
    load(runtime, &p, mode);
    CHECK(poll(&a, &p) == 10 && worker.status.state == FVM_STYX_QUEUE_STOPPING);
    first_frame(&a, &p);
    CHECK(starts == before + 1);
    closed();
    CHECK(poll(&a, &p) == 10 && starts == before + 2);
    /* An uncertain failure is terminal for this movie, with no automatic reopen. */
    worker.status.state = FVM_STYX_QUEUE_FAILED;
    worker.status.finished = 1;
    poll(&a, &p);
    CHECK(a.unavailable);
    CHECK(poll(&a, &p) == -1 && starts == before + 2 && destroys == starts);
    fvm_context_destroy(p.context);
    fvm_paired_audio_destroy(&a);
    fvm_runtime_destroy(runtime);
}

int main(void)
{
    suite(FVM_EXECUTION_INTERPRETER);
    if (fvm_jit_available())
    {
        suite(FVM_EXECUTION_JIT);
    }
    puts("PASS paired authored audio queue owner");
    return 0;
}
