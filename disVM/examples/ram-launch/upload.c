/* Copyright (c) 2026 bhgv
 * EN: Upload a regular file on an already mounted DisVM connection.
 * RU: Загрузить обычный файл в уже смонтированную сессию DisVM.
 */
#define _POSIX_C_SOURCE 200809L
#include "dis_upload.h"
#include "launch_send.h"
#include "mount.h"
#include "offer.h"
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

/* EN: Supply a prefix of the caller-owned input stream.
 * RU: Передать префикс потока, принадлежащего вызывающему. */
static size_t read_image(void *state, void *bytes, size_t capacity)
{
    return fread(bytes, 1, capacity, state);
}


/* EN: Borrow the mounted client and measure and read the same local file.
 * Close it on every outcome. files selects the receiver's ordinary RAM VFS.
 * RU: Заимствовать смонтированный клиент, измерить и прочитать тот же локальный файл.
 * Закрыть его при любом исходе. files выбирает обычную VFS получателя в памяти. */
static int upload_local(StyxClient *client, const char *path, const char *name, int files)
{
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0)
    {
        return 0;
    }
    struct stat info;
    FILE *source = !fstat(fd, &info) && S_ISREG(info.st_mode) && info.st_size >= (files ? 0 : 1) ?
        fdopen(fd, "rb") : NULL;
    if (!source)
    {
        close(fd);
        return 0;
    }
    int status = files ? styxfileupload(client, name, (uint64_t)info.st_size, read_image, source) :
        styxdisupload(client, name, (uint64_t)info.st_size, read_image, source);
    fclose(source);
    return status;
}


/* EN: Upload a local image to a previously reserved executable slot.
 * RU: Загрузить локальный образ в заранее зарезервированный слот запуска. */
int upload_file_example(StyxClient *client, const char *path, const char *name)
{
    return upload_local(client, path, name, 0);
}


/* EN: Upload a local file, including an empty one, to a new name in the RAM directory.
 * RU: Загрузить локальный файл, в том числе пустой, под новым именем в каталоге RAM. */
int upload_ram_file_example(StyxClient *client, const char *path, const char *name)
{
    return upload_local(client, path, name, 1);
}


/* EN: Run a named image with the actual caller exposed on the reverse lane.
 * RU: Запустить образ с контекстом действительного вызывающего на встречном канале. */
DVM_LaunchDelivery run_image_example(StyxClient *client, const char *name, uint32_t caller_pid)
{
    if (!client || !caller_pid || !styxdisuploadname(name) || !styxclientretain(client))
    {
        return DVM_LAUNCH_NOT_SENT;
    }
    char path[sizeof(STYX_LAUNCH_PROGRAMS) + STYX_LAUNCH_NAME_LIMIT + 3];
    snprintf(path, sizeof(path), "%s/.%s", STYX_LAUNCH_PROGRAMS, name);
    DVM_Provider *request = styxmountproviderat(client, path, FVM_ACCESS_READ | FVM_ACCESS_WRITE);
    DVM_LaunchAddress *launch = request ? styxterminallaunchwaitaddress(request, DVM_STYX_LAUNCH_TAG) : NULL;
    dvm_provider_release(request);
    DVM_LaunchDelivery status = launch ? dvm_launch_address_send_process(launch, caller_pid, NULL, 0) :
        DVM_LAUNCH_NOT_SENT;
    dvm_launch_address_free(launch);
    return status;
}
