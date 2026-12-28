/* Copyright (c) 2026 bhgv
 * EN: Compile a host AS3 project using the same snapshot compiler as DesktopIDE.
 * RU: Собирать AS3-проект хоста тем же компилятором снимков, что в DesktopIDE.
 */
#include "compiler_engine.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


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


/* EN: Compile one document entry and its explicit dependencies into an uncompressed SWF 9.
 * RU: Собрать класс документа и явные зависимости в несжатый SWF 9. */
int main(int argc, char **argv)
{
    if (argc < 3 || (unsigned)(argc - 2) > DVM_AS3_MAX_UNITS)
    {
        fputs("usage: native-as3-movie OUTPUT.swf ENTRY.as3 [DEPENDENCY.as3 ...]\n", stderr);
        return 2;
    }
    DvmAs3Input inputs[DVM_AS3_MAX_UNITS];
    unsigned char *owned[DVM_AS3_MAX_UNITS] = {0};
    size_t count = (size_t)argc - 2;
    int good = 1;
    for (size_t i = 0; i < count; ++i)
    {
        inputs[i].path = argv[i + 2];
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
        dvm_compile_as3_project_ex(inputs, count, 1, 0, 9, DVM_AS3_FWS, &output);
        good = output.stage == DVM_COMPILE_OK && write_movie(argv[1], &output);
        if (output.stage != DVM_COMPILE_OK)
        {
            fputs(output.message, stderr);
            fputc('\n', stderr);
        }
        else if (!good)
        {
            fprintf(stderr, "cannot write AS3 movie %s\n", argv[1]);
        }
        dvm_compile_dispose(&output);
    }
    for (size_t i = 0; i < count; ++i)
    {
        free(owned[i]);
    }
    return good ? 0 : 1;
}
