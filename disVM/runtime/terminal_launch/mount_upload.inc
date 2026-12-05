/* Copyright (c) 2026 bhgv
 * EN: Parse one upload option and adapt the exact open local file to the Styx client.
 * RU: Разобрать параметр загрузки и передать Styx-клиенту точный открытый местный файл.
 */

typedef struct TerminalUpload
{
    const char *path; /* Borrowed local input path. */
    const char *name; /* Borrowed peer basename. */
    int files;        /* Select ordinary RAM files instead of the legacy program slot. */
} TerminalUpload;


/* EN: Advance over an optional upload on a bidirectional mount; zero for invalid operands.
 * RU: Разобрать необязательную загрузку в двустороннем маунте либо вернуть 0 при ошибке. */
static int parse_upload(TerminalUpload *upload, int raw, int argc, char **argv, int *at)
{
    const char *option = *at < argc ? argv[*at] : "";
    int files = !strcmp(option, "--upload-file");
    if (!files && strcmp(option, "--upload"))
    {
        return 1;
    }
    if (raw || argc - *at < 3 || !argv[*at + 1][0] ||
        !(files ? styxfileuploadname(argv[*at + 2]) : styxunibusprogramname(argv[*at + 2])))
    {
        fprintf(stderr, "disvm: %s requires %s on a bidirectional mount\n",
            option, files ? "LOCAL_FILE NAME" : "LOCAL.dis NAME.dis");
        return 0;
    }
    *upload = (TerminalUpload){argv[*at + 1], argv[*at + 2], files};
    *at += 3;
    return 1;
}


/* EN: Read a borrowed source file prefix into the caller's buffer.
 * RU: Прочитать префикс файла в буфер вызывающего. */
static size_t read_upload_file(void *state, void *bytes, size_t capacity)
{
    return fread(bytes, 1, capacity, state);
}

/* EN: Stream one regular file of known length without a local image copy.
 * RU: Передать обычный файл известной длины без локальной копии образа. */
static int upload_file(StyxClient *client, const TerminalUpload *upload)
{
    int fd = open(upload->path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0)
    {
        return 0;
    }
    struct stat info;
    FILE *source = !fstat(fd, &info) && S_ISREG(info.st_mode) &&
        info.st_size >= (upload->files ? 0 : 1) ?
        fdopen(fd, "rb") : NULL;
    if (!source)
    {
        close(fd);
        return 0;
    }
    int status = upload->files ?
        styxfileupload(client, upload->name, (uint64_t)info.st_size, read_upload_file, source) :
        styxdisupload(client, upload->name, (uint64_t)info.st_size, read_upload_file, source);
    fclose(source);
    return status;
}
