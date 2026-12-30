/* Copyright (c) 2026 bhgv
 * EN: Real SWF owner, real DQP1 worker and separate DisVM VFS provider.
 * RU: Реальный владелец SWF, настоящий DQP1 worker и отдельный провайдер DisVM VFS.
 */
#define _POSIX_C_SOURCE 200809L
#include "../../src/styxrpc/player_audio_script.h"
#include "../../src/styxrpc/playback_internal.h"
#include "pcm_tree.h"
#include "tests/fake.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); exit(1); } } while (0)
#include "player-audio-fixture.h"

typedef struct Provider
{
    FakePcm legacy;
    unsigned opened, closed, bad;
    int close_fd; /* Provider sends one marker before each Rclunk. */
} Provider;

typedef struct Queue
{
    Provider *provider;
    unsigned received;
    int paused;
} Queue;

/* EN: Eight-frame software FIFO, instantly drained by the test sink.
 * RU: Программная FIFO на восемь кадров, немедленно выдающая в тестовый приёмник. */
static int open_queue(void *state, DvmPcmFormat format, void **out)
{
    Provider *p = state;
    Queue *queue;
    if (format.rate != 44100 || format.channels != 1 || p->opened != p->closed)
    {
        ++p->bad;
        return 0;
    }
    queue = calloc(1, sizeof(*queue));
    if (!queue)
    {
        return 0;
    }
    queue->provider = p;
    queue->paused = 1;
    ++p->opened;
    *out = queue;
    return 1;
}

static int info(void *handle, size_t *queued, size_t *capacity, int *paused)
{
    Queue *q = handle;
    *queued = 0;
    *capacity = 8;
    *paused = q->paused;
    return 1;
}

static int submit(void *handle, const void *bytes, size_t n)
{
    Queue *q = handle;
    const unsigned char *p = bytes;
    size_t i;
    if (q->paused || !n || n % 2 || n > 16 || q->received + n / 2 > 16)
    {
        ++q->provider->bad;
        return 0;
    }
    for (i = 0; i < n; i += 2)
    {
        if (p[i] != q->received + 1U || p[i + 1] != 4)
        {
            ++q->provider->bad;
            return 0;
        }
        ++q->received;
    }
    return 1;
}

static int pause_queue(void *handle, int paused)
{
    ((Queue *)handle)->paused = paused;
    return 1;
}

static int clear_queue(void *handle)
{
    (void)handle;
    return 1;
}

static void close_queue(void *handle)
{
    Queue *q = handle;
    if (q->received != 16)
    {
        ++q->provider->bad;
    }
    /* EN: A delayed close exposes premature completion of a deferred clunk.
     * RU: Задержка закрытия обнаруживает преждевременное завершение clunk. */
    {
        struct timespec delay = {0, 10000000L};
        nanosleep(&delay, NULL);
    }
    ++q->provider->closed;
    CHECK(write(q->provider->close_fd, "C", 1) == 1);
    free(q);
}

static const DvmPcmQueueDriver driver = {open_queue, info, submit, pause_queue, clear_queue, close_queue};

/* EN: Serve the actual DisVM PCM tree, validate opens, closes and exact samples.
 * RU: Обслуживать настоящее дерево PCM DisVM, проверять открытия, закрытия и PCM. */
static int serve_peer(int fd, int close_fd, unsigned generations)
{
    Provider state = {0};
    state.close_fd = close_fd;
    DvmPcmFormat format = {44100, 1};
    DvmPcmTree *tree = dvm_pcm_tree_create_queued(&fake_pcm, &state, DVM_PCM_PLAYBACK, format, &driver);
    CHECK(tree);
    StyxRpcServer *s = dvm_pcm_tree_serve(tree, phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    CHECK(s);
    while (styxrpc_server_step(s))
    {
    }
    styxrpc_server_destroy(s);
    dvm_pcm_tree_destroy(tree);
    CHECK(!state.bad && state.opened == generations && state.closed == generations && !state.legacy.opened);
    return 0;
}

static void owner_poll(FVM_PairedAudio *a, FVM_StyxRpcPlayback *p)
{
    int wait = -1;
    CHECK(fvm_paired_audio_poll(a, p, &wait) == FVM_OK && !a->unavailable);
}

static void run_movie(FVM_Runtime *runtime, FVM_PairedAudio *a, FVM_StyxRpcPlayback *p,
    FVM_ExecutionMode mode)
{
    struct timespec delay = {0, 1000000L};
    unsigned i;
    load_audio_movie(runtime, p, mode);
    owner_poll(a, p);
    CHECK(fvm_movieclip_advance(p->context, p->root, 1) == FVM_OK);
    p->state = PLAYBACK_RUNNING;
    for (i = 0; i < 5000 && a->dequeued_frames != 16; ++i)
    {
        owner_poll(a, p);
        nanosleep(&delay, NULL);
    }
    CHECK(a->mixed_frames == 16 && a->submitted_frames == 16 && a->dequeued_frames == 16);
    fvm_context_destroy(p->context);
    p->context = NULL;
}

/* EN: Refill one real remote queue after starvation and close with an empty APPEND.
 * RU: Пополнить реальную удалённую очередь после голодания и закрыть пустым APPEND. */
static void run_stream(FVM_Runtime *runtime, FVM_PairedAudio *a, FVM_StyxRpcPlayback *p,
    FVM_ExecutionMode mode)
{
    struct timespec delay = {0, 1000000L};
    FVM_ScriptSoundRequest r = {0}, status = {0};
    short pcm[16];
    unsigned i;
    for (i = 0; i < 16; ++i)
    {
        pcm[i] = (short)(1025 + i);
    }
    load_audio_movie(runtime, p, mode);
    owner_poll(a, p);
    r.operation = FVM_SCRIPT_SOUND_START;
    r.instance = r.ticket = 1;
    r.plays = 1;
    r.volume = r.transform[FVM_SCRIPT_SOUND_LL] = r.transform[FVM_SCRIPT_SOUND_RR] = 100;
    r.pcm = pcm;
    r.pcm_frames = 8;
    r.pcm_rate = 44100;
    r.pcm_channels = 1;
    r.stream_open = 1;
    CHECK(fvm_paired_audio_script(p->context, p->root, &r, a) == FVM_OK);
    p->state = PLAYBACK_RUNNING;
    for (i = 0; i < 5000 && a->dequeued_frames != 8; ++i)
    {
        owner_poll(a, p);
        nanosleep(&delay, NULL);
    }
    CHECK(a->dequeued_frames == 8);
    status.operation = FVM_SCRIPT_SOUND_POLL;
    status.instance = status.ticket = 1;
    CHECK(fvm_paired_audio_script(p->context, p->root, &status, a) == FVM_OK &&
        status.outcome == FVM_SCRIPT_SOUND_PENDING);
    r.operation = FVM_SCRIPT_SOUND_APPEND;
    r.pcm = pcm + 8;
    CHECK(fvm_paired_audio_script(p->context, p->root, &r, a) == FVM_OK);
    for (i = 0; i < 5000 && a->dequeued_frames != 16; ++i)
    {
        owner_poll(a, p);
        nanosleep(&delay, NULL);
    }
    CHECK(a->dequeued_frames == 16);
    CHECK(fvm_paired_audio_script(p->context, p->root, &status, a) == FVM_OK &&
        status.outcome == FVM_SCRIPT_SOUND_PENDING);
    r.pcm = NULL;
    r.pcm_frames = 0;
    r.stream_open = 0;
    CHECK(fvm_paired_audio_script(p->context, p->root, &r, a) == FVM_OK);
    CHECK(fvm_paired_audio_script(p->context, p->root, &status, a) == FVM_OK &&
        status.outcome == FVM_SCRIPT_SOUND_COMPLETE);
    fvm_context_destroy(p->context);
    p->context = NULL;
}

/* EN: Deliver an authored sprite's first PCM block through the real DisVM fid.
 * Leave a pinned open child at context destruction to exercise generation retirement.
 * RU: Выдать первый блок спрайта через настоящий fid DisVM; закреплённый открытый
 * клип оставить до уничтожения контекста для проверки смены поколения. */
static void run_child(FVM_Runtime *runtime, FVM_PairedAudio *a, FVM_StyxRpcPlayback *p,
    FVM_ExecutionMode mode)
{
    struct timespec delay = {0, 1000000L};
    unsigned i;
    load_child_movie(runtime, p, mode);
    owner_poll(a, p);
    CHECK(fvm_movieclip_advance(p->context, p->root, 1) == FVM_OK);
    p->state = PLAYBACK_RUNNING;
    for (i = 0; i < 5000 && a->dequeued_frames != 16; ++i)
    {
        owner_poll(a, p);
        nanosleep(&delay, NULL);
    }
    CHECK(a->mixed_frames == 16 && a->submitted_frames == 16 && a->dequeued_frames == 16);
    CHECK(a->children[0].clip && a->children[0].open);
    fvm_context_destroy(p->context);
    p->context = NULL;
}

/* EN: A provider close marker must already exist when its worker finished.
 * No wait or retry here: a delayed best-effort clunk cannot pass this gate.
 * RU: Маркер закрытия уже должен быть доступен после завершения worker.
 * Без ожидания и повтора: отложенный clunk не пройдёт проверку. */
static void expect_closed(int fd, unsigned count)
{
    while (count--)
    {
        char marker = 0;
        CHECK(read(fd, &marker, 1) == 1 && marker == 'C');
    }
}

/* EN: Real paired playback admission and root PCM on the actual DisVM wire.
 * Own a fresh controller so scene generation tokens are never shared across owners.
 * RU: Реальный допуск парного фильма, PCM корня по настоящему проводу DisVM.
 * Свой контроллер исключает смешение поколений разных владельцев. */
static void run_root(FVM_Runtime *runtime, StyxClient *session, int close_fd, FVM_ExecutionMode mode)
{
    FVM_StyxRpcPlaybackSpec spec = {0};
    FVM_StyxRpcPlayback *p = NULL;
    FVM_PairedAudio a = {0};
    struct timespec delay = {0, 1000000L};
    unsigned char *swf;
    size_t size;
    unsigned i;
    spec.runtime = runtime;
    spec.session = session;
    spec.upload_limit = 4096;
    spec.mode = mode;
    a.session = session;
    a.source.path = "audioqueue";
    a.source.rate = 44100;
    a.source.channels = 1;
    CHECK(fvm_styxrpc_playback_create(&spec, &p) == FVM_OK);
    p->retain_root_pcm = 1;
    swf = root_pcm_movie(&size, 0);
    CHECK(fvm_styxrpc_playback_start_local(p, swf, size));
    owner_poll(&a, p);
    CHECK(fvm_styxrpc_playback_tick(p, 1) == FVM_OK);
    for (i = 0; i < 5000 && a.dequeued_frames != 16; ++i)
    {
        owner_poll(&a, p);
        nanosleep(&delay, NULL);
    }
    CHECK(a.mixed_frames == 16 && a.submitted_frames == 16 && a.dequeued_frames == 16);
    fvm_paired_audio_cancel(&a);
    fvm_styxrpc_playback_destroy(p);
    fvm_paired_audio_destroy(&a);
    expect_closed(close_fd, 1);
}

int main(void)
{
    /* Fork before VM or worker startup; child never holds a VM pointer. */
    unsigned generations = fvm_jit_available() ? 8 : 4;
    int fd[2], close_pipe[2], code;
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    CHECK(!pipe(close_pipe) && fcntl(close_pipe[0], F_SETFL, O_NONBLOCK) == 0);
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        close(close_pipe[0]);
        _exit(serve_peer(fd[1], close_pipe[1], generations));
    }
    close(fd[1]);
    close(close_pipe[1]);
    StyxClient *client = styxclientmountfd(fd[0], 1024, "paired-audio-test", "", 2000, 8);
    CHECK(client);
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_StyxRpcPlayback playback = {0};
    FVM_PairedAudio audio = {0};
    audio.session = client;
    audio.source.path = "audioqueue";
    audio.source.rate = 44100;
    audio.source.channels = 1;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    run_child(runtime, &audio, &playback, FVM_EXECUTION_INTERPRETER);
    run_movie(runtime, &audio, &playback, FVM_EXECUTION_INTERPRETER);
    run_stream(runtime, &audio, &playback, FVM_EXECUTION_INTERPRETER);
    if (generations == 8)
    {
        run_child(runtime, &audio, &playback, FVM_EXECUTION_JIT);
        run_movie(runtime, &audio, &playback, FVM_EXECUTION_JIT);
        run_stream(runtime, &audio, &playback, FVM_EXECUTION_JIT);
    }
    fvm_paired_audio_cancel(&audio);
    fvm_paired_audio_destroy(&audio);
    expect_closed(close_pipe[0], generations == 8 ? 6 : 3);
    run_root(runtime, client, close_pipe[0], FVM_EXECUTION_INTERPRETER);
    if (generations == 8)
    {
        run_root(runtime, client, close_pipe[0], FVM_EXECUTION_JIT);
    }
    close(close_pipe[0]);
    fvm_runtime_destroy(runtime);
    styxclientshutdown(client);
    styxclientfree(client);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
    puts("PASS paired SWF mixer, DQP1 worker and DisVM tree on real wire");
    return 0;
}
