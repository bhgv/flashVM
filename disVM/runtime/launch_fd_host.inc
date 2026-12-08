/* Copyright (c) 2026 bhgv
 * EN: Shared host cursor access for delegated inherited descriptors.
 * RU: Доступ к общей позиции выданных унаследованных дескрипторов хоста.
 */


#if defined(F_DUPFD_CLOEXEC)
#if defined(__linux__) && defined(MSG_DONTWAIT) && defined(MSG_NOSIGNAL)
#include <poll.h>
#include <sys/eventfd.h>


/* EN: Wake the polling resident on cancellation. The tap keeps this FD open.
 * RU: Разбудить ожидающего резидента при отмене. Подписка удерживает FD. */
static void signal_host_read(void *state)
{
    int fd = (int)(intptr_t)state;
    uint64_t wake = 1;
    ssize_t count;
    do
    {
        count = write(fd, &wake, sizeof(wake));
    } while (count < 0 && errno == EINTR);
}


/* EN: Close the FD only after the cancel callback has released it.
 * RU: Закрыть FD после освобождения его обработчиком отмены. */
static void close_host_read(void *state)
{
    close((int)(intptr_t)state);
}


/* EN: Wait outside the managed heap for one chunk from a delegated stream.
 * Concurrent readers may drain it first. Cancellation wins before the next recv.
 * RU: Ждать одну порцию данных вне управляемой кучи. Другой читатель может
 * вычитать её первым. Обработать отмену до следующего recv. */
static void host_wait_read(int fd, void *bytes, size_t size, DVM_IoResult *result)
{
    DVM_Cancel *cancel = dvm_cancel_current();
    *result = (DVM_IoResult){.status = FVM_ERROR, .stop = DVM_IO_FAILURE};
    if (!cancel)
    {
        return;
    }
    int wakefd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (wakefd < 0)
    {
        return;
    }
    DVM_CancelTap *tap = dvm_cancel_subscribe(cancel, signal_host_read, (void *)(intptr_t)wakefd, close_host_read);
    if (!tap)
    {
        close(wakefd);
        return;
    }
    struct pollfd waits[2] = {{fd, POLLIN, 0}, {wakefd, POLLIN, 0}};
    while (!dvm_cancel_requested(cancel))
    {
        ssize_t count = recv(fd, bytes, size, MSG_DONTWAIT);
        if (count >= 0)
        {
            *result = (DVM_IoResult){.status = FVM_OK, .flags = DVM_IO_PREFIX | DVM_IO_RECORD,
                .count = (size_t)count, .stop = count ? DVM_IO_NONE : DVM_IO_EOF};
            break;
        }
        if (errno == EINTR)
        {
            continue;
        }
        if (errno != EAGAIN && errno != EWOULDBLOCK)
        {
            break;
        }
        if (poll(waits, 2, -1) < 0 && errno != EINTR)
        {
            break;
        }
    }
    if (result->status != FVM_OK && dvm_cancel_requested(cancel))
    {
        result->stop = DVM_IO_CANCELLED;
    }
    dvm_cancel_unsubscribe(tap);
}
#endif


/* EN: Transfer once on a duplicated regular file or socket. Preserve the kernel cursor.
 * RU: Передать данные через дубликат обычного файла с общей позицией ядра. */
static void host_io(FdGrant *grant, void *input, const void *output, size_t size, DVM_IoResult *result)
{
#if defined(__linux__) && defined(MSG_DONTWAIT) && defined(MSG_NOSIGNAL)
    if (grant->wait_read && input && size)
    {
        host_wait_read(grant->host, input, size, result);
        return;
    }
#endif
    if (dvm_cancel_requested(dvm_cancel_current()))
    {
        *result = (DVM_IoResult){.status = FVM_ERROR, .stop = DVM_IO_CANCELLED};
        return;
    }
    ssize_t count = 0;
    if (size)
    {
#if defined(MSG_DONTWAIT) && defined(MSG_NOSIGNAL)
        if (grant->socket_stream)
        {
            count = input ? recv(grant->host, input, size, MSG_DONTWAIT) :
                send(grant->host, output, size, MSG_DONTWAIT | MSG_NOSIGNAL);
        }
        else
#endif
        {
            count = input ? read(grant->host, input, size) : write(grant->host, output, size);
        }
    }
    if (count < 0)
    {
        *result = (DVM_IoResult){.status = FVM_ERROR,
            .stop = errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK ? DVM_IO_AGAIN : DVM_IO_FAILURE};
        return;
    }
    *result = (DVM_IoResult){.status = FVM_OK, .flags = DVM_IO_PREFIX, .count = (size_t)count,
        .stop = input && size && !count ? DVM_IO_EOF : DVM_IO_NONE};
}
#endif
