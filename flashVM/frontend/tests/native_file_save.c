/* Copyright (c) 2026 bhgv
 * EN: Exercise approved Linux output descriptors, atomic publication and no overwrite.
 * RU: Проверить разрешённые дескрипторы записи Linux, атомарную публикацию и запрет замены.
 */
#define _POSIX_C_SOURCE 200809L
#include "../linux/file_transfer.h"
#include "flashvm/avm1_file_reference.h"
#include <SDL.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TEST_SOURCE "file:///test/application.swf" /* Authenticated source. / Источник. */
#define WAIT_MS 5000U /* Bounded wait. / Граница ожидания. */


/* EN: Initialize an unbound SAVE job with no network provider.
 * RU: Инициализировать несвязанный SAVE без сетевого провайдера. */
static void init(FVM_FileTransfer *job)
{
    memset(job, 0, sizeof(*job));
    job->operation = FVM_AVM1_FILE_SAVE;
    job->fd = -1;
    job->directory = -1;
    job->http.policy.total_ms = WAIT_MS;
}


/* EN: Await worker completion on the owner, without executing VM.
 * RU: Дождаться рабочего потока во владельце без входа в VM. */
static int await(FVM_FileTransfer *job, FVM_DesktopTransferView *view)
{
    const Uint32 start = SDL_GetTicks();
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
    } while ((Uint32)(SDL_GetTicks() - start) < WAIT_MS);
    return 0;
}


/* EN: Check complete file content and EOF against counted expected bytes.
 * RU: Проверить полное содержимое и EOF по точному числу ожидаемых байтов. */
static int check_file(const char *path, const unsigned char *expected, size_t count)
{
    unsigned char data[8];
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    ssize_t got;
    if (fd < 0)
    {
        return 0;
    }
    got = read(fd, data, sizeof(data));
    close(fd);
    return got == (ssize_t)count && (!count || !memcmp(expected, data, count));
}


/* EN: Run binary/empty SAVE, no publication on discard, or concurrent path creation.
 * RU: Проверить бинарный/пустой SAVE, отказ от публикации или конкурентное создание пути. */
static int save_case(const char *path, size_t count, int discard, int collision)
{
    static const unsigned char expected[] = {65, 0, 66, 255}; /* Independent bytes / Эталон. */
    unsigned char input[] = {65, 0, 66, 255};
    FVM_FileTransfer job;
    FVM_DesktopTransferView view;
    int success = 0;
    init(&job);
    if (fvm_file_transfer_save(&job, TEST_SOURCE, input, FVM_FILE_TRANSFER_LIMIT + 1U) != FVM_INVALID_ARGUMENT ||
        fvm_file_transfer_save(&job, count ? "" : 0, count ? input : 0, count) != FVM_OK ||
        fvm_file_transfer_save(&job, TEST_SOURCE, input, count) != FVM_INVALID_ARGUMENT ||
        !fvm_file_transfer_download(&job, path))
    {
        goto done;
    }
    memset(input, 0, sizeof(input));
    if (fvm_file_transfer_start(&job) != FVM_OK || !await(&job, &view) ||
        view.state != FVM_DESKTOP_TRANSFER_DONE || view.size != count || view.received != count ||
        strcmp(view.location, "flashvm:approved-local-save") ||
        (count && (!view.bytes || memcmp(view.bytes, expected, count))) ||
        access(path, F_OK) == 0 || errno != ENOENT)
    {
        goto done;
    }
    if (discard)
    {
        success = 1;
    }
    else if (collision)
    {
        const unsigned char sentinel = 7;
        int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        if (fd < 0)
        {
            goto done;
        }
        success = write(fd, &sentinel, 1) == 1;
        close(fd);
        success = success && !fvm_file_transfer_publish(&job) && check_file(path, &sentinel, 1);
    }
    else
    {
        success = fvm_file_transfer_publish(&job) && check_file(path, expected, count);
    }
done:
    fvm_file_transfer_close(&job);
    if (discard && (access(path, F_OK) == 0 || errno != ENOENT))
    {
        success = 0;
    }
    unlink(path);
    return success && fvm_desktop_transfer_active() == 0;
}


/* EN: Use a new directory, run all cases, release every descriptor and filename.
 * RU: Использовать новый каталог, выполнить случаи, освободить дескрипторы и имена. */
int main(void)
{
    char directory[] = "/tmp/flashvm-local-save-XXXXXX";
    char path[sizeof(directory) + 12U];
    int success = 0;
    if (!mkdtemp(directory))
    {
        return 1;
    }
    snprintf(path, sizeof(path), "%s/sample.bin", directory);
    if (SDL_Init(0) == 0)
    {
        success = save_case(path, 4, 0, 0) && save_case(path, 0, 0, 0) &&
            save_case(path, 4, 1, 0) && save_case(path, 4, 0, 1);
        SDL_Quit();
    }
    rmdir(directory);
    if (!success)
    {
        fprintf(stderr, "Native local save regression failed\n");
        return 1;
    }
    puts("Native approved binary, empty, discarded and collision SAVE passed without HTTP");
    return 0;
}
