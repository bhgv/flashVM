/* Copyright (c) 2026 bhgv
 * EN: Resolve clicked native offsets with the matching local binary's line tables.
 * RU: Разрешать выбранные нативные адреса по строкам соответствующего бинарника.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* pipe2 and Linux file timestamps. */
#endif
#include "player_native_source.h"
#include "flashvm/function.h"
#include "flashvm/standard.h"

#if defined(__linux__)
#include "../../../common/debug/ide_native_identity.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define SYMBOLIZER "/usr/bin/addr2line" /* Optional system ELF/DWARF reader. */
#define SYMBOLIZER_LINE 1024U           /* Limit output to one source location. */
#define SYMBOLIZER_WAIT 500             /* Click-time timeout in milliseconds. */


/* EN: Parse a counted hexadecimal VM string. Return nonzero on success.
 * RU: Прочитать шестнадцатеричную строку VM с длиной. Вернуть ненулевое при успехе. */
static int hex_value(const FVM_Value *value, uint64_t *number)
{
    size_t at, size;
    *number = 0;
    if (value->type != FVM_VALUE_STRING)
    {
        return 0;
    }
    size = fvm_value_string_size(value);
    if (!size || size > 16)
    {
        return 0;
    }
    for (at = 0; at < size; ++at)
    {
        const unsigned char c = (unsigned char)value->string[at];
        unsigned digit;
        if (c >= '0' && c <= '9')
        {
            digit = c - '0';
        }
        else if (c >= 'a' && c <= 'f')
        {
            digit = c - 'a' + 10;
        }
        else
        {
            return 0;
        }
        *number = (*number << 4) | digit;
    }
    return 1;
}


/* EN: Return one of the known absolute executable paths if its identity matches.
 * RU: Вернуть один из известных абсолютных путей при совпадении идентификатора. */
static const char *matching_image(uint64_t identity)
{
    const char *paths[2];
    struct stat status;
    unsigned i;
    paths[0] = "/proc/self/exe";
    paths[1] = getenv("FVM_IDE_DIS_EXECUTABLE");
    for (i = 0; i < sizeof(paths) / sizeof(*paths); ++i)
    {
        if (paths[i] && paths[i][0] == '/' && !stat(paths[i], &status) &&
            S_ISREG(status.st_mode) && ide_native_identity(&status) == identity)
        {
            return paths[i];
        }
    }
    return NULL;
}


/* EN: Resolve address in binary using a bounded child with no shell or network settings.
 * bytes is the caller-owned SYMBOLIZER_LINE buffer. Return the initial line length.
 * RU: Найти address в binary отдельным процессом без shell и сетевых настроек.
 * bytes — буфер на SYMBOLIZER_LINE байтов. Вернуть длину первой строки. */
static size_t symbolize(const char *binary, uint64_t identity, char *address, char *bytes)
{
    posix_spawn_file_actions_t actions;
    char *command[5];
    struct stat status;
    char locale[] = "LC_ALL=C";
    char *environment[2];
    char image[64];
    struct pollfd ready = {0, POLLIN, 0};
    pid_t child;
    int io[2], ok, source;
    ssize_t size = 0;
    char *newline;
    environment[0] = locale;
    environment[1] = NULL;
    source = open(binary, O_RDONLY);
    if (source < 0)
    {
        return 0;
    }
    if (fstat(source, &status) || ide_native_identity(&status) != identity || pipe2(io, O_CLOEXEC))
    {
        close(source);
        return 0;
    }
    if (posix_spawn_file_actions_init(&actions))
    {
        close(io[0]);
        close(io[1]);
        close(source);
        return 0;
    }
    snprintf(image, sizeof(image), "/proc/self/fd/%d", source);
    command[0] = (char *)SYMBOLIZER;
    command[1] = (char *)"-e";
    command[2] = image;
    command[3] = address;
    command[4] = NULL;
    ok = !posix_spawn_file_actions_adddup2(&actions, io[1], STDOUT_FILENO) &&
        !posix_spawn(&child, SYMBOLIZER, &actions, NULL, command, environment);
    posix_spawn_file_actions_destroy(&actions);
    close(io[1]);
    close(source);
    if (ok)
    {
        ready.fd = io[0];
        if (poll(&ready, 1, SYMBOLIZER_WAIT) > 0)
        {
            size = read(io[0], bytes, SYMBOLIZER_LINE - 1);
        }
        if (size <= 0)
        {
            kill(child, SIGKILL);
        }
        while (waitpid(child, NULL, 0) < 0 && errno == EINTR)
        {
            /* EN/RU: Reap the click's helper / дождаться завершения помощника. */
        }
    }
    close(io[0]);
    if (size <= 0)
    {
        return 0;
    }
    bytes[size] = 0;
    newline = strchr(bytes, '\n');
    return newline && bytes[0] != '?' ? (size_t)(newline - bytes) : 0;
}


/* [GC:] EN: Resolve args[0] identity and args[1] offset; out owns the location string.
 * RU: Разрешить идентификатор args[0] и смещение args[1]; out получает строку. */
static FVM_Result read_native(FVM_Context *context, FVM_Object *self, unsigned count,
                              const FVM_Value *args, FVM_Value *out, void *state)
{
    uint64_t identity, offset;
    char address[19], bytes[SYMBOLIZER_LINE];
    const char *image;
    size_t size;
    FVM_Value value;
    (void)self;
    (void)state;
    fvm_value_undefined(out);
    if (count != 2 || !hex_value(args, &identity) || !hex_value(args + 1, &offset) ||
        !(image = matching_image(identity)))
    {
        return FVM_OK;
    }
    size = fvm_value_string_size(args + 1);
    memcpy(address, "0x", 2);
    memcpy(address + 2, args[1].string, size);
    address[2 + size] = 0;
    size = symbolize(image, identity, address, bytes);
    if (size && fvm_value_string_bytes(&value, bytes, size) == FVM_OK)
    {
        return fvm_value_to_string(context, &value, out);
    }
    return FVM_OK;
}
#endif


/* EN/RU: See player_native_source.h. / См. player_native_source.h. */
FVM_Result fvm_player_native_source_install(FVM_Context *context, FVM_Object *host)
{
#if defined(__linux__)
    return fvm_object_define_method_rooted(context, host, "resolveCrashNativeFrame", read_native, NULL, NULL);
#else
    (void)context;
    (void)host;
    return FVM_OK;
#endif
}
