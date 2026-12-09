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

#ifdef LIMBO_EMBEDDED
#include "embedded_internal.h"
#endif

/* EN/RU: See interface_source.h. / См. interface_source.h. */
int limbo_interface_path(const char *path)
{
    size_t length = strlen(path);
    size_t info = sizeof(STYXRPC_DIS_INFO_FILE) - 1;
    if (length >= info && !strcmp(path + length - info, STYXRPC_DIS_INFO_FILE))
    {
        return 2;
    }
    return length >= 4 && !strcmp(path + length - 4, ".dis");
}


/* EN: Copy exactly length bytes at offset, returning an owned buffer or NULL.
 * RU: Скопировать length байт по offset в собственный буфер либо вернуть NULL. */
static unsigned char *read_extent(int fd, off_t offset, size_t length)
{
    unsigned char *bytes = malloc(length);
    if (bytes && pread(fd, bytes, length, offset) == (ssize_t)length)
    {
        return bytes;
    }
    free(bytes);
    return NULL;
}


/* EN: Read raw or packed description bytes from the already opened file.
 * RU: Прочитать готовое или сжатое описание из уже открытого файла. */
static StyxRpcDisBytes read_description(int fd, int kind)
{
    StyxRpcDisBytes result = {0};
    struct stat statbuf;
    if (fstat(fd, &statbuf) || statbuf.st_size <= 0)
    {
        return result;
    }
    if (kind == 2)
    {
        if ((uvlong)statbuf.st_size <= STYXRPC_DIS_INFO_LIMIT)
        {
            result.data = read_extent(fd, 0, statbuf.st_size);
            result.size = result.data ? statbuf.st_size : 0;
        }
        return result;
    }
    unsigned char tail[STYXRPC_DIS_INFO_TAIL];
    size_t size;
    if (statbuf.st_size >= (off_t)sizeof(tail) &&
        pread(fd, tail, sizeof(tail), statbuf.st_size - sizeof(tail)) == sizeof(tail) &&
        styxrpc_dis_info_tail(tail, sizeof(tail), &size) == 1 &&
        (uvlong)statbuf.st_size >= size + sizeof(tail))
    {
        unsigned char *packed = read_extent(fd, statbuf.st_size - sizeof(tail) - size, size);
        if (packed)
        {
            styxrpc_dis_info_section(packed, size, &result);
            free(packed);
        }
    }
    return result;
}


/* EN: Give Biobuf its own temporary descriptor and unlink the temporary name.
 * On success Bterm closes the input like any other opened compiler source.
 * RU: Выдать Biobuf собственный дескриптор и убрать временное имя.
 * При успехе Bterm закроет вход как обычный исходник компилятора. */
Biobuf *limbo_interface_snapshot(StyxRpcDisBytes source)
{
#ifdef LIMBO_EMBEDDED
    Biobuf *input = malloc(sizeof(*input));
    if (!input)
    {
        return NULL;
    }
    int fd = limbo_embedded_file(source.data, source.size, 0);
    if (fd < 0 || Binit(input, fd, OREAD) == Beof)
    {
        if (fd >= 0)
        {
            close(fd);
        }
        free(input);
        return NULL;
    }
    input->flag = Bmagic;
    return input;
#else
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
#endif
}


/* EN: Open the source in borrowed description bytes; caller closes the result.
 * RU: Открыть исходник из байтов описания; Biobuf закрывает caller. */
static Biobuf *description_source(StyxRpcDisBytes description)
{
    StyxRpcDisInfo metadata;
    Biobuf *source = styxrpc_dis_info_parse(description.data, description.size, &metadata) ?
        limbo_interface_snapshot(metadata.source) : NULL;
    if (!source)
    {
        werrstr("missing or invalid Dis module interface");
    }
    return source;
}


/* EN/RU: See interface_source.h. / См. interface_source.h. */
Biobuf *limbo_interface_from_bytes(StyxRpcDisBytes data, int kind)
{
    StyxRpcDisBytes description = {0};
    size_t size;
    if (kind == 2)
    {
        return description_source(data);
    }
    if (data.size >= STYXRPC_DIS_INFO_TAIL &&
        styxrpc_dis_info_tail(data.data + data.size - STYXRPC_DIS_INFO_TAIL,
           STYXRPC_DIS_INFO_TAIL, &size) == 1 && data.size - STYXRPC_DIS_INFO_TAIL >= size)
    {
        styxrpc_dis_info_section(data.data + data.size - STYXRPC_DIS_INFO_TAIL - size,
                                 size, &description);
    }
    Biobuf *source = description_source(description);
    free((void *)description.data);
    return source;
}


/* EN/RU: See interface_source.h. / См. interface_source.h. */
Biobuf *limbo_interface_include(char *path)
{
    int kind = limbo_interface_path(path);
    if (!kind)
    {
        return Bopen(path, OREAD);
    }
    int fd = open(path, OREAD);
    if (fd < 0)
    {
        return NULL;
    }
    StyxRpcDisBytes description = read_description(fd, kind);
    close(fd);
    Biobuf *source = description_source(description);
    free((void *)description.data);
    return source;
}
