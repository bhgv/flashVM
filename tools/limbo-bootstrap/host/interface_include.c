/* Copyright (c) 2026 bhgv
 * EN: Feed a compiled module declaration to the normal Limbo include parser.
 * RU: Передача скомпилированной декларации штатному парсеру include Limbo.
 */
#define _POSIX_C_SOURCE 200809L
#include "limbo.h"
#include "interface_source.h"
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>


/* EN: Read the description from the exact open file, borrowing its descriptor.
 * RU: Прочитать описание из точного открытого файла, заимствуя дескриптор. */
static unsigned char *read_description(int fd, size_t *size)
{
    struct stat statbuf;
    unsigned char tail[STYXRPC_DIS_INFO_TAIL];
    if (fstat(fd, &statbuf) || statbuf.st_size < (off_t)sizeof(tail) ||
        pread(fd, tail, sizeof(tail), statbuf.st_size - sizeof(tail)) != sizeof(tail) ||
        styxrpc_dis_info_tail(tail, sizeof(tail), size) != 1 ||
        (uvlong)statbuf.st_size < *size + sizeof(tail))
    {
        return NULL;
    }
    unsigned char *data = malloc(*size);
    if (data && pread(fd, data, *size, statbuf.st_size - sizeof(tail) - *size) == (ssize_t)*size)
    {
        return data;
    }
    free(data);
    return NULL;
}


/* EN: Give Biobuf its own temporary descriptor and unlink the temporary name.
 * On success Bterm closes the input like any other opened compiler source.
 * RU: Выдать Biobuf собственный дескриптор и убрать временное имя.
 * При успехе Bterm закроет вход как обычный исходник компилятора. */
static Biobuf *temporary_source(StyxRpcDisBytes source)
{
    const char *directory = getenv("TMPDIR");
    char *path = smprint("%s/limbo-interface.XXXXXX", directory && *directory ? directory : "/tmp");
    if (!path)
    {
        return NULL;
    }
    int writer = mkstemp(path);
    Biobuf *result = NULL;
    if (writer >= 0)
    {
        size_t used = 0;
        while (used < source.size)
        {
            ssize_t part = write(writer, source.data + used, source.size - used);
            if (part <= 0)
            {
                break;
            }
            used += (size_t)part;
        }
        if (used == source.size)
        {
            result = Bopen(path, OREAD);
        }
        unlink(path);
        close(writer);
    }
    free(path);
    return result;
}


/* EN/RU: See interface_source.h. / См. interface_source.h. */
Biobuf *limbo_interface_include(char *path)
{
    size_t length = strlen(path);
    if (length < 4 || strcmp(path + length - 4, ".dis"))
    {
        return Bopen(path, OREAD);
    }
    int fd = open(path, OREAD);
    if (fd < 0)
    {
        return NULL;
    }
    size_t size;
    unsigned char *data = read_description(fd, &size);
    close(fd);
    StyxRpcDisInfo metadata;
    Biobuf *source = data && styxrpc_dis_info_parse(data, size, &metadata) ?
        temporary_source(metadata.source) : NULL;
    free(data);
    if (!source)
    {
        werrstr("missing or invalid Dis module interface");
    }
    return source;
}
