/* Copyright (c) 2026 bhgv
 * EN: Adapt a POSIX local file to the native DisVM upload API.
 * RU: Подключить локальный файл POSIX к нативному API загрузки DisVM.
 */

/* EN: Read a borrowed source file prefix into the caller's buffer.
 * RU: Прочитать префикс файла в буфер вызывающего. */
static size_t read_upload_file(void *state, void *bytes, size_t capacity)
{
    return fread(bytes, 1, capacity, state);
}

/* EN: Stream one regular file of known length without a local image copy.
 * RU: Передать обычный файл известной длины без локальной копии образа. */
static int upload_program(StyxClient *client, const char *path, const char *name)
{
    int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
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
    int status = styxdisupload(client, name, (uint64_t)info.st_size, read_upload_file, source);
    fclose(source);
    return status;
}
