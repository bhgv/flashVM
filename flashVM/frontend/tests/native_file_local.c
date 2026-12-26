/* Copyright (c) 2026 bhgv
 * EN: Exercise real Linux descriptor grants and the byte worker without an HTTP provider.
 * RU: Проверить настоящие разрешённые дескрипторы Linux и рабочий поток без HTTP.
 */
#define _POSIX_C_SOURCE 200809L
#include "../linux/file_transfer.h"
#include "flashvm/avm1_file_reference.h"
#include <SDL.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define TEST_SOURCE "file:///test/application.swf" /* Authenticated originating SWF. */
#define FOREIGN_SOURCE "file:///test/other.swf"    /* Different application identity. */
#define TEST_WAIT_MS 5000U                       /* Maximum worker wait in milliseconds. */


/* EN: Initialize job as an unbound local read with a finite native deadline.
 * RU: Инициализировать job для локального чтения с конечным сроком. */
static void init_job(FVM_FileTransfer *job)
{
    memset(job, 0, sizeof(*job));
    job->operation = FVM_AVM1_FILE_LOAD;
    job->fd = -1;
    job->directory = -1;
    job->http.policy.total_ms = TEST_WAIT_MS;
}


/* EN: Capture a real regular file from a user-approved test selection.
 * Return 1 when the grant owns its descriptor, otherwise 0.
 * RU: Закрепить выбранный обычный файл. При успехе grant владеет дескриптором;
 * вернуть 1, при отказе 0. */
static int capture(FVM_FileGrant *grant, const char *path)
{
    struct stat identity;
    memset(grant, 0, sizeof(*grant));
    grant->fd = -1;
    return lstat(path, &identity) == 0 &&
        fvm_file_grant_open(grant, &identity, path, "sample.bin", TEST_SOURCE, 1);
}


/* EN: Wait for the owner's immutable terminal view; return 0 on timeout/error.
 * RU: Дождаться неизменяемого итогового снимка; при таймауте или ошибке вернуть 0. */
static int await(FVM_FileTransfer *job, FVM_DesktopTransferView *view)
{
    Uint32 start = SDL_GetTicks();
    do
    {
        if (fvm_desktop_transfer_poll(job->worker, view) != FVM_OK)
        {
            return 0;
        }
        if (view->state != FVM_DESKTOP_TRANSFER_PENDING)
        {
            return 1;
        }
        SDL_Delay(1);
    } while ((Uint32)(SDL_GetTicks() - start) < TEST_WAIT_MS);
    return 0;
}


/* EN: Check both successful and failed actual reads. Mutate the selected inode
 * after grant capture if changed is true; no HTTP callback is installed.
 * RU: Проверить успешное/неуспешное чтение. При changed изменить inode после
 * выдачи разрешения; HTTP callback не устанавливается. */
static int read_case(const char *path, int changed, const unsigned char *expected, size_t count, const char *source)
{
    FVM_FileGrant grant;
    FVM_FileTransfer job;
    FVM_DesktopTransferView view;
    int success = 0;
    init_job(&job);
    if (!capture(&grant, path))
    {
        return 0;
    }
    if (!fvm_file_transfer_local(&job, &grant, source))
    {
        goto done;
    }
    /* EN: Even after revoking the original slot, accepted work owns its fd.
     * RU: Уже принятое задание владеет fd и после освобождения исходного слота. */
    fvm_file_grant_close(&grant);
    if (changed && truncate(path, 0))
    {
        goto done;
    }
    if (fvm_file_transfer_start(&job) != FVM_OK || !await(&job, &view))
    {
        goto done;
    }
    if (changed)
    {
        success = view.state == FVM_DESKTOP_TRANSFER_FAILED && !view.bytes && !view.size;
    }
    else
    {
        success = view.state == FVM_DESKTOP_TRANSFER_DONE && view.size == count &&
            view.received == count && view.location && !strcmp(view.location, "flashvm:approved-local-read") &&
            (!count || (view.bytes && !memcmp(view.bytes, expected, count)));
    }
done:
    fvm_file_transfer_close(&job);
    fvm_file_grant_close(&grant);
    return success && fvm_desktop_transfer_active() == 0;
}


/* EN: Test binary bytes, mutation rejection, empty input and a symlink denial.
 * Return conventional process status, removing all temporary files.
 * RU: Проверить бинарные байты, отказ при изменении, пустой файл и симлинк.
 * Вернуть код завершения, удалить временные файлы. */
int main(void)
{
    static const unsigned char input[] = {65, 0, 66, 255}; /* Binary fixture, including NUL. */
    char path[] = "/tmp/flashvm-local-load-XXXXXX";
    char link_path[sizeof(path) + 5U];
    FVM_FileGrant grant;
    int fd = mkstemp(path);
    int ok = 0;
    if (fd < 0)
    {
        fprintf(stderr, "mkstemp failed\n");
        return 1;
    }
    ok = write(fd, input, sizeof(input)) == (ssize_t)sizeof(input);
    close(fd);
    if (ok && SDL_Init(0) == 0)
    {
        ok = read_case(path, 0, input, sizeof(input), FOREIGN_SOURCE) &&
            read_case(path, 0, input, sizeof(input), "") &&
            read_case(path, 1, input, sizeof(input), TEST_SOURCE) &&
            read_case(path, 0, 0, 0, 0);
        snprintf(link_path, sizeof(link_path), "%s.link", path);
        if (symlink(path, link_path))
        {
            ok = 0;
        }
        else
        {
            if (capture(&grant, link_path))
            {
                fvm_file_grant_close(&grant);
                ok = 0;
            }
            unlink(link_path);
        }
        SDL_Quit();
    }
    else
    {
        ok = 0;
    }
    unlink(path);
    if (!ok)
    {
        fprintf(stderr, "Native approved file read failed\n");
        return 1;
    }
    puts("Native binary, mutation, different/empty source, empty file and symlink checks passed without HTTP");
    return 0;
}
