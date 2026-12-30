/* Copyright (c) 2026 bhgv
 * EN: Real StyxRPC output queue tests: copies, backpressure, failure and cancellation.
 * RU: Реальные тесты очереди StyxRPC: копии, противодавление, отказ и отмена.
 */
#define _POSIX_C_SOURCE 200809L /* POSIX sleep, socket and process operations. */
#include "pcm_tree.h"
#include "flashvm/styxrpc_pcm_async.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>


/* EN: Independent provider's observation of the exact authorized open.
 * RU: Наблюдения отдельного провайдера за точным выданным открытием. */
typedef struct OutputOracle
{
    size_t accepted;  /* Exact acknowledged bytes of first block. */
    unsigned opened;  /* Count successful physical fixture opens. */
    unsigned closed;  /* Count closes after all callbacks retire. */
    int fail;         /* Fail the second write instead of stalling. */
    int cancelled;    /* Observed Tflush/disconnect cancellation. */
    int rejected;     /* Failure was returned by the fixture. */
} OutputOracle;


/* EN: Sleep one millisecond between bounded polling attempts.
 * RU: Спать миллисекунду между ограниченными попытками опроса. */
static void delay(void)
{
    struct timespec t = {0, 1000000L};
    nanosleep(&t, NULL);
}


/* EN: This fixture supports only mono 48000 Hz playback.
 * RU: Фикстура поддерживает только вывод mono 48000 Гц. */
static int open_output(void *state, unsigned direction, DvmPcmFormat format, void **out)
{
    OutputOracle *oracle = state;
    if (direction != DVM_PCM_PLAYBACK || format.rate != 48000 || format.channels != 1)
    {
        return 0;
    }
    ++oracle->opened;
    *out = oracle;
    return 1;
}


/* EN: No input stream in this delegated grant.
 * RU: В этом выданном ресурсе нет входного потока. */
static int refuse_recv(void *handle, void *bytes, size_t count, DvmPcmCancel cancel, void *state)
{
    (void)handle;
    (void)bytes;
    (void)count;
    (void)cancel;
    (void)state;
    return 0;
}


/* EN: Verify exact S16LE bytes; on the next transfer either fail or wait
 * for cancellation. No bytes from uncertain operations are acknowledged.
 * RU: Проверить точные байты S16LE; при следующем запросе отказать либо
 * дождаться отмены. Байты неопределённых операций не подтверждаются. */
static int send_output(void *handle, const void *bytes, size_t count, DvmPcmCancel cancel, void *state)
{
    OutputOracle *oracle = handle;
    const unsigned char *in = bytes;
    size_t i;
    if (oracle->accepted >= 16U)
    {
        if (oracle->fail)
        {
            oracle->rejected = 1;
            return 0;
        }
        while (!cancel(state))
        {
            delay();
        }
        oracle->cancelled = 1;
        return 0;
    }
    if (count > 16U - oracle->accepted)
    {
        return 0;
    }
    for (i = 0; i < count; ++i)
    {
        if (in[i] != (unsigned char)((i + oracle->accepted) % 2U ? 0x12 : 0x34))
        {
            return 0;
        }
    }
    oracle->accepted += count;
    return 1;
}


/* EN: Record closing of one successfully opened fixture fid.
 * RU: Записать закрытие одного успешно открытого fid фикстуры. */
static void close_output(void *handle)
{
    OutputOracle *oracle = handle;
    ++oracle->closed;
}

static const DvmPcmDriver driver = {open_output, refuse_recv, send_output, close_output}; /* Test fixture. */


/* EN: Publish selected ordinary audio/audioctl in a separate process.
 * RU: Опубликовать выбранные обычные audio/audioctl в отдельном процессе. */
static int serve(int fd, int fail)
{
    OutputOracle oracle = {0};
    DvmPcmFormat format = {48000, 1};
    DvmPcmTree *tree = dvm_pcm_tree_create(&driver, &oracle, DVM_PCM_PLAYBACK, format);
    StyxRpcServer *server = dvm_pcm_tree_serve(tree,
        phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    if (!server)
    {
        dvm_pcm_tree_destroy(tree);
        return 0;
    }
    oracle.fail = fail;
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    dvm_pcm_tree_destroy(tree);
    return oracle.opened == 1 && oracle.closed == 1 && oracle.accepted == 16 &&
        (fail ? oracle.rejected : oracle.cancelled);
}


/* EN: Wait boundedly for exactly the requested worker state and queue size.
 * RU: Ограниченно ожидать точное состояние и размер транспортной очереди. */
static int wait_state(FVM_StyxPcmAsync *queue, FVM_StyxPcmAsyncState state, size_t pending, int finished)
{
    unsigned i;
    for (i = 0; i < 2500; ++i)
    {
        FVM_StyxPcmAsyncStatus current;
        if (fvm_styxrpc_pcm_async_status(queue, &current) == FVM_OK &&
            current.state == state && current.pending_frames == pending && current.finished == finished)
        {
            return 1;
        }
        delay();
    }
    return 0;
}


/* EN: Validate all-or-nothing writes, owner memory reuse, bounded backlog,
 * error/stop retirement and no later writes. Do not equate ACK with playback.
 * RU: Проверить целостность записей, переиспользование буфера владельца,
 * ограниченную очередь, отказ/остановку и запрет последующих записей.
 * ACK не означает воспроизведение. */
static int exercise(StyxClient *client, int fail, int disconnect)
{
    FVM_StyxPcmAsync *wrong = NULL, *queue = NULL;
    FVM_MediaOutput output;
    FVM_MediaFrame frame = {0};
    short samples[8];
    unsigned i;
    int good = fvm_styxrpc_pcm_async_start(client, "audio", "audioctl", 44100, 1, &wrong) == FVM_OK &&
        wait_state(wrong, FVM_STYX_PCM_ASYNC_FAILED, 0, 1);
    fvm_styxrpc_pcm_async_destroy(wrong);
    good = good && fvm_styxrpc_pcm_async_start(client, "audio", "audioctl", 48000, 1, &queue) == FVM_OK &&
        fvm_styxrpc_pcm_async_output(queue, &output) == FVM_OK &&
        wait_state(queue, FVM_STYX_PCM_ASYNC_READY, 0, 0);
    for (i = 0; i < 8; ++i)
    {
        samples[i] = 0x1234;
    }
    frame.kind = FVM_MEDIA_AUDIO;
    frame.data = (const unsigned char *)samples;
    frame.size = sizeof(samples);
    frame.samples = 8;
    frame.sample_rate = 44100;
    frame.channels = 1;
    good = good && output.write(output.userdata, &frame) == FVM_INVALID_ARGUMENT;
    frame.sample_rate = 48000;
    good = good && output.write(output.userdata, &frame) == FVM_OK;
    memset(samples, 0, sizeof(samples));
    good = good && wait_state(queue, FVM_STYX_PCM_ASYNC_READY, 0, 0);
    if (fail)
    {
        good = good && output.write(output.userdata, &frame) == FVM_OK &&
            wait_state(queue, FVM_STYX_PCM_ASYNC_FAILED, 0, 1) &&
            output.write(output.userdata, &frame) == FVM_ERROR &&
            output.stop(output.userdata) == FVM_OK &&
            output.write(output.userdata, &frame) == FVM_ERROR;
    }
    else
    {
        for (i = 0; good && i < FVM_STYX_PCM_ASYNC_BLOCKS; ++i)
        {
            good = output.write(output.userdata, &frame) == FVM_OK;
        }
        good = good && wait_state(queue, FVM_STYX_PCM_ASYNC_READY, 8U * FVM_STYX_PCM_ASYNC_BLOCKS, 0) &&
            output.write(output.userdata, &frame) == FVM_NOT_FOUND;
        /* Give the independent provider time to enter its cancellable callback. */
        for (i = 0; i < 100; ++i)
        {
            delay();
        }
        if (disconnect)
        {
            styxclientshutdown(client);
            good = good && wait_state(queue, FVM_STYX_PCM_ASYNC_FAILED, 0, 1) &&
                output.write(output.userdata, &frame) == FVM_ERROR;
        }
        else
        {
            good = good && output.stop(output.userdata) == FVM_OK &&
                output.stop(output.userdata) == FVM_OK &&
                output.write(output.userdata, &frame) == FVM_NOT_FOUND &&
                wait_state(queue, FVM_STYX_PCM_ASYNC_STOPPED, 0, 1);
        }
    }
    styxclientshutdown(client);
    fvm_styxrpc_pcm_async_destroy(queue);
    return good;
}


/* EN: Attach actual StyxRPC fixture, check EOF cleanup and test status.
 * RU: Подключить реальную фикстуру StyxRPC, проверить cleanup и результат. */
int main(int argc, char **argv)
{
    int fd[2], status;
    int fail = argc == 2 && !strcmp(argv[1], "fail");
    int disconnect = argc == 2 && !strcmp(argv[1], "disconnect");
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fd))
    {
        return 1;
    }
    pid_t pid = fork();
    if (pid < 0)
    {
        close(fd[0]);
        close(fd[1]);
        return 1;
    }
    if (!pid)
    {
        close(fd[0]);
        _exit(serve(fd[1], fail) ? 0 : 1);
    }
    close(fd[1]);
    StyxClient *client = styxclientmountfd(fd[0], 1024, "playback-test", "", 2000, 8);
    int good = client && exercise(client, fail, disconnect);
    styxclientshutdown(client);
    styxclientfree(client);
    good = waitpid(pid, &status, 0) == pid && WIFEXITED(status) && !WEXITSTATUS(status) && good;
    if (!good)
    {
        fputs("Async PCM output contract failed\n", stderr);
    }
    return good ? 0 : 1;
}
