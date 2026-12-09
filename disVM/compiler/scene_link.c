/* Copyright (c) 2026 bhgv
 * EN: Adapt SWL's borrowed result callback to the compiler service's owned bytes.
 * RU: Скопировать заимствованный результат SWL в буфер сервиса компиляции.
 */
#include "compiler_engine.h"
#include "swl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: Publish bytes/size in the caller's empty output; return zero on allocation failure.
 * RU: Скопировать bytes/size в пустой output; вернуть ноль при ошибке выделения. */
static int copy_movie(void *argument, const unsigned char *bytes, size_t size)
{
    DvmCompileOutput *output = argument;
    output->artifact = malloc(size);
    if (!output->artifact)
    {
        return 0;
    }
    memcpy(output->artifact, bytes, size);
    output->artifact_size = size;
    return 1;
}


/* EN: Write four pixel bounds with enough decimal digits to round-trip.
 * Write an owned reply to output, or leave its artifact empty with a reason.
 * RU: Записать четыре координаты рамки без потери точности. Передать
 * собственный ответ в output либо оставить результат пустым с описанием. */
static int measure_path(const unsigned char *plan, size_t size, DvmCompileOutput *output)
{
    double box[4];
    if (!swl_scene_bounds(plan, size, box))
    {
        strcpy(output->message, "invalid scene path");
        return 0;
    }
    char text[128];
    int count = snprintf(text, sizeof(text), "%.17g %.17g %.17g %.17g", box[0], box[1], box[2], box[3]);
    if (count < 1 || (size_t)count >= sizeof(text) ||
        !copy_movie(output, (const unsigned char *)text, (size_t)count))
    {
        strcpy(output->message, "could not return scene path bounds");
        return 0;
    }
    return 1;
}


/* EN: Hold the borrowed manifest while SWL builds the exact movie pair.
 * RU: Удерживать заимствованный список исходников до сборки пары SWL. */
typedef struct
{
    const char *manifest;     /* Source rows in the copied plan message. */
    size_t size;              /* Exact source manifest length. */
    DvmCompileOutput *output; /* Caller-owned empty output. */
} DebugScene;


/* EN: Copy FWS with optional trailing SWD. The FWS header identifies the split.
 * RU: Скопировать FWS с необязательным SWD. Граница задана в заголовке FWS. */
static int copy_debug(void *argument, const unsigned char *fws, size_t fws_size,
    const unsigned char *swd, size_t swd_size)
{
    DvmCompileOutput *output = argument;
    output->artifact = malloc(fws_size + swd_size);
    if (!output->artifact)
    {
        return 0;
    }
    memcpy(output->artifact, fws, fws_size);
    if (swd_size)
    {
        memcpy(output->artifact + fws_size, swd, swd_size);
    }
    output->artifact_size = fws_size + swd_size;
    return 1;
}


/* EN: Ask the linker to match this FWS and its source manifest before publication.
 * RU: Поручить линкеру сопоставить FWS и список исходников до публикации. */
static int link_symbols(void *argument, const unsigned char *fws, size_t fws_size)
{
    DebugScene *scene = argument;
    return swl_build_swd(fws, fws_size, scene->manifest, scene->size, copy_debug,
        scene->output, scene->output->message, sizeof(scene->output->message));
}


/* EN: Split source rows from the SWLP1 plan at the first blank line.
 * RU: Отделить записи исходников от плана SWLP1 по первой пустой строке. */
static int link_debug(const unsigned char *message, size_t size, DvmCompileOutput *output)
{
    for (size_t split = 0; split + 1 < size; ++split)
    {
        if (message[split] == '\n' && message[split + 1] == '\n')
        {
            DebugScene scene = {(const char *)message, split, output};
            char diagnostics[sizeof(output->message)];
            int ok = swl_link_scene(message + split + 2, size - split - 2, 0,
                link_symbols, &scene, diagnostics, sizeof(diagnostics));
            if (!ok && !output->message[0])
            {
                strcpy(output->message, diagnostics);
            }
            return ok;
        }
    }
    strcpy(output->message, "missing debug source manifest separator");
    return 0;
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_link_scene(const unsigned char *plan, size_t size, int mode, DvmCompileOutput *output)
{
    int ok;
    if (mode == DVM_SCENE_BOUNDS)
    {
        ok = measure_path(plan, size, output);
    }
    else if (mode == DVM_SCENE_DEBUG)
    {
        ok = link_debug(plan, size, output);
    }
    else
    {
        ok = swl_link_scene(plan, size, mode, copy_movie, output, output->message, sizeof(output->message));
    }
    if (ok)
    {
        output->stage = DVM_COMPILE_OK;
    }
}


/* EN: Save separate owned FWS and SWD buffers once the linker matches them.
 * RU: Сохранить раздельные FWS и SWD после сопоставления линкером. */
static int copy_source_pair(void *user, const unsigned char *fws, size_t fws_size,
                            const unsigned char *swd, size_t swd_size)
{
    DvmCompileOutput *pair = user;
    if (!swd_size || fws_size > DVM_COMPILER_MAX_RESULT || swd_size > DVM_COMPILER_MAX_RESULT ||
        !copy_movie(pair, fws, fws_size))
    {
        return 0;
    }
    pair->debug = malloc(swd_size);
    if (!pair->debug)
    {
        return 0;
    }
    memcpy(pair->debug, swd, swd_size);
    pair->debug_size = swd_size;
    return 1;
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
int dvm_link_source_symbols(const unsigned char *source, size_t size, DvmCompileOutput *output)
{
    static const char digits[] = "0123456789abcdef"; /* Hex encoding for the SWL source manifest. */
    char *manifest = malloc(2 + size * 2);
    if (!manifest)
    {
        strcpy(output->message, "could not allocate the source manifest");
        return 0;
    }
    manifest[0] = '1';
    manifest[1] = ' ';
    for (size_t index = 0; index < size; index++)
    {
        manifest[2 + index * 2] = digits[source[index] >> 4];
        manifest[3 + index * 2] = digits[source[index] & 15];
    }
    DvmCompileOutput pair = {0};
    int ok = swl_build_swd(output->artifact, output->artifact_size, manifest, 2 + size * 2,
        copy_source_pair, &pair, output->message, sizeof(output->message));
    free(manifest);
    if (!ok)
    {
        dvm_compile_dispose(&pair);
        return 0;
    }
    dvm_compile_dispose(output);
    output->artifact = pair.artifact;
    output->artifact_size = pair.artifact_size;
    output->debug = pair.debug;
    output->debug_size = pair.debug_size;
    return 1;
}
