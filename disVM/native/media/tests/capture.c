/* Copyright (c) 2026 bhgv
 * EN: Validate the paired player's exact native reader over an independent PCM server.
 * RU: Проверить точный нативный читатель парного плеера через отдельный PCM-сервер.
 */
#define _POSIX_C_SOURCE 200809L /* Monotonic sleep and POSIX process API. */
#include "pcm_tree.h"
#include "player_pcm_capture.h"
#include "player_pcm_resample.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>


/* EN: One test delay; the finite polling budget is enforced by CTest too.
 * RU: Одна задержка теста; конечный бюджет дополнительно ограничен CTest. */
static void delay(void)
{
    struct timespec time = {0, 1000000L};
    nanosleep(&time, NULL);
}


/* EN: Exclusive source and observable lifecycle in the provider process.
 * RU: Эксклюзивный источник и наблюдаемый цикл жизни у провайдера. */
typedef struct CaptureFixture
{
    size_t remaining; /* Bytes left in this open generation. */
    size_t capacity;  /* Fresh bytes available at each successful open. */
    unsigned opened;  /* Number of accepted opens. */
    unsigned closed;  /* Number of completed closes. */
    int marker;       /* Write end of lifecycle observation pipe. */
    int bad;          /* Duplicate exclusive open or marker failure. */
    int long_retire;  /* Deliberately exceed client admission poll budget. */
} CaptureFixture;


/* EN: Adopt one fixture handle, accepting only the selected stereo capture.
 * Marker O precedes the second open reply to expose cancellation during Topen.
 * RU: Выдать handle фикстуры, только для выбранного стереозахвата. */
static int open_capture(void *state, unsigned direction, DvmPcmFormat format, void **out)
{
    CaptureFixture *fixture = state;
    if (direction != DVM_PCM_CAPTURE || format.rate != 48000 || format.channels != 2 ||
        fixture->opened != fixture->closed)
    {
        fixture->bad = 1;
        return 0;
    }
    ++fixture->opened;
    fixture->remaining = fixture->capacity;
    if (write(fixture->marker, "O", 1) != 1)
    {
        fixture->bad = 1;
    }
    if (fixture->opened == 2)
    {
        struct timespec time = {0, 100000000L};
        nanosleep(&time, NULL);
    }
    *out = state;
    return 1;
}


/* EN: Produce constant native wire S16 stereo (+3000,-1000), with optional
 * stall on the first read after six full blocks. Wait for exact cancellation.
 * RU: Выдать постоянный S16 stereo (+3000,-1000), при необходимости
 * остановиться после шести блоков. Дождаться отмены точного запроса. */
static int recv_capture(void *state, void *bytes, size_t count, DvmPcmCancel cancel, void *arg)
{
    unsigned char *samples = bytes;
    CaptureFixture *fixture = state;
    size_t i;
    if (fixture->remaining < count)
    {
        if (write(fixture->marker, "B", 1) != 1)
        {
            fixture->bad = 1;
        }
        while (!cancel(arg))
        {
            delay();
        }
        /* EN: Simulate the backend needing time to unwind after Tflush.
         * RU: Моделировать время завершения драйвера после Tflush. */
        {
            struct timespec time = {fixture->long_retire ? 2 : 0,
                fixture->long_retire ? 0 : 100000000L};
            nanosleep(&time, NULL);
        }
        return 0;
    }
    fixture->remaining -= count;
    for (i = 0; i < count; i += 4)
    {
        samples[i] = 0xb8;
        samples[i+1] = 0x0b;
        samples[i+2] = 0x18;
        samples[i+3] = 0xfc;
    }
    delay();
    return 1;
}


/* EN: Unused playback operation; must refuse the capture-only grant.
 * RU: Неиспользуемый вывод; отказ для ресурса только захвата. */
static int refuse_send(void *handle, const void *bytes, size_t count, DvmPcmCancel cancel, void *arg)
{
    (void)handle;
    (void)bytes;
    (void)count;
    (void)cancel;
    (void)arg;
    return 0;
}


/* EN: Delay exclusive release, then mark completion before Rclunk.
 * RU: Задержать освобождение устройства, отметить завершение до Rclunk. */
static void close_capture(void *handle)
{
    CaptureFixture *fixture = handle;
    struct timespec time = {0, 20000000L};
    nanosleep(&time, NULL);
    ++fixture->closed;
    if (write(fixture->marker, "C", 1) != 1)
    {
        fixture->bad = 1;
    }
}

static const DvmPcmDriver driver = {open_capture, recv_capture, refuse_send, close_capture}; /* Fixture. */


/* EN: Serve capture-only resource in a separate process until disconnect.
 * Stall after 6 blocks or supply enough data to overrun the owner queue.
 * RU: Отдельный процесс ресурса захвата до разрыва. Остановка после 6
 * блоков или достаточный объём для переполнения очереди владельца. */
static int serve(int fd, int marker, int overrun, int timeout)
{
    CaptureFixture fixture = {0};
    DvmPcmFormat format = {48000, 2};
    fixture.capacity = 480U * 4U * (overrun ? 64U : 6U);
    fixture.marker = marker;
    fixture.long_retire = timeout;
    DvmPcmTree *tree = dvm_pcm_tree_create(&driver, &fixture, DVM_PCM_CAPTURE, format);
    StyxRpcServer *server = dvm_pcm_tree_serve(tree,
        phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    if (!server)
    {
        dvm_pcm_tree_destroy(tree);
        return 0;
    }
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    dvm_pcm_tree_destroy(tree);
    return !fixture.bad && fixture.opened == fixture.closed &&
        fixture.closed == (overrun || timeout ? 1U : 3U);
}


/* EN: Verify exact count/values across variable block boundaries and
 * rejection without grid mutation. No transport is needed for this oracle.
 * RU: Проверить число/значения при переменных границах и отказ без изменения
 * сетки. Оракулу не нужен транспорт. */
static int grid_test(void)
{
    FVM_PairedMicGrid grid = {0};
    short stereo[] = {1000, -1000, 3000, 1000, -3000, -1000, 1000, 1000};
    short output[2];
    return fvm_paired_mic_convert(&grid, stereo, 1, 2, 4, 2, output, 2) == 0 &&
        grid.filled == 2 && grid.sum == 0 &&
        fvm_paired_mic_convert(&grid, stereo + 2, 3, 2, 4, 2, output, 1) == 0 &&
        grid.filled == 2 && grid.sum == 0 &&
        fvm_paired_mic_convert(&grid, stereo + 2, 3, 2, 4, 2, output, 2) == 2 &&
        output[0] == 1000 && output[1] == -500 && !grid.filled && !grid.sum;
}


/* EN: Wait boundedly for worker completion without calling transport.
 * RU: Ограниченно ожидать завершения потока без транспортного вызова. */
static int finished(FVM_PairedMicWorker *worker)
{
    unsigned i;
    for (i = 0; i < 2500 && !fvm_paired_mic_finished(worker); ++i)
    {
        delay();
    }
    return fvm_paired_mic_finished(worker);
}


/* EN: Observe a provider marker without waiting after worker completion.
 * For Topen only, wait at most 2500 ms to catch the in-flight admission.
 * RU: После завершения worker читать метку без ожидания. Только для Topen
 * ждать до 2500 мс, чтобы отменить ещё не завершённый допуск. */
static int marker_is(int fd, char expected, unsigned attempts)
{
    while (attempts--)
    {
        char got;
        ssize_t n = read(fd, &got, 1);
        if (n == 1)
        {
            return got == expected;
        }
        if (n != -1 || (errno != EAGAIN && errno != EINTR))
        {
            return 0;
        }
        if (attempts)
        {
            delay();
        }
    }
    return 0;
}


/* EN: Receive six complete blocks and compare their exact mono clock/values.
 * RU: Получить шесть целых блоков, проверить точную частоту и mono-значения. */
static int six_blocks(FVM_PairedMicWorker *worker, unsigned rate)
{
    unsigned blocks = 0;
    unsigned samples = 0;
    unsigned i;
    for (i = 0; i < 2500 && blocks < 6; ++i)
    {
        FVM_PairedMicBlock block;
        int received = fvm_paired_mic_recv(worker, &block);
        if (received < 0)
        {
            return 0;
        }
        if (!received)
        {
            delay();
        }
        else
        {
            size_t j;
            ++blocks;
            samples += (unsigned)block.count;
            for (j = 0; j < block.count; ++j)
            {
                if (block.samples[j] != 1000)
                {
                    return 0;
                }
            }
        }
    }
    return blocks == 6 && samples == 6U * rate / 100U;
}


/* EN: Close a blocked reader, require its exclusive handle released before
 * the next device admission, and restart on the same connection. Cancel a
 * racing second Topen too; no deferred client-side cleanup after that open.
 * RU: Закрыть блокированный читатель, требовать освобождение handle до
 * следующего допуска и открыть снова на том же соединении. Отменить
 * и второй Topen во время его выполнения; без отложенного client cleanup. */
static int capture_test(StyxClient *client, int marker, int overrun, int timeout)
{
    FVM_PairedMicSource source = {"audio", "audioctl", 44100, 2};
    FVM_PairedMicBlock block;
    FVM_PairedMicWorker *worker = fvm_paired_mic_start(client, &source, 11025);
    int good = worker && finished(worker) && fvm_paired_mic_recv(worker, &block) == -1;
    fvm_paired_mic_destroy(worker);
    source.rate = 48000;
    worker = fvm_paired_mic_start(client, &source, 11025);
    if (!worker)
    {
        return 0;
    }
    good = good && marker_is(marker, 'O', 2500);
    if (overrun)
    {
        good = good && finished(worker) && fvm_paired_mic_recv(worker, &block) == -1 &&
            marker_is(marker, 'C', 2500);
    }
    else
    {
        good = good && six_blocks(worker, 11025) && marker_is(marker, 'B', 2500);
        fvm_paired_mic_stop(worker);
        good = finished(worker) && fvm_paired_mic_recv(worker, &block) == -1 && good;
        fvm_paired_mic_destroy(worker);
        worker = fvm_paired_mic_start(client, &source, 22050);
        if (timeout)
        {
            /* EN: A still-retiring provider must not receive a second Topen.
             * RU: Ещё завершающемуся провайдеру не передавать второй Topen. */
            good = good && worker && finished(worker) && fvm_paired_mic_recv(worker, &block) == -1;
            fvm_paired_mic_destroy(worker);
            good = good && marker_is(marker, 'C', 2500);
            return good;
        }
        good = good && worker && marker_is(marker, 'C', 2500) && marker_is(marker, 'O', 2500);
        fvm_paired_mic_stop(worker);
        good = good && finished(worker) && fvm_paired_mic_recv(worker, &block) == -1 &&
            marker_is(marker, 'C', 1);
        fvm_paired_mic_destroy(worker);
        worker = fvm_paired_mic_start(client, &source, 22050);
        good = good && worker && marker_is(marker, 'O', 2500) &&
            six_blocks(worker, 22050) && marker_is(marker, 'B', 2500);
        fvm_paired_mic_stop(worker);
        good = good && finished(worker) && fvm_paired_mic_recv(worker, &block) == -1 &&
            marker_is(marker, 'C', 2500);
    }
    styxclientshutdown(client);
    fvm_paired_mic_destroy(worker);
    return good;
}


/* EN: Attach independent provider to real Styx client; exercise one mode.
 * RU: Подключить отдельный провайдер к реальному Styx-клиенту; один режим. */
int main(int argc, char **argv)
{
    int fd[2], markers[2], status;
    int overrun = argc == 2 && !strcmp(argv[1], "overrun");
    int timeout = argc == 2 && !strcmp(argv[1], "timeout");
    if (argc != 1 && !overrun && !timeout)
    {
        return 2;
    }
    if (!grid_test() || socketpair(AF_UNIX, SOCK_STREAM, 0, fd) ||
        pipe(markers) || fcntl(markers[0], F_SETFL, O_NONBLOCK) < 0)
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
        close(markers[0]);
        _exit(serve(fd[1], markers[1], overrun, timeout) ? 0 : 1);
    }
    close(fd[1]);
    close(markers[1]);
    StyxClient *client = styxclientmountfd(fd[0], 1024, "capture-test", "", 2000, 8);
    int good = client && capture_test(client, markers[0], overrun, timeout);
    styxclientshutdown(client);
    styxclientfree(client);
    good = waitpid(pid, &status, 0) == pid && WIFEXITED(status) && !WEXITSTATUS(status) && good;
    close(markers[0]);
    if (!good)
    {
        fputs("Paired microphone transport contract failed\n", stderr);
    }
    return good ? 0 : 1;
}
