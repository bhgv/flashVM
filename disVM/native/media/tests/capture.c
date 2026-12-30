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
#include <stdlib.h>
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


/* EN: Adopt one fixture handle, accepting only the selected stereo capture.
 * RU: Выдать handle фикстуры, только для выбранного стереозахвата. */
static int open_capture(void *state, unsigned direction, DvmPcmFormat format, void **out)
{
    if (direction != DVM_PCM_CAPTURE || format.rate != 48000 || format.channels != 2)
    {
        return 0;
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
    size_t *remaining = state;
    size_t i;
    if (*remaining < count)
    {
        while (!cancel(arg))
        {
            delay();
        }
        return 0;
    }
    *remaining -= count;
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


/* EN: No allocated fixture state per handle.
 * RU: У handle нет выделенного состояния фикстуры. */
static void close_capture(void *handle)
{
    (void)handle;
}

static const DvmPcmDriver driver = {open_capture, recv_capture, refuse_send, close_capture}; /* Fixture. */


/* EN: Serve capture-only resource in a separate process until disconnect.
 * Stall after 6 blocks or supply enough data to overrun the owner queue.
 * RU: Отдельный процесс ресурса захвата до разрыва. Остановка после 6
 * блоков или достаточный объём для переполнения очереди владельца. */
static int serve(int fd, int overrun)
{
    size_t remaining = 480U * 4U * (overrun ? 64U : 6U);
    DvmPcmFormat format = {48000, 2};
    DvmPcmTree *tree = dvm_pcm_tree_create(&driver, &remaining, DVM_PCM_CAPTURE, format);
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
    return 1;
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


/* EN: Verify fractional conversion, nonblocking polling, pending-read
 * cancellation, terminal overrun and exact format refusals.
 * RU: Проверить дробную конвертацию, неблокирующий опрос, отмену чтения,
 * терминальное переполнение и отказ несовпадающего формата. */
static int capture_test(StyxClient *client, int overrun)
{
    FVM_PairedMicSource source = {"audio", "audioctl", 44100, 2};
    FVM_PairedMicBlock block;
    FVM_PairedMicWorker *worker = fvm_paired_mic_start(client, &source, 11025);
    int good = worker && finished(worker) && fvm_paired_mic_recv(worker, &block) == -1;
    unsigned blocks = 0;
    unsigned samples = 0;
    unsigned i;
    fvm_paired_mic_destroy(worker);
    source.rate = 48000;
    worker = fvm_paired_mic_start(client, &source, 11025);
    if (!worker)
    {
        return 0;
    }
    if (overrun)
    {
        good = good && finished(worker) && fvm_paired_mic_recv(worker, &block) == -1;
    }
    else
    {
        for (i = 0; good && i < 2500 && blocks < 6; ++i)
        {
            int received = fvm_paired_mic_recv(worker, &block);
            if (received < 0)
            {
                good = 0;
            }
            else if (!received)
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
                        good = 0;
                    }
                }
            }
        }
        good = good && blocks == 6 && samples == 661;
        fvm_paired_mic_stop(worker);
        good = finished(worker) && fvm_paired_mic_recv(worker, &block) == -1 && good;
    }
    styxclientshutdown(client);
    fvm_paired_mic_destroy(worker);
    return good;
}


/* EN: Attach independent provider to real Styx client; exercise one mode.
 * RU: Подключить отдельный провайдер к реальному Styx-клиенту; один режим. */
int main(int argc, char **argv)
{
    int fd[2], status;
    int overrun = argc == 2;
    (void)argv;
    if (!grid_test() || socketpair(AF_UNIX, SOCK_STREAM, 0, fd))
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
        _exit(serve(fd[1], overrun) ? 0 : 1);
    }
    close(fd[1]);
    StyxClient *client = styxclientmountfd(fd[0], 1024, "capture-test", "", 2000, 8);
    int good = client && capture_test(client, overrun);
    styxclientshutdown(client);
    styxclientfree(client);
    good = waitpid(pid, &status, 0) == pid && WIFEXITED(status) && !WEXITSTATUS(status) && good;
    if (!good)
    {
        fputs("Paired microphone transport contract failed\n", stderr);
    }
    return good ? 0 : 1;
}
