/* Copyright (c) 2026 bhgv
 * EN: Real SWF/mixer with a deterministic acknowledged worker double.
 * RU: Реальный SWF/микшер с детерминированным двойником подтверждаемого worker.
 */
#include "../../src/styxrpc/player_audio_script.h"
#include "flashvm/gc.h"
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
#include "player-audio-fixture.h"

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
    load_audio_movie(runtime, &p, mode);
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
    load_audio_movie(runtime, &p, mode);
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

/* EN: Real AVM1 Sound method and completion dispatcher, not a synthetic request.
 * RU: Настоящие методы AVM1 Sound и диспетчер завершения, не искусственный запрос. */
static void invoke(FVM_Context *context, FVM_Object *object, const char *name,
    unsigned argc, FVM_Value *args)
{
    FVM_Value out;
    CHECK(fvm_object_call(context, object, name, argc, args, &out) == FVM_OK);
}

static FVM_Result on_complete(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    unsigned *calls = state;
    (void)context;
    (void)self;
    (void)args;
    CHECK(!argc);
    ++*calls;
    fvm_value_undefined(out);
    return FVM_OK;
}

static void linked_suite(FVM_ExecutionMode mode)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_StyxRpcPlayback p = {0};
    FVM_PairedAudio a = {0};
    FVM_Object *sound = NULL;
    FVM_Value arg;
    char *args[] = {"dev/queue", "44100", "1"};
    unsigned calls = 0, i;
    CHECK(fvm_paired_audio_parse(&a.source, args));
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    load_audio_movie(runtime, &p, mode);
    CHECK(poll(&a, &p) == -1);
    CHECK(fvm_construct(p.context, "Sound", 0, NULL, &sound) == FVM_OK);
    CHECK(fvm_gc_pin(p.context, sound) == FVM_OK);
    CHECK(fvm_value_string(&arg, "linked") == FVM_OK);
    invoke(p.context, sound, "attachSound", 1, &arg);
    CHECK(fvm_object_define_method_rooted(p.context, sound, "onSoundComplete",
        on_complete, &calls, NULL) == FVM_OK);
    invoke(p.context, sound, "start", 0, NULL);
    p.state = PLAYBACK_RUNNING;
    CHECK(poll(&a, &p) == 10);
    ready();
    poll(&a, &p);
    complete(FVM_STYX_QUEUE_RESUME, FVM_OK, 0, 0);
    poll(&a, &p);
    expect_block(1);
    CHECK(fvm_script_sound_poll(p.context) == FVM_OK && !calls);
    fvm_value_number(&arg, 50);
    invoke(p.context, sound, "setVolume", 1, &arg);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 8, 0);
    poll(&a, &p);
    CHECK(a.submitted_frames == 8 && a.dequeued_frames == 0);
    complete(FVM_STYX_QUEUE_STATUS, FVM_OK, 0, 0);
    poll(&a, &p);
    CHECK(worker.frames == 8 && worker.status.operation == FVM_STYX_QUEUE_SEND);
    for (i = 0; i < 8; ++i)
    {
        short value = (short)((1024 + 9 + i) / 2);
        CHECK(worker.sent[i] == value || worker.sent[i] == value + 1);
    }
    CHECK(fvm_script_sound_poll(p.context) == FVM_OK && !calls);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 8, 0);
    poll(&a, &p);
    CHECK(a.submitted_frames == 16 && a.dequeued_frames == 8);
    CHECK(fvm_script_sound_poll(p.context) == FVM_OK && !calls);
    complete(FVM_STYX_QUEUE_STATUS, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1 && a.dequeued_frames == 16);
    CHECK(fvm_script_sound_poll(p.context) == FVM_OK && calls == 1);
    CHECK(fvm_script_sound_poll(p.context) == FVM_OK && calls == 1);
    /* EN: A stopped old SEND must not count towards a new Sound's completion.
     * RU: Остановленный старый SEND не должен засчитываться новому Sound. */
    invoke(p.context, sound, "start", 0, NULL);
    poll(&a, &p);
    CHECK(worker.status.operation == FVM_STYX_QUEUE_SEND);
    CHECK(fvm_audio_stop_all(p.context) == FVM_OK);
    invoke(p.context, sound, "start", 0, NULL);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 8, 0);
    poll(&a, &p);
    CHECK(a.submitted_frames == 0 && a.mixed_frames == 0);
    complete(FVM_STYX_QUEUE_CLEAR, FVM_OK, 0, 0);
    poll(&a, &p);
    CHECK(a.mixed_frames == 8 && a.submitted_frames == 0);
    CHECK(fvm_script_sound_poll(p.context) == FVM_OK && calls == 1);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    poll(&a, &p);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1 && a.dequeued_frames == 16);
    CHECK(fvm_script_sound_poll(p.context) == FVM_OK && calls == 2);
    /* EN: Selective Sound.stop cancels the ticket, but not a copied older tail.
     * RU: Выборочный Sound.stop отменяет билет, но не ранее скопированный хвост. */
    invoke(p.context, sound, "start", 0, NULL);
    CHECK(poll(&a, &p) == 10 && worker.status.operation == FVM_STYX_QUEUE_SEND);
    CHECK(fvm_value_string(&arg, "linked") == FVM_OK);
    invoke(p.context, sound, "stop", 1, &arg);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1);
    CHECK(fvm_script_sound_poll(p.context) == FVM_OK && calls == 2);
    fvm_context_destroy(p.context);
    fvm_paired_audio_cancel(&a);
    closed();
    fvm_paired_audio_destroy(&a);
    fvm_runtime_destroy(runtime);
}

/* EN: Starvation, compacted resampling and completion amid unrelated PCM.
 * RU: Голодание, компактная передискретизация и завершение на фоне чужого PCM. */
static unsigned outcome(FVM_StyxRpcPlayback *p, FVM_PairedAudio *a, unsigned long instance)
{
    FVM_ScriptSoundRequest r = {0};
    r.operation = FVM_SCRIPT_SOUND_POLL;
    r.instance = instance;
    r.ticket = 501;
    CHECK(fvm_paired_audio_script(p->context, p->root, &r, a) == FVM_OK);
    return r.outcome;
}

static void pcm_start(FVM_StyxRpcPlayback *p, FVM_PairedAudio *a, unsigned long instance,
    const short *pcm, size_t frames, unsigned rate, int streaming)
{
    FVM_ScriptSoundRequest r = {0};
    r.operation = FVM_SCRIPT_SOUND_START;
    r.instance = instance;
    r.ticket = streaming ? 501 : 0;
    r.plays = 1;
    r.volume = r.transform[FVM_SCRIPT_SOUND_LL] = r.transform[FVM_SCRIPT_SOUND_RR] = 100;
    r.pcm = pcm;
    r.pcm_frames = frames;
    r.pcm_rate = rate;
    r.pcm_channels = 1;
    r.stream_open = streaming;
    CHECK(fvm_paired_audio_script(p->context, p->root, &r, a) == FVM_OK);
}

static void progressive_suite(FVM_ExecutionMode mode)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_StyxRpcPlayback p = {0};
    FVM_PairedAudio a = {0};
    char *args[] = {"dev/queue", "44100", "1"};
    const short initial[] = {1000, 2000, 3000}, last = 4000;
    const short background[] = {100, 100, 100, 100, 100, 100, 100, 100};
    const short final[] = {3100, 3600, 4100, 4100, 100, 100, 100, 100};
    FVM_ScriptSoundRequest append = {0};
    CHECK(fvm_paired_audio_parse(&a.source, args));
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    load_audio_movie(runtime, &p, mode);
    CHECK(poll(&a, &p) == -1);
    pcm_start(&p, &a, 101, initial, 3, 22050, 1);
    p.state = PLAYBACK_RUNNING;
    CHECK(poll(&a, &p) == 10);
    ready();
    poll(&a, &p);
    complete(FVM_STYX_QUEUE_RESUME, FVM_OK, 0, 0);
    poll(&a, &p);
    CHECK(worker.frames == 4 && worker.sent[0] == 1000 && worker.sent[1] == 1500 &&
        worker.sent[2] == 2000 && worker.sent[3] == 2500);
    CHECK(outcome(&p, &a, 101) == FVM_SCRIPT_SOUND_PENDING);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1 && a.dequeued_frames == 4);
    CHECK(outcome(&p, &a, 101) == FVM_SCRIPT_SOUND_PENDING);
    pcm_start(&p, &a, 102, background, 8, 44100, 0);
    poll(&a, &p);
    CHECK(worker.frames == 8 && !memcmp(worker.sent, background, sizeof(background)));
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1 && a.dequeued_frames == 12);
    CHECK(outcome(&p, &a, 101) == FVM_SCRIPT_SOUND_PENDING);
    append.operation = FVM_SCRIPT_SOUND_APPEND;
    append.instance = 101;
    append.pcm = &last;
    append.pcm_frames = 1;
    append.pcm_rate = 22050;
    append.pcm_channels = 1;
    CHECK(fvm_paired_audio_script(p.context, p.root, &append, &a) == FVM_OK);
    pcm_start(&p, &a, 103, background, 8, 44100, 0);
    poll(&a, &p);
    CHECK(worker.frames == 8 && !memcmp(worker.sent, final, sizeof(final)));
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 5, 0);
    poll(&a, &p);
    CHECK(a.dequeued_frames == 15 && outcome(&p, &a, 101) == FVM_SCRIPT_SOUND_PENDING);
    complete(FVM_STYX_QUEUE_STATUS, FVM_OK, 4, 0);
    poll(&a, &p);
    CHECK(a.dequeued_frames == 16 && outcome(&p, &a, 101) == FVM_SCRIPT_SOUND_COMPLETE);
    CHECK(outcome(&p, &a, 101) == FVM_SCRIPT_SOUND_INACTIVE);
    complete(FVM_STYX_QUEUE_STATUS, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1);
    pcm_start(&p, &a, 104, initial, 3, 22050, 1);
    poll(&a, &p);
    CHECK(worker.status.operation == FVM_STYX_QUEUE_SEND);
    CHECK(fvm_audio_stop_all(p.context) == FVM_OK);
    append.instance = 104;
    CHECK(fvm_paired_audio_script(p.context, p.root, &append, &a) == FVM_NOT_FOUND);
    CHECK(outcome(&p, &a, 104) == FVM_SCRIPT_SOUND_INACTIVE);
    complete(FVM_STYX_QUEUE_SEND, FVM_OK, 4, 0);
    poll(&a, &p);
    complete(FVM_STYX_QUEUE_CLEAR, FVM_OK, 0, 0);
    CHECK(poll(&a, &p) == -1 && !a.dequeued_frames && !a.mixed_frames);
    fvm_context_destroy(p.context);
    fvm_paired_audio_cancel(&a);
    closed();
    fvm_paired_audio_destroy(&a);
    fvm_runtime_destroy(runtime);
}


#include "player-audio-child.inc"
#include "player-audio-root.inc"

int main(void)
{
    suite(FVM_EXECUTION_INTERPRETER);
    linked_suite(FVM_EXECUTION_INTERPRETER);
    progressive_suite(FVM_EXECUTION_INTERPRETER);
    child_suite(FVM_EXECUTION_INTERPRETER);
    child_stop_suite(FVM_EXECUTION_INTERPRETER);
    root_suite(FVM_EXECUTION_INTERPRETER);
    if (fvm_jit_available())
    {
        suite(FVM_EXECUTION_JIT);
        linked_suite(FVM_EXECUTION_JIT);
        progressive_suite(FVM_EXECUTION_JIT);
        child_suite(FVM_EXECUTION_JIT);
        child_stop_suite(FVM_EXECUTION_JIT);
        root_suite(FVM_EXECUTION_JIT);
    }
    puts("PASS paired authored, linked, progressive and root/child timeline audio queue owner");
    return 0;
}
