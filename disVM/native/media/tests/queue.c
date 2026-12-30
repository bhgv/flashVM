/* Copyright (c) 2026 bhgv
 * EN: DQP1 protocol, two independent fids and exact FlashVM adapter on real wire.
 * RU: Протокол DQP1, два независимых fid и точный адаптер FlashVM по протоколу.
 */
#include "fake.h"
#include "pcm_tree.h"
#include "pcm_queue_fid.h"
#include "flashvm/styxrpc_pcm_queue.h"
#include "styxrpc/pcm_queue.h"
#include "styxrpc/vfs_client.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#define CHECK(phase, expression) ((expression) ? 1 : (fprintf(stderr, "queue phase %d failed\n", phase), 0))

/* EN: Companion test shares this exact provider fixture.
 * RU: Дополнительный тест использует тот же провайдер. */
int test_queue_worker(StyxClient *c, int mode);

typedef struct Queue
{
    size_t pending;
    int paused;
} Queue;

/* EN: A deterministic queue that never drains itself.
 * RU: Детерминированная очередь без самопроизвольного опустошения. */
static int open_queue(void *state, DvmPcmFormat format, void **out)
{
    Queue *q = calloc(1, sizeof(*q));
    (void)state;
    if (!q || format.rate != 48000 || format.channels != 2)
    {
        free(q);
        return 0;
    }
    q->paused = 1;
    *out = q;
    return 1;
}

static int info(void *handle, size_t *queued, size_t *capacity, int *paused)
{
    Queue *q = handle;
    *queued = q->pending;
    *capacity = 4096;
    *paused = q->paused;
    return 1;
}

static int submit(void *handle, const void *bytes, size_t n)
{
    Queue *q = handle;
    const unsigned char *p = bytes;
    size_t i;
    if (n % 4 || n > 4096 - q->pending)
    {
        return 0;
    }
    for (i = 0; i < n; ++i)
    {
        if (p[i] != (unsigned char)i)
        {
            return 0;
        }
    }
    q->pending += n;
    return 1;
}

static int pause_queue(void *handle, int paused)
{
    Queue *q = handle;
    q->paused = paused;
    return 1;
}

static int clear_queue(void *handle)
{
    Queue *q = handle;
    q->pending = 0;
    return 1;
}

static const DvmPcmQueueDriver driver = {open_queue, info, submit, pause_queue, clear_queue, free};

/* EN: Mount the selected tree on the delegated descriptor.
 * RU: Смонтировать выбранное дерево на выданном дескрипторе. */
static int serve_peer(int fd, int queued)
{
    FakePcm fake = {0};
    DvmPcmFormat format = {48000, 2};
    DvmPcmTree *tree = dvm_pcm_tree_create_queued(&fake_pcm, &fake,
        DVM_PCM_PLAYBACK, format, queued ? &driver : NULL);
    StyxRpcServer *s = dvm_pcm_tree_serve(tree, phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    if (!s)
    {
        dvm_pcm_tree_destroy(tree);
        return 1;
    }
    while (styxrpc_server_step(s))
    {
    }
    styxrpc_server_destroy(s);
    dvm_pcm_tree_destroy(tree);
    return 0;
}

/* EN: Check complete status from fragmented reads.
 * RU: Проверить полный статус по фрагментированным чтениям. */
static int status(StyxRpcVfsFile *f, StyxRpcPcmQueueStatus *s)
{
    unsigned char bytes[40];
    size_t used = 0;
    return styxrpc_vfs_file_read(f, 0, bytes, 7, &used) == STYXRPC_IO_OK && used == 7 &&
        styxrpc_vfs_file_read(f, 7, bytes + 7, 33, &used) == STYXRPC_IO_OK && used == 33 &&
        styxrpc_pcm_queue_decode(bytes, sizeof(bytes), s);
}

/* EN: Exercise count/offset checks, no premature native effect and refusal.
 * RU: Проверить размеры/смещения, отсутствие преждевременного эффекта и отказ. */
static int inspect(StyxClient *c)
{
    StyxRpcVfsFile *f = NULL, *denied = NULL;
    FVM_StyxPcmQueue *q = NULL;
    FVM_StyxPcmQueueInfo qi;
    StyxRpcPcmQueueStatus s;
    unsigned char bytes[4096], one = 1;
    short samples[2048];
    size_t used = 0;
    for (size_t i = 0; i < sizeof(bytes); ++i)
    {
        bytes[i] = (unsigned char)i;
    }
    for (size_t i = 0; i < sizeof(samples)/sizeof(*samples); ++i)
    {
        unsigned v = bytes[2*i] | ((unsigned)bytes[2*i+1] << 8);
        samples[i] = (short)(v >= 32768U ? (long)v - 65536L : (long)v);
    }
    int good = CHECK(1, (c && styxrpc_vfs_open(c, "audioqueue", STYXRPC_FILE_READ, &denied) != STYXRPC_IO_OK)) &&
        CHECK(2, (styxrpc_vfs_open(c, "audioqueue", STYXRPC_FILE_WRITE, &denied) != STYXRPC_IO_OK)) &&
        CHECK(3, (styxrpc_vfs_open(c, "audioqueue", STYXRPC_FILE_RDWR, &f) == STYXRPC_IO_OK)) &&
        CHECK(4, (fvm_styxrpc_pcm_queue_open(c, "audioqueue", 48000, 2, NULL, NULL, &q) == FVM_OK)) &&
        CHECK(5, (status(f, &s) && s.flags == 1 && !s.queued_frames && !s.staged_bytes)) &&
        CHECK(6, (styxrpc_vfs_file_read(f, 10, bytes, 1, &used) != STYXRPC_IO_OK)) &&
        CHECK(7, (styxrpc_vfs_file_write(f, 0, bytes, 1, &used) == STYXRPC_IO_OK && used == 1)) &&
        CHECK(8, (styxrpc_vfs_file_write(f, 1, bytes+1, 4095, &used) == STYXRPC_IO_OK && used == 4095)) &&
        CHECK(9, (status(f, &s) && s.position == 4096 && s.staged_bytes == 4096 && !s.queued_frames)) &&
        CHECK(10, (styxrpc_vfs_file_write(f, STYXRPC_PCM_QUEUE_COMMIT, &one, 1, &used) == STYXRPC_IO_OK && used == 1)) &&
        CHECK(11, (status(f, &s) && s.queued_frames == 1024 && !s.staged_bytes)) &&
        CHECK(12, (styxrpc_vfs_file_write(f, 4096, bytes, 4, &used) == STYXRPC_IO_OK && used == 4)) &&
        CHECK(13, (styxrpc_vfs_file_write(f, STYXRPC_PCM_QUEUE_COMMIT, &one, 1, &used) == STYXRPC_IO_OK && used == 0)) &&
        CHECK(14, (status(f, &s) && s.queued_frames == 1024 && s.staged_bytes == 4)) &&
        CHECK(15, (fvm_styxrpc_pcm_queue_status(q, &qi) == FVM_OK && !qi.queued_frames && qi.paused)) &&
        CHECK(16, (fvm_styxrpc_pcm_queue_send(q, samples, 1024) == FVM_OK)) &&
        CHECK(17, (fvm_styxrpc_pcm_queue_send(q, samples, 1) == FVM_NOT_FOUND)) &&
        CHECK(18, (fvm_styxrpc_pcm_queue_status(q, &qi) == FVM_OK && qi.queued_frames == 1024)) &&
        CHECK(19, (fvm_styxrpc_pcm_queue_pause(q, 0) == FVM_OK)) &&
        CHECK(20, (fvm_styxrpc_pcm_queue_status(q, &qi) == FVM_OK && !qi.paused)) &&
        CHECK(21, (fvm_styxrpc_pcm_queue_clear(q) == FVM_OK && fvm_styxrpc_pcm_queue_pause(q, 1) == FVM_OK)) &&
        CHECK(22, (status(f, &s) && s.flags == 1 && s.staged_bytes == 4 && s.queued_frames == 1024)) &&
        CHECK(23, (styxrpc_vfs_file_write(f, STYXRPC_PCM_QUEUE_CLEAR, &one, 1, &used) == STYXRPC_IO_OK && used == 1)) &&
        CHECK(24, (status(f, &s) && !s.queued_frames && !s.staged_bytes && s.position == 4100)) &&
        CHECK(25, (fvm_styxrpc_pcm_queue_status(q, &qi) == FVM_OK && qi.paused && !qi.queued_frames));
    fvm_styxrpc_pcm_queue_close(q);
    styxrpc_vfs_close(f, 0);
    styxrpc_vfs_close(denied, 0);
    return good;
}

/* EN: Invalid snapshots must leave the caller's structure unchanged.
 * RU: Неверные снимки не должны менять структуру вызывающего. */
static int codec(void)
{
    StyxRpcPcmQueueStatus a = {48000, 2, 1, 1024, 17, 3, 5}, b = {0};
    unsigned char wire[40];
    if (!styxrpc_pcm_queue_encode(&a, wire, sizeof(wire)) ||
        memcmp(wire, "DQP1", 4) || wire[4] != 128 || wire[5] != 187 ||
        !styxrpc_pcm_queue_decode(wire, sizeof(wire), &b) || b.position != 5 || b.queued_frames != 17)
    {
        return 0;
    }
    wire[28] = 1;
    if (styxrpc_pcm_queue_decode(wire, sizeof(wire), &b) || b.position != 5)
    {
        return 0;
    }
    wire[28] = 0;
    wire[12] = 2;
    return !styxrpc_pcm_queue_decode(wire, sizeof(wire), &b) &&
        !styxrpc_pcm_queue_decode(wire, 39, &b) && b.flags == 1;
}

/* EN: A failed native submission immediately retires even an open fid.
 * RU: Неудачная нативная запись немедленно прекращает даже открытый fid. */
static int failure(void)
{
    DvmPcmFormat format = {48000, 2};
    DvmPcmQueueFid *f = dvm_pcm_queue_fid_open(&driver, NULL, format);
    unsigned char bytes[40] = {255}, one = 1;
    size_t n = 0;
    int good = f && dvm_pcm_queue_fid_write(f, 0, bytes, 1, &n, NULL, NULL) && n == 1 &&
        !dvm_pcm_queue_fid_write(f, STYXRPC_PCM_QUEUE_COMMIT, &one, 1, &n, NULL, NULL) && !n &&
        !dvm_pcm_queue_fid_write(f, 0, bytes, 1, &n, NULL, NULL) && !n &&
        dvm_pcm_queue_fid_write(f, 1, bytes + 1, 3, &n, NULL, NULL) && n == 3 &&
        !dvm_pcm_queue_fid_write(f, STYXRPC_PCM_QUEUE_COMMIT, &one, 1, &n, NULL, NULL) && !n &&
        !dvm_pcm_queue_fid_read(f, 0, bytes, sizeof(bytes), &n, NULL, NULL) && !n;
    dvm_pcm_queue_fid_close(f);
    return good;
}

/* EN: Cancel at the second poll, after the native command effect.
 * RU: Отменить на втором опросе, после эффекта нативной команды. */
static int stop_after_effect(void *state)
{
    unsigned *polls = state;
    ++*polls;
    return *polls == 2;
}

/* EN: Cancellation invalidates the device and destroys the staged transaction.
 * RU: Отмена прекращает устройство и уничтожает накопленную транзакцию. */
static int cancelled_commit(void)
{
    DvmPcmFormat format = {48000, 2};
    DvmPcmQueueFid *f = dvm_pcm_queue_fid_open(&driver, NULL, format);
    unsigned char bytes[40] = {0, 1, 2, 3}, one = 1;
    unsigned polls = 0;
    size_t n = 0;
    int good = f && dvm_pcm_queue_fid_write(f, 0, bytes, 4, &n, NULL, NULL) && n == 4 &&
        !dvm_pcm_queue_fid_write(f, STYXRPC_PCM_QUEUE_COMMIT, &one, 1, &n, stop_after_effect, &polls) &&
        !n && polls == 2 && !dvm_pcm_queue_fid_read(f, 0, bytes, sizeof(bytes), &n, NULL, NULL) && !n;
    dvm_pcm_queue_fid_close(f);
    return good;
}

/* EN: Never publish a queue under capture-only grants or incomplete callbacks.
 * RU: Не публиковать очередь при правах только захвата либо неполных callback. */
static int grants(void)
{
    DvmPcmFormat format = {48000, 2};
    DvmPcmQueueDriver incomplete = driver;
    incomplete.pause = NULL;
    DvmPcmTree *a = dvm_pcm_tree_create_queued(&fake_pcm, NULL, DVM_PCM_CAPTURE, format, &driver);
    DvmPcmTree *b = dvm_pcm_tree_create_queued(&fake_pcm, NULL, DVM_PCM_PLAYBACK, format, &incomplete);
    int good = !a && !b;
    dvm_pcm_tree_destroy(a);
    dvm_pcm_tree_destroy(b);
    return good;
}

/* EN: Run the wire test or host the fixture for the actual Limbo mount.
 * RU: Запустить тест протокола либо fixture для настоящего маунта Limbo. */
int main(int argc, char **argv)
{
    int worker = argc == 2 && !strcmp(argv[1], "worker");
    int fail = argc == 2 && !strcmp(argv[1], "worker-fail");
    int disconnect = argc == 2 && !strcmp(argv[1], "worker-disconnect");
    int legacy = argc == 2 && !strcmp(argv[1], "legacy");
    if (argc == 2 && !worker && !fail && !disconnect && !legacy)
    {
        return serve_peer(atoi(argv[1]), 1);
    }
    int fd[2], code;
    if (!codec() || !failure() || !cancelled_commit() || !grants() || socketpair(AF_UNIX, SOCK_STREAM, 0, fd))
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
        _exit(serve_peer(fd[1], !legacy));
    }
    close(fd[1]);
    StyxClient *c = styxclientmountfd(fd[0], 1024, "queue-test", "", 2000, 8);
    FVM_StyxPcmQueue *q = NULL;
    int good = legacy ? c && fvm_styxrpc_pcm_queue_open(c, "audioqueue", 48000, 2,
        NULL, NULL, &q) != FVM_OK && !q :
        (worker || fail || disconnect ? test_queue_worker(c, disconnect ? 2 : fail) : inspect(c));
    fvm_styxrpc_pcm_queue_close(q);
    styxclientshutdown(c);
    styxclientfree(c);
    good = waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code) && good;
    if (!good)
    {
        fputs("DQP1 queue contract failed\n", stderr);
    }
    return good ? 0 : 1;
}
