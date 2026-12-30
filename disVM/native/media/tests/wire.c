/* Copyright (c) 2026 bhgv
 * EN: Real StyxRPC socketpair, ordinary file client and PCM provider.
 * RU: Реальная пара сокетов StyxRPC, обычный клиент файлов и PCM-провайдер.
 */
#include "fake.h"
#include "flashvm/styxrpc_pcm.h"
#include "pcm_tree.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include "styxrpc/vfs_client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>


/* EN: Serve the explicit grant until the peer disconnects. Check backend
 * byte counts, successful closes and cancellation after all workers join.
 * RU: Обслужить выданные права до обрыва. Проверить счётчики драйвера,
 * закрытия и отмену после завершения всех рабочих потоков. */
static int serve_peer(int fd, int cancel_capture)
{
    FakePcm fake = {0};
    fake.cancel_capture = (unsigned)cancel_capture;
    DvmPcmFormat format = {48000, 2};
    DvmPcmTree *tree = dvm_pcm_tree_create(&fake_pcm, &fake,
        DVM_PCM_CAPTURE | DVM_PCM_PLAYBACK, format);
    StyxRpcServer *server = dvm_pcm_tree_serve(tree,
        phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    if (!server)
    {
        dvm_pcm_tree_destroy(tree);
        return 1;
    }
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    dvm_pcm_tree_destroy(tree);
    return fake.opened == 2 && fake.closed == 2 &&
        fake.read_bytes == 10000 && fake.written_bytes == 10000 && fake.cancelled == (unsigned)cancel_capture ? 0 : 1;
}


/* EN: Stop the caller after a wall-time budget; starts before request.
 * RU: Остановить клиента после интервала времени; начало до запроса. */
static int until_stop(void *state)
{
    struct timespec now;
    struct timespec *start = state;
    if (clock_gettime(CLOCK_MONOTONIC, &now))
    {
        return 1;
    }
    return (now.tv_sec - start->tv_sec) * 1000L +
        (now.tv_nsec - start->tv_nsec) / 1000000L >= 200L;
}


/* EN: Verify two independent fids and odd offsets over real wire messages,
 * metadata, wrong mode refusal, stale offset and cancellable capture.
 * RU: Проверить два независимых fid и нечётные смещения по протоколу,
 * метаданные, отказ неверного режима и смещения, отмену захвата. */
static int inspect(StyxClient *client)
{
    unsigned char samples[10000];
    char ctl[128] = {0};
    size_t used = 0;
    StyxRpcVfsFile *input = NULL;
    StyxRpcVfsFile *output = NULL;
    StyxRpcVfsFile *denied = NULL;
    int good = client && styxrpc_vfs_read_at(client, "audioctl", 0, ctl, sizeof(ctl) - 1, &used) ==
        STYXRPC_IO_OK && strstr(ctl, "rate 48000\nbits 16\nchans 2\n") &&
        styxrpc_vfs_open(client, "audioctl", STYXRPC_FILE_WRITE, &denied) != STYXRPC_IO_OK &&
        styxrpc_vfs_open(client, "audio", STYXRPC_FILE_RDWR, &denied) != STYXRPC_IO_OK &&
        styxrpc_vfs_open(client, "audio", STYXRPC_FILE_READ, &input) == STYXRPC_IO_OK &&
        styxrpc_vfs_open(client, "audio", STYXRPC_FILE_WRITE, &output) == STYXRPC_IO_OK;
    good = good && styxrpc_vfs_file_read(input, 0, samples, 3, &used) == STYXRPC_IO_OK && used == 3 &&
        styxrpc_vfs_file_read(input, 3, samples + 3, sizeof(samples) - 3, &used) == STYXRPC_IO_OK &&
        used == sizeof(samples) - 3;
    for (size_t i = 0; good && i < sizeof(samples); ++i)
    {
        good = samples[i] == (unsigned char)i;
    }
    good = good && styxrpc_vfs_file_write(output, 0, samples, 1, &used) == STYXRPC_IO_OK && used == 1 &&
        styxrpc_vfs_file_write(output, 1, samples + 1, sizeof(samples) - 1, &used) == STYXRPC_IO_OK &&
        used == sizeof(samples) - 1 &&
        styxrpc_vfs_file_write(output, 0, samples, 1, &used) != STYXRPC_IO_OK && used == 0;
    struct timespec start;
    good = good && !clock_gettime(CLOCK_MONOTONIC, &start) &&
        styxrpc_vfs_file_read_until(input, sizeof(samples), samples, 4, &used, until_stop, &start) ==
        STYXRPC_IO_CANCELLED && used == 0;
    /* The canceled capture must not stall independent metadata. */
    good = good && styxrpc_vfs_read_at(client, "audioctl", 0, ctl, sizeof(ctl) - 1, &used) ==
        STYXRPC_IO_OK && used > 0;
    styxrpc_vfs_close(input, 0);
    styxrpc_vfs_close(output, 0);
    styxrpc_vfs_close(denied, 0);
    return good;
}


/* EN: Caller-owned cancellation budget armed only for the final request.
 * RU: Бюджет отмены вызывающего, включаемый только для последнего запроса. */
typedef struct AdapterStop
{
    int armed;            /* Nonzero when final request starts. */
    struct timespec start; /* Monotonic beginning of its budget. */
} AdapterStop;


/* EN: Poll the armed budget from the calling I/O thread.
 * RU: Опросить установленный бюджет из вызывающего I/O-потока. */
static int adapter_stop(void *state)
{
    AdapterStop *stop = state;
    return stop->armed && until_stop(&stop->start);
}


/* EN: Exercise the exact FlashVM adapter source, including metadata refusal,
 * native-endian interleaved frames, existing output callbacks and retirement.
 * RU: Проверить точный исходник адаптера FlashVM: отказ метаданных,
 * чередующиеся native-endian кадры, callback вывода и прекращение потока. */
static int inspect_adapter(StyxClient *client)
{
    FVM_StyxPcm *input = NULL;
    FVM_StyxPcm *output = NULL;
    FVM_StyxPcm *denied = NULL;
    FVM_MediaFrame frame;
    FVM_MediaOutput bridge;
    AdapterStop stop = {0};
    short samples[5000];
    int good = client && fvm_styxrpc_pcm_open(client, "audio", "audioctl", FVM_STYX_PCM_CAPTURE,
        44100, 2, NULL, NULL, &denied) == FVM_UNSUPPORTED && !denied &&
        fvm_styxrpc_pcm_open(client, "absent", "audioctl", FVM_STYX_PCM_CAPTURE,
            48000, 2, NULL, NULL, &denied) != FVM_OK && !denied &&
        fvm_styxrpc_pcm_open(client, "audio", "audioctl", FVM_STYX_PCM_CAPTURE,
            48000, 2, adapter_stop, &stop, &input) == FVM_OK &&
        fvm_styxrpc_pcm_open(client, "audio", "audioctl", FVM_STYX_PCM_PLAYBACK,
            48000, 2, NULL, NULL, &output) == FVM_OK &&
        fvm_styxrpc_pcm_output(output, &bridge) == FVM_OK &&
        fvm_styxrpc_pcm_recv(input, 2500, samples, 5000, &frame) == FVM_OK &&
        frame.samples == 2500 && frame.size == 10000 && !frame.has_timestamp;
    for (size_t i = 0; good && i < 5000; ++i)
    {
        unsigned value = (unsigned char)(i*2U) | ((unsigned)(unsigned char)(i*2U+1U) << 8);
        good = samples[i] == (short)(value >= 32768U ? (long)value - 65536L : (long)value);
    }
    if (good)
    {
        FVM_MediaFrame invalid = frame;
        invalid.sample_rate = 44100;
        good = bridge.write(bridge.userdata, &invalid) == FVM_INVALID_ARGUMENT &&
            bridge.write(bridge.userdata, &frame) == FVM_OK &&
            bridge.stop(bridge.userdata) == FVM_OK &&
            bridge.stop(bridge.userdata) == FVM_OK &&
            bridge.write(bridge.userdata, &frame) == FVM_NOT_FOUND;
    }
    if (good && !clock_gettime(CLOCK_MONOTONIC, &stop.start))
    {
        stop.armed = 1;
        good = fvm_styxrpc_pcm_recv(input, 1, samples, 5000, &frame) == FVM_ERROR &&
            !frame.data && fvm_styxrpc_pcm_recv(input, 1, samples, 5000, &frame) == FVM_NOT_FOUND;
    }
    else
    {
        good = 0;
    }
    fvm_styxrpc_pcm_close(denied);
    fvm_styxrpc_pcm_close(input);
    fvm_styxrpc_pcm_close(output);
    return good;
}


/* EN: Spawn an independent provider process and attach a real Styx client.
 * RU: Запустить отдельный процесс провайдера и подключить реальный Styx-клиент. */
int main(int argc, char **argv)
{
    int adapter = argc == 2 && !strcmp(argv[1], "adapter");
    if (argc == 2 && !adapter)
    {
        return serve_peer(atoi(argv[1]), 0);
    }
    if (argc != 1 && !adapter)
    {
        return 2;
    }
    int fd[2];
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
        _exit(serve_peer(fd[1], 1));
    }
    close(fd[1]);
    StyxClient *client = styxclientmountfd(fd[0], 1024, "pcm-test", "", 2000, 8);
    int good = adapter ? inspect_adapter(client) : inspect(client);
    styxclientshutdown(client);
    styxclientfree(client);
    int status;
    good = waitpid(pid, &status, 0) == pid && WIFEXITED(status) && !WEXITSTATUS(status) && good;
    if (!good)
    {
        fputs("PCM Styx wire contract failed\n", stderr);
    }
    return good ? 0 : 1;
}
