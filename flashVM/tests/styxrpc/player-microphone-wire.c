/* Copyright (c) 2026 bhgv
 * EN: Execute AS1/2 microphone monitoring over ordinary DisVM capture and DQP1.
 * RU: Выполнить мониторинг AS1/2 через захват DisVM и очередь DQP1.
 */
#define _POSIX_C_SOURCE 200809L /* Monotonic sleep for bounded owner polling. */
#include "../../src/styxrpc/player_audio.h"
#include "../../src/styxrpc/player_microphone.h"
#include "../../src/styxrpc/playback_internal.h"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "pcm_tree.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); exit(1); } } while (0)
#define BLOCK_FRAMES 441U /* Ten milliseconds at the shared 44100 Hz clock. */
#define CAPTURE_FRAMES (2U * BLOCK_FRAMES) /* Two copied blocks per opening. */


/* EN: One provider process; capture and output have independent handles.
 * RU: Один процесс провайдера; независимые handle захвата и вывода. */
typedef struct Provider
{
    unsigned capture_opened; /* Exclusive microphone admissions. */
    unsigned capture_closed; /* Completed backend closes. */
    size_t remaining;        /* Stereo bytes still available in this capture generation. */
    unsigned queue_opened;   /* DQP1 admissions. */
    unsigned queue_closed;   /* DQP1 closes. */
    size_t heard;            /* Confirmed complete stereo frames sent to the fixture. */
    int paused;              /* Current queue pause state. */
    int bad;                 /* Unexpected device operations or PCM. */
} Provider;


/* EN: Short bounded test wait, never on a VM callback.
 * RU: Короткое ограниченное ожидание теста, не в callback VM. */
static void delay(void)
{
    struct timespec time = {0, 1000000L};
    nanosleep(&time, NULL);
}


/* EN: Open only exact capture, with exclusive ownership and fresh input.
 * RU: Открыть только точный захват, эксклюзивно и с новыми данными. */
static int open_mic(void *state, unsigned direction, DvmPcmFormat format, void **out)
{
    Provider *p = state;
    if (direction != DVM_PCM_CAPTURE || format.rate != 44100 || format.channels != 2 ||
        p->capture_opened != p->capture_closed)
    {
        __atomic_store_n(&p->bad, 1, __ATOMIC_RELAXED);
        return 0;
    }
    ++p->capture_opened;
    p->remaining = CAPTURE_FRAMES * 4U;
    *out = p;
    return 1;
}


/* EN: Emit exact S16LE stereo with mean 1000, then wait for cancellation.
 * The deferred worker owns remaining until its close callback.
 * RU: Выдать точный S16LE stereo со средним 1000, затем ждать отмену.
 * Отложенный worker владеет remaining до callback close. */
static int recv_mic(void *handle, void *bytes, size_t count, DvmPcmCancel cancel, void *arg)
{
    Provider *p = handle;
    unsigned char *buf = bytes;
    size_t i;
    if (count > p->remaining)
    {
        while (!cancel(arg))
        {
            delay();
        }
        /* EN: Exercise delayed native retirement after the 9P flush.
         * RU: Проверить задержанное завершение драйвера после flush 9P. */
        for (i = 0; i < 30; ++i)
        {
            delay();
        }
        return 0;
    }
    if (count % 4)
    {
        __atomic_store_n(&p->bad, 1, __ATOMIC_RELAXED);
        return 0;
    }
    p->remaining -= count;
    for (i = 0; i < count; i += 4)
    {
        buf[i] = 0xb8;       /* +3000 little-endian. */
        buf[i + 1] = 0x0b;
        buf[i + 2] = 0x18;   /* -1000 little-endian. */
        buf[i + 3] = 0xfc;
    }
    return 1;
}


/* EN: Reject legacy output: monitoring must use the delegated DQP1 queue.
 * RU: Запретить прежний вывод: мониторинг должен идти через DQP1. */
static int refuse_legacy(void *handle, const void *bytes, size_t count, DvmPcmCancel cancel, void *arg)
{
    Provider *p = handle;
    (void)bytes;
    (void)count;
    (void)cancel;
    (void)arg;
    __atomic_store_n(&p->bad, 1, __ATOMIC_RELAXED);
    return 0;
}


/* EN: Release capture only after its worker returned.
 * RU: Освободить захват лишь после возврата его worker. */
static void close_mic(void *handle)
{
    Provider *p = handle;
    ++p->capture_closed;
}


/* EN: Open one independent paused playback FIFO.
 * RU: Открыть одну независимую FIFO воспроизведения на паузе. */
static int open_queue(void *state, DvmPcmFormat format, void **out)
{
    Provider *p = state;
    if (format.rate != 44100 || format.channels != 2 || p->queue_opened != p->queue_closed)
    {
        __atomic_store_n(&p->bad, 1, __ATOMIC_RELAXED);
        return 0;
    }
    ++p->queue_opened;
    p->paused = 1;
    *out = p;
    return 1;
}


/* EN: A deterministic sink instantly consumes committed frames, not a DAC.
 * RU: Детерминированный приёмник сразу забирает подтверждённые кадры, не ЦАП. */
static int queue_info(void *handle, size_t *queued, size_t *capacity, int *paused)
{
    Provider *p = handle;
    *queued = 0;
    *capacity = 1024;
    *paused = p->paused;
    return 1;
}


/* EN: Check both output channels after mono downmix and unity monitoring.
 * RU: Проверить оба канала вывода после mono downmix и единичного усиления. */
static int queue_submit(void *handle, const void *bytes, size_t count)
{
    Provider *p = handle;
    const unsigned char *buf = bytes;
    size_t i;
    if (p->paused || !count || count % 4)
    {
        __atomic_store_n(&p->bad, 1, __ATOMIC_RELAXED);
        return 0;
    }
    for (i = 0; i < count; i += 2)
    {
        if (buf[i] != 0xe8 || buf[i + 1] != 0x03)
        {
            __atomic_store_n(&p->bad, 1, __ATOMIC_RELAXED);
            return 0;
        }
    }
    p->heard += count / 4;
    return 1;
}


/* EN: Apply an acknowledged pause/resume command.
 * RU: Применить подтверждённую команду паузы/возобновления. */
static int queue_pause(void *handle, int paused)
{
    ((Provider *)handle)->paused = paused;
    return 1;
}


/* EN: Empty sink has no queued data to clear.
 * RU: Пустому приёмнику нечего сбрасывать. */
static int queue_clear(void *handle)
{
    (void)handle;
    return 1;
}


/* EN: Release DQP1 once, independent of capture.
 * RU: Однократно освободить DQP1 независимо от захвата. */
static void queue_close(void *handle)
{
    ++((Provider *)handle)->queue_closed;
}

static const DvmPcmDriver mic_driver = {open_mic, recv_mic, refuse_legacy, close_mic}; /* Capture only. */
static const DvmPcmQueueDriver queue_driver = {open_queue, queue_info, queue_submit,
    queue_pause, queue_clear, queue_close}; /* Exact playback only. */


/* EN: Serve real DisVM PCM tree and verify all effects after disconnect.
 * RU: Обслуживать настоящее дерево PCM DisVM и проверить эффекты после разрыва. */
static int serve_peer(int fd)
{
    Provider provider = {0};
    DvmPcmFormat format = {44100, 2};
    DvmPcmTree *tree = dvm_pcm_tree_create_queued(&mic_driver, &provider,
        DVM_PCM_CAPTURE | DVM_PCM_PLAYBACK, format, &queue_driver);
    CHECK(tree);
    StyxRpcServer *s = dvm_pcm_tree_serve(tree, phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    CHECK(s);
    while (styxrpc_server_step(s))
    {
    }
    styxrpc_server_destroy(s);
    dvm_pcm_tree_destroy(tree);
    CHECK(!provider.bad && provider.capture_opened == 2 && provider.capture_closed == 2 &&
        provider.queue_opened == 1 && provider.queue_closed == 1 && provider.heard == 2U * CAPTURE_FRAMES);
    return 0;
}


/* EN: Handwritten ActionPush/CallMethod fixture: mic = Microphone.get();
 * mic.setRate(44); mic.setLoopBack(true). These are raw test instructions
 * assembled from the shown operations, not a generated SWF resource.
 * RU: Ручной тест ActionPush/CallMethod, не скомпилированный SWF-ресурс. */
static void enable_monitor(FVM_Context *context)
{
    static const unsigned char actions[] = {
        0x96,5,0,0,'m','i','c',0,             /* Push variable name. */
        0x96,5,0,7,0,0,0,0,                  /* Zero arguments. */
        0x96,12,0,0,'M','i','c','r','o','p','h','o','n','e',0,
        0x1c, 0x96,5,0,0,'g','e','t',0, 0x52, 0x1d, /* CallMethod, store. */
        0x96,5,0,7,44,0,0,0, 0x96,5,0,7,1,0,0,0,
        0x96,5,0,0,'m','i','c',0, 0x1c,
        0x96,9,0,0,'s','e','t','R','a','t','e',0, 0x52,0x17,
        0x96,2,0,5,1, 0x96,5,0,7,1,0,0,0,
        0x96,5,0,0,'m','i','c',0, 0x1c,
        0x96,13,0,0,'s','e','t','L','o','o','p','B','a','c','k',0, 0x52,0x17,0
    };
    unsigned rate = 0;
    CHECK(fvm_avm1_execute(context, actions, sizeof(actions)) == FVM_OK);
    CHECK(fvm_avm1_microphone_rate(context, &rate) == FVM_OK && rate == 44100U);
}


/* EN: Stop monitoring by the same guest API; capture demand must disappear.
 * RU: Отключить мониторинг тем же API гостя; запрос захвата должен исчезнуть. */
static void disable_monitor(FVM_Context *context)
{
    static const unsigned char actions[] = {
        0x96,2,0,5,0, 0x96,5,0,7,1,0,0,0,
        0x96,5,0,0,'m','i','c',0, 0x1c,
        0x96,13,0,0,'s','e','t','L','o','o','p','B','a','c','k',0, 0x52,0x17,0
    };
    unsigned rate = 1;
    CHECK(fvm_avm1_execute(context, actions, sizeof(actions)) == FVM_OK);
    CHECK(fvm_avm1_microphone_rate(context, &rate) == FVM_OK && !rate);
}


/* EN: Use the same order and exact owner functions as the paired player.
 * RU: Использовать тот же порядок и функции владельца парного плеера. */
static void poll_owner(FVM_PairedAudio *a, FVM_PairedMicrophone *m, FVM_StyxRpcPlayback *p)
{
    int wait = -1;
    CHECK(fvm_paired_audio_poll(a, p, &wait) == FVM_OK && !a->unavailable);
    CHECK(fvm_paired_microphone_poll(m, p, &wait) == FVM_OK && !m->unavailable);
}


/* EN: Pump independent native readers/writers until exact FIFO dequeue count.
 * RU: Опросить независимых читателей/писателей до точного счётчика FIFO. */
static void hear(FVM_PairedAudio *a, FVM_PairedMicrophone *m, FVM_StyxRpcPlayback *p, size_t target)
{
    unsigned i;
    for (i = 0; i < 4000 && a->dequeued_frames < target; ++i)
    {
        poll_owner(a, m, p);
        delay();
    }
    CHECK(a->dequeued_frames == target && a->submitted_frames == target && a->mixed_frames == target);
}


/* EN: Wait boundedly for the owner to retire capture, without joining a live worker.
 * RU: Ограниченно ожидать завершения захвата у владельца без join живого worker. */
static void capture_idle(FVM_PairedAudio *a, FVM_PairedMicrophone *m, FVM_StyxRpcPlayback *p)
{
    unsigned i;
    for (i = 0; i < 4000 && m->worker; ++i)
    {
        poll_owner(a, m, p);
        delay();
    }
    CHECK(!m->worker);
}


/* EN: Create an empty, one-frame SWF source fixture and use the real paired
 * controller, execute monitoring actions, pause, reopen and stop.
 * RU: Создать пустой однокадровый SWF, использовать настоящий парный
 * контроллер: исполнить действия, пауза, повторное открытие, остановка. */
static void run_movie(StyxClient *session, FVM_ExecutionMode mode)
{
    static const unsigned char swf[] = {'F','W','S',8,18,0,0,0,8,0,0,12,1,0,0x40,0,0,0};
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_StyxRpcPlayback p = {0};
    FVM_PairedAudio a = {0};
    FVM_PairedMicrophone m = {0};
    a.session = m.session = session;
    a.source.path = "audioqueue";
    a.source.rate = m.source.rate = 44100;
    a.source.channels = m.source.channels = 2;
    m.source.data = "audio";
    m.source.control = "audioctl";
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &p.context) == FVM_OK);
    CHECK(fvm_execution_set_mode(p.context, mode, 0) == FVM_OK);
    CHECK(fvm_load_memory(p.context, swf, sizeof(swf)) == FVM_OK);
    CHECK(fvm_standard_install(p.context) == FVM_OK);
    CHECK(fvm_swf_root(p.context, &p.root) == FVM_OK);
    CHECK(fvm_paired_microphone_setup(&m, p.context) == FVM_OK);
    p.scene_epoch = 1;
    p.state = PLAYBACK_RUNNING;
    poll_owner(&a, &m, &p);
    CHECK(!m.worker && !a.worker);
    enable_monitor(p.context);
    hear(&a, &m, &p, CAPTURE_FRAMES);
    CHECK(m.worker);
    p.state = PLAYBACK_PAUSED;
    capture_idle(&a, &m, &p);
    CHECK(a.dequeued_frames == CAPTURE_FRAMES);
    p.state = PLAYBACK_RUNNING;
    hear(&a, &m, &p, 2U * CAPTURE_FRAMES);
    disable_monitor(p.context);
    capture_idle(&a, &m, &p);
    poll_owner(&a, &m, &p);
    CHECK(!m.worker && a.dequeued_frames == 2U * CAPTURE_FRAMES);
    /* EN: The optional argument defaults to true; no device opens inside
     * the action. Turn it off again before another owner poll.
     * RU: Необязательный аргумент true; действие не открывает устройство.
     * Отключить снова до очередного опроса владельца. */
    {
        static const unsigned char default_enable[] = {
            0x96,5,0,7,0,0,0,0, 0x96,5,0,0,'m','i','c',0, 0x1c,
            0x96,13,0,0,'s','e','t','L','o','o','p','B','a','c','k',0,0x52,0x17,0
        };
        unsigned rate = 0;
        CHECK(fvm_avm1_execute(p.context, default_enable, sizeof(default_enable)) == FVM_OK);
        CHECK(fvm_avm1_microphone_rate(p.context, &rate) == FVM_OK && rate == 44100U && !m.worker);
        disable_monitor(p.context);
    }
    {
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        CHECK(fvm_execution_get_stats(p.context, &stats) == FVM_OK);
        CHECK(mode == FVM_EXECUTION_JIT ?
            stats.native_entries >= 4 && !stats.fallbacks && !stats.interpreter_entries :
            stats.interpreter_entries >= 4 && !stats.native_entries);
    }
    fvm_paired_audio_cancel(&a);
    fvm_context_destroy(p.context);
    fvm_paired_audio_destroy(&a);
    fvm_runtime_destroy(runtime);
}


/* EN: A new provider process per execution mode; check both exit statuses.
 * RU: Новый процесс провайдера на режим исполнения; проверить оба статуса. */
static void test_mode(FVM_ExecutionMode mode)
{
    int fd[2], code;
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        _exit(serve_peer(fd[1]));
    }
    close(fd[1]);
    StyxClient *session = styxclientmountfd(fd[0], 1024, "paired-microphone-test", "", 2000, 8);
    CHECK(session);
    run_movie(session, mode);
    styxclientshutdown(session);
    styxclientfree(session);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
}


/* EN: Interpreter and the compiled native JIT when available.
 * RU: Интерпретатор и собранный нативный JIT при наличии. */
int main(void)
{
    test_mode(FVM_EXECUTION_INTERPRETER);
    if (fvm_jit_available())
    {
        test_mode(FVM_EXECUTION_JIT);
    }
    puts("PASS paired Microphone.setLoopBack -> DisVM capture -> DQP1");
    return 0;
}
