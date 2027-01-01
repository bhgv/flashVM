/* Copyright (c) 2026 bhgv
 * EN: Compile a host AS3 project using the same snapshot compiler as DesktopIDE.
 * RU: Собирать AS3-проект хоста тем же компилятором снимков, что в DesktopIDE.
 */
#include "compiler_engine.h"
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: Read an immutable source snapshot from path. Return an owned buffer or NULL.
 * RU: Прочитать снимок исходника из path. Вернуть собственный буфер либо NULL. */
static unsigned char *read_source(const char *path, size_t *size)
{
    FILE *input = fopen(path, "rb");
    if (!input)
    {
        return NULL;
    }
    long length = fseek(input, 0, SEEK_END) == 0 ? ftell(input) : -1;
    unsigned char *data = NULL;
    if (length >= 0 && (uintmax_t)length < SIZE_MAX && !fseek(input, 0, SEEK_SET))
    {
        data = malloc((size_t)length + 1U);
        if (data && fread(data, 1, (size_t)length, input) != (size_t)length)
        {
            free(data);
            data = NULL;
        }
    }
    if (fclose(input))
    {
        free(data);
        return NULL;
    }
    if (data)
    {
        *size = (size_t)length;
    }
    return data;
}


/* EN: Write the exact compiled movie to the build output path.
 * RU: Записать точные байты собранного фильма в указанный выходной файл. */
static int write_movie(const char *path, const DvmCompileOutput *movie)
{
    FILE *output = fopen(path, "wb");
    if (!output)
    {
        return 0;
    }
    size_t written = fwrite(movie->artifact, 1, movie->artifact_size, output);
    int closed = fclose(output);
    return written == movie->artifact_size && !closed;
}


/* EN: Report the command syntax and return the usage error status.
 * RU: Напечатать синтаксис команды и вернуть код ошибки аргументов. */
static int usage(void)
{
    fputs("usage: native-as3-movie [--swf-version 9..43 | --air-swf-version 44|50|51] [--no-optimize] OUTPUT.swf ENTRY.as3 [DEPENDENCY.as3 ...]\n",
        stderr);
    return 2;
}


/* EN: Compile one document and its explicit dependencies into an uncompressed SWF.
 * RU: Собрать класс документа и явные зависимости в несжатый SWF. */
int main(int argc, char **argv)
{
    unsigned version = DVM_AS3_TARGET_MIN;
    DvmAs3Encoding encoding = DVM_AS3_FWS;
    int seen_version = 0;
    int optimize = 1;
    int output_arg = 1;
    while (output_arg < argc && !strncmp(argv[output_arg], "--", 2))
    {
        const char *option = argv[output_arg++];
        if (!strcmp(option, "--"))
        {
            break;
        }
        if (!strcmp(option, "--no-optimize"))
        {
            optimize = 0;
        }
        else if ((!strcmp(option, "--swf-version") || !strcmp(option, "--air-swf-version")) &&
            !seen_version && output_arg < argc)
        {
            seen_version = 1;
            encoding = !strcmp(option, "--air-swf-version") ? DVM_AS3_AIR_FWS : DVM_AS3_FWS;
            const char *value = argv[output_arg++];
            char *end = NULL;
            errno = 0;
            unsigned long number = strtoul(value, &end, 10);
            if (errno || *value < '1' || *value > '9' || *end || number > UINT_MAX ||
                !dvm_as3_target_available((unsigned)number, encoding))
            {
                fputs("invalid SWF version\n", stderr);
                return usage();
            }
            version = (unsigned)number;
        }
        else
        {
            return usage();
        }
    }
    const int first = output_arg + 1;
    if (first >= argc || (unsigned)(argc - first) > DVM_AS3_MAX_UNITS)
    {
        return usage();
    }
    DvmAs3Input inputs[DVM_AS3_MAX_UNITS];
    unsigned char *owned[DVM_AS3_MAX_UNITS] = {0};
    const size_t count = (size_t)(argc - first);
    int good = 1;
    for (size_t i = 0; i < count; ++i)
    {
        inputs[i].path = argv[first + i];
        owned[i] = read_source(inputs[i].path, &inputs[i].size);
        inputs[i].data = owned[i];
        if (!owned[i])
        {
            fprintf(stderr, "cannot read AS3 source %s\n", inputs[i].path);
            good = 0;
            break;
        }
    }
    if (good)
    {
        DvmCompileOutput output;
        dvm_compile_as3_project_ex(inputs, count, optimize, 0, version, encoding, &output);
        good = output.stage == DVM_COMPILE_OK && write_movie(argv[output_arg], &output);
        if (output.stage != DVM_COMPILE_OK)
        {
            fputs(output.message, stderr);
            fputc('\n', stderr);
        }
        else if (!good)
        {
            fprintf(stderr, "cannot write AS3 movie %s\n", argv[output_arg]);
        }
        dvm_compile_dispose(&output);
    }
    for (size_t i = 0; i < count; ++i)
    {
        free(owned[i]);
    }
    return good ? 0 : 1;
}
