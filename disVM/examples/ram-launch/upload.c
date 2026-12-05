/* Copyright (c) 2026 bhgv
 * EN: Upload a regular file on an already mounted DisVM connection.
 * RU: Загрузить обычный файл в уже смонтированную сессию DisVM.
 */
#define _POSIX_C_SOURCE 200809L
#include "dis_upload.h"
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
