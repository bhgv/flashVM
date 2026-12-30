/* Copyright (c) 2026 bhgv
 * EN: Real SWF owner, real DQP1 worker and separate DisVM VFS provider.
 * RU: Реальный владелец SWF, настоящий DQP1 worker и отдельный провайдер DisVM VFS.
 */
#define _POSIX_C_SOURCE 200809L
#include "../../src/styxrpc/player_audio.h"
#include "../../src/styxrpc/playback_internal.h"
#include "pcm_tree.h"
#include "tests/fake.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <stdio.h>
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
    *capacity = 16;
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
    ++q->provider->closed;
    free(q);
}

static const DvmPcmQueueDriver driver = {open_queue, info, submit, pause_queue, clear_queue, close_queue};

/* EN: Serve the actual DisVM PCM tree, validate opens, closes and exact samples.
 * RU: Обслуживать настоящее дерево PCM DisVM, проверять открытия, закрытия и PCM. */
static int serve_peer(int fd, unsigned generations)
{
    Provider state = {0};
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

int main(void)
{
    /* Fork before VM or worker startup; child never holds a VM pointer. */
    unsigned generations = fvm_jit_available() ? 2 : 1;
    int fd[2], code;
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        _exit(serve_peer(fd[1], generations));
    }
    close(fd[1]);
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
    run_movie(runtime, &audio, &playback, FVM_EXECUTION_INTERPRETER);
    if (generations == 2)
    {
        run_movie(runtime, &audio, &playback, FVM_EXECUTION_JIT);
    }
    fvm_paired_audio_cancel(&audio);
    fvm_paired_audio_destroy(&audio);
    fvm_runtime_destroy(runtime);
    styxclientshutdown(client);
    styxclientfree(client);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
    puts("PASS paired SWF mixer, DQP1 worker and DisVM tree on real wire");
    return 0;
}
