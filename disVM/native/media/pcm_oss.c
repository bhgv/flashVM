/* Copyright (c) 2026 bhgv
 * EN: Per-open nonblocking Linux OSS PCM driver using the public OSS ioctls.
 * Device selection and format negotiation follow the Inferno OSS device
 * interface; see README.md for the audited upstream revision.
 * RU: Неблокирующий PCM-драйвер Linux OSS на открытие, через открытый API OSS.
 * Выбор устройства и согласование формата по интерфейсу Inferno OSS;
 * закреплённая исходная ревизия указана в README.md.
 */
#include "pcm_oss.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/soundcard.h>
#include <unistd.h>


/* EN: Open the delegated device path for one direction. Require the exact
 * requested format, and leave the descriptor nonblocking. Publish an owned
 * descriptor on success; close on any negotiation failure.
 * RU: Открыть выданный путь для одного направления. Требовать точный
 * формат, оставить fd неблокирующим. Выдать fd при успехе, иначе закрыть. */
static int oss_open(void *state, unsigned direction, DvmPcmFormat format, void **handle)
{
    if (!state)
    {
        return 0;
    }
    int flags = direction == DVM_PCM_CAPTURE ? O_RDONLY : O_WRONLY;
    int fd = open((const char *)state, flags | O_NONBLOCK);
    if (fd < 0)
    {
        return 0;
    }
    int encoding = AFMT_S16_LE;
    int channels = (int)format.channels;
    int rate = (int)format.rate;
    int *owned = malloc(sizeof(*owned));
    if (!owned || ioctl(fd, SNDCTL_DSP_SETFMT, &encoding) < 0 || encoding != AFMT_S16_LE ||
        ioctl(fd, SNDCTL_DSP_CHANNELS, &channels) < 0 || channels != (int)format.channels ||
        ioctl(fd, SNDCTL_DSP_SPEED, &rate) < 0 || rate != (int)format.rate)
    {
        close(fd);
        free(owned);
        return 0;
    }
    *owned = fd;
    *handle = owned;
    return 1;
}


/* EN: Transfer one complete block through a nonblocking fd. Exactly advance
 * by actual partial transfers. Poll with a short cancellation budget; return
 * failure on hard error, disconnect or cancel (effects may be partial).
 * RU: Передать полный блок через неблокирующий fd с точным продвижением.
 * Опрос с коротким интервалом отмены; ошибка при сбое, обрыве или отмене
 * (эффект может быть частичным). */
static int transfer(int fd, void *recv_bytes, const void *send_bytes, size_t count,
    DvmPcmCancel cancel, void *state)
{
    size_t done = 0;
    while (done < count)
    {
        if (cancel && cancel(state))
        {
            return 0;
        }
        ssize_t used = recv_bytes ?
            read(fd, (unsigned char *)recv_bytes + done, count - done) :
            write(fd, (const unsigned char *)send_bytes + done, count - done);
        if (used > 0)
        {
            done += (size_t)used;
        }
        else if (used < 0 && errno == EINTR)
        {
            continue;
        }
        else if (used < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
        {
            struct pollfd wait = {fd, recv_bytes ? POLLIN : POLLOUT, 0};
            int ready = poll(&wait, 1, 20);
            if ((ready < 0 && errno != EINTR) ||
                (ready > 0 && (wait.revents & (POLLERR | POLLHUP | POLLNVAL))))
            {
                return 0;
            }
        }
        else
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Capture count aligned bytes, polling cancel/state while waiting.
 * RU: Захватить count выровненных байт, опрашивая cancel/state. */
static int oss_recv(void *handle, void *bytes, size_t count, DvmPcmCancel cancel, void *state)
{
    return transfer(*(int *)handle, bytes, NULL, count, cancel, state);
}


/* EN: Submit count aligned bytes, polling cancel/state while waiting.
 * RU: Передать count выровненных байт, опрашивая cancel/state. */
static int oss_send(void *handle, const void *bytes, size_t count, DvmPcmCancel cancel, void *state)
{
    return transfer(*(int *)handle, NULL, bytes, count, cancel, state);
}


/* EN: Reset pending DSP queues, then close and consume the owned descriptor.
 * No blocking drain request is issued.
 * RU: Сбросить очереди DSP, закрыть и освободить fd. Без команды ожидания
 * полного воспроизведения. */
static void oss_close(void *handle)
{
    int *fd = handle;
    (void)ioctl(*fd, SNDCTL_DSP_RESET, 0);
    close(*fd);
    free(fd);
}

const DvmPcmDriver dvm_pcm_oss = {oss_open, oss_recv, oss_send, oss_close};
