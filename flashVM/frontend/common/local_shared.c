/* Copyright (c) 2026 bhgv
 * EN: Store AMF0 SOL files under a local profile with bounded reads and atomic replacement.
 * RU: Сохранение SOL/AMF0 в локальном профиле с ограниченным чтением и атомарной заменой.
 */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L /* Declare native temporary-file and disk-space APIs. */
#endif
#include "local_shared.h"
#include "source.h"
#include <SDL.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#endif

#define FVM_SHARED_KEY_CHUNK 96U /* Bytes per component keep hex names under native limits. */

static const char shared_prefix[] = "shared-"; /* Separates records and key directories from other app files. */
static char adobe_prefix[] = "shared-adobe-"; /* Identifies the explicit Adobe numbering namespace. */
static const char hex[] = "0123456789abcdef";   /* Encode every key byte without path syntax. */


/* EN: Recognize the native separators at the end of the profile directory.
 * RU: Определить нативный разделитель в конце пути профиля. */
static int is_separator(char byte)
{
#ifdef _WIN32
    return byte == '/' || byte == '\\';
#else
    return byte == '/';
#endif
}


/* EN: Create one key directory, accepting one created by a concurrent desktop process.
 * RU: Создать каталог ключа, приняв также каталог от другого процесса плеера. */
static int make_component(const char *path)
{
#ifdef _WIN32
    return _mkdir(path) == 0 || errno == EEXIST;
#else
    return mkdir(path, 0700) == 0 || errno == EEXIST;
#endif
}


/* EN: Encode a key beneath directory using the selected format's path prefix.
 * RU: Закодировать ключ внутри directory с префиксом выбранного формата. */
static FVM_Result record_path(const char *directory, const char *prefix,
    const FVM_AVM1SharedObjectRequest *request, char *out)
{
    size_t length = strlen(directory);
    const size_t prefix_size = strlen(prefix);
    size_t position = 0;
    if (!length || length > FVM_DESKTOP_MAX_LOCATION)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memcpy(out, directory, length + 1);
    while (position < request->key_size)
    {
        size_t count = request->key_size - position;
        const char *suffix = count > FVM_SHARED_KEY_CHUNK ? ".dir" : ".sol";
        size_t i;
        if (count > FVM_SHARED_KEY_CHUNK)
        {
            count = FVM_SHARED_KEY_CHUNK;
        }
        if (1 + prefix_size + 2 * count + strlen(suffix) > FVM_DESKTOP_MAX_LOCATION - length)
        {
            return FVM_UNSUPPORTED;
        }
        if (!is_separator(out[length - 1]))
        {
            out[length++] = '/';
        }
        memcpy(out + length, prefix, prefix_size);
        length += prefix_size;
        for (i = 0; i < count; ++i)
        {
            const unsigned char byte = (unsigned char)request->key[position++];
            out[length++] = hex[byte >> 4];
            out[length++] = hex[byte & 15];
        }
        strcpy(out + length, suffix);
        length += strlen(suffix);
        if (position < request->key_size && request->operation == FVM_AVM1_SHARED_WRITE && !make_component(out))
        {
            return FVM_ERROR;
        }
    }
    return FVM_OK;
}


/* EN: Copy exactly one complete bounded file and deliver it to the READ sink.
 * RU: Скопировать один ограниченный файл целиком и передать его получателю READ. */
static FVM_Result read_record(const char *path, const FVM_AVM1SharedObjectRequest *request)
{
    FILE *file = fopen(path, "rb");
    unsigned char *bytes;
    long size;
    FVM_Result result = FVM_ERROR;
    if (!file)
    {
        return errno == ENOENT ? FVM_NOT_FOUND : FVM_ERROR;
    }
    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) <= 0 ||
        (unsigned long)size > FVM_AVM1_SHARED_MAX_BYTES || fseek(file, 0, SEEK_SET) != 0)
    {
        fclose(file);
        return FVM_INVALID_ARGUMENT;
    }
    bytes = (unsigned char *)malloc((size_t)size);
    if (!bytes)
    {
        fclose(file);
        return FVM_OUT_OF_MEMORY;
    }
    if (fread(bytes, 1, (size_t)size, file) == (size_t)size)
    {
        result = request->receive(bytes, (size_t)size, request->receive_userdata);
    }
    fclose(file);
    free(bytes);
    return result;
}


/* EN: Check a requested minimum against the filesystem for the actual profile path.
 * RU: Сверить минимальный объём с файловой системой каталога профиля. */
static int has_space(const char *directory, size_t reserve)
{
    if (!reserve)
    {
        return 1;
    }
#ifdef _WIN32
    {
        ULARGE_INTEGER available;
        return GetDiskFreeSpaceExA(directory, &available, 0, 0) && (double)available.QuadPart >= (double)reserve;
    }
#else
    {
        struct statvfs space;
        return statvfs(directory, &space) == 0 && (double)space.f_bavail * space.f_frsize >= (double)reserve;
    }
#endif
}


/* EN: Open a unique temporary file beside the record so rename is local to one filesystem.
 * RU: Открыть уникальный временный файл рядом с записью для замены внутри файловой системы. */
static FILE *open_temporary(const char *path, char *temporary)
{
#ifdef _WIN32
    const char *slash = strrchr(path, '/');
    const char *backslash = strrchr(path, '\\');
    const char *end = !slash || (backslash && backslash > slash) ? backslash : slash;
    char directory[MAX_PATH + 1];
    FILE *file;
    if (!end || end - path + 1 >= MAX_PATH)
    {
        return 0;
    }
    memcpy(directory, path, (size_t)(end - path + 1));
    directory[end - path + 1] = 0;
    if (!GetTempFileNameA(directory, "fvm", 0, temporary))
    {
        return 0;
    }
    file = fopen(temporary, "wb");
    if (!file)
    {
        remove(temporary);
    }
    return file;
#else
    const char suffix[] = ".tmp-XXXXXX";
    int descriptor;
    FILE *file;
    if (strlen(path) + sizeof(suffix) > FVM_DESKTOP_MAX_LOCATION)
    {
        return 0;
    }
    strcpy(temporary, path);
    strcat(temporary, suffix);
    descriptor = mkstemp(temporary);
    if (descriptor < 0)
    {
        return 0;
    }
    file = fdopen(descriptor, "wb");
    if (!file)
    {
        close(descriptor);
        remove(temporary);
    }
    return file;
#endif
}


/* EN: Write and close the complete temporary file before atomically replacing the record.
 * RU: Записать и закрыть полный временный файл до атомарной замены записи. */
static FVM_Result write_record(const char *path, const FVM_AVM1SharedObjectRequest *request)
{
    char temporary[FVM_DESKTOP_MAX_LOCATION + 1];
    FILE *file = open_temporary(path, temporary);
    int written;
    if (!file)
    {
        return FVM_ERROR;
    }
    written = fwrite(request->bytes, 1, request->size, file) == request->size;
    if (fclose(file) != 0)
    {
        written = 0;
    }
    if (written)
    {
#ifdef _WIN32
        written = MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        written = rename(temporary, path) == 0;
#endif
    }
    if (!written)
    {
        remove(temporary);
    }
    return written ? FVM_OK : FVM_ERROR;
}


/* EN: Execute a bounded storage request in the format namespace selected at binding.
 * RU: Выполнить ограниченный запрос в пространстве формата, выбранного при подключении. */
static FVM_Result desktop_shared_storage(const FVM_AVM1SharedObjectRequest *request, void *userdata)
{
    const char *directory = getenv("FLASHVM_SHARED_OBJECTS_DIR");
    const char *prefix = userdata ? (const char *)userdata : shared_prefix;
    char *preference = 0;
    char path[FVM_DESKTOP_MAX_LOCATION + 1];
    FVM_Result result;
    if (!request || request->struct_size != sizeof(*request) || !request->key || !request->key_size ||
        request->operation > FVM_AVM1_SHARED_REMOVE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!directory || !*directory)
    {
        preference = SDL_GetPrefPath("bhgv", "FlashVM");
        directory = preference;
    }
    if (!directory)
    {
        return FVM_ERROR;
    }
    result = record_path(directory, prefix, request, path);
    if (result == FVM_OK)
    {
        if (request->operation == FVM_AVM1_SHARED_READ && request->receive)
        {
            result = read_record(path, request);
        }
        else if (request->operation == FVM_AVM1_SHARED_WRITE && request->bytes && request->size &&
                 request->size <= FVM_AVM1_SHARED_MAX_BYTES && has_space(directory, request->reserve))
        {
            result = write_record(path, request);
        }
        else if (request->operation == FVM_AVM1_SHARED_REMOVE)
        {
            result = remove(path) == 0 || errno == ENOENT ? FVM_OK : FVM_ERROR;
        }
        else
        {
            result = FVM_INVALID_ARGUMENT;
        }
    }
    SDL_free(preference);
    return result;
}


/* EN/RU: See local_shared.h. / См. local_shared.h. */
FVM_Result fvm_desktop_shared_install(FVM_Context *context)
{
    const char *format = getenv("FLASHVM_SHARED_OBJECTS_FORMAT");
    if (!format || !*format || !strcmp(format, "flashvm"))
    {
        return fvm_avm1_set_shared_object_storage(context, desktop_shared_storage, 0);
    }
    if (!strcmp(format, "adobe"))
    {
        return fvm_avm1_set_shared_object_storage_ex(context, desktop_shared_storage, adobe_prefix,
            FVM_AVM1_SHARED_SOL_ADOBE);
    }
    return FVM_INVALID_ARGUMENT;
}
