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

/* EN: Borrow the client and close the local file on every outcome.
 * RU: Заимствовать клиент и закрыть локальный файл при любом исходе. */
int upload_file_example(StyxClient *client, const char *path, const char *name)
{
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0)
    {
        return 0;
    }
    struct stat info;
    FILE *source = !fstat(fd, &info) && S_ISREG(info.st_mode) && info.st_size > 0 ?
        fdopen(fd, "rb") : NULL;
    if (!source)
    {
        close(fd);
        return 0;
    }
    int status = styxdisupload(client, name, (uint64_t)info.st_size, read_image, source);
    fclose(source);
    return status;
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
