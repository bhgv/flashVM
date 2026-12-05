/* Copyright (c) 2026 bhgv
 * EN: Shared host cursor access for delegated inherited descriptors.
 * RU: Доступ к общей позиции выданных унаследованных дескрипторов хоста.
 */


#if defined(F_DUPFD_CLOEXEC)
/* EN: Transfer once on a duplicated regular file or socket. Preserve the kernel cursor.
 * RU: Передать данные через дубликат обычного файла с общей позицией ядра. */
static void host_io(FdGrant *grant, void *input, const void *output, size_t size, DVM_IoResult *result)
{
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
