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


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
void dvm_link_scene(const unsigned char *plan, size_t size, int mode, DvmCompileOutput *output)
{
    int ok = mode == DVM_SCENE_BOUNDS ? measure_path(plan, size, output) :
        swl_link_scene(plan, size, mode, copy_movie, output, output->message, sizeof(output->message));
    if (ok)
    {
        output->stage = DVM_COMPILE_OK;
    }
}
