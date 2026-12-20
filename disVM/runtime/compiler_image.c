/* Copyright (c) 2026 bhgv
 * EN: Inspect a copied scene image with FlashVM's own bounded decoders.
 * RU: Проверить копию растра сцены штатными декодерами FlashVM.
 */
#include "compiler_image.h"
#include "swf_image_internal.h"
#include "swf_jpeg_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* EN: Return format and decoded dimensions in an owned result. Keep no pixels.
 * RU: Вернуть формат и размеры в собственном ответе. Пиксели освободить. */
void dvm_scene_image(const unsigned char *source, size_t size, DvmCompileOutput *output)
{
    const size_t budget = 1048576U * 4U;
    unsigned width = 0, height = 0;
    unsigned char *pixels = NULL;
    const char *format = NULL;
    FVM_Result status = FVM_INVALID_ARGUMENT;
    if (size >= 8 && size <= 196608U)
    {
        if (!memcmp(source, "\211PNG\r\n\032\n", 8))
        {
            format = "png";
            status = fvm_swf_decode_png(source, size, budget, &width, &height, &pixels);
        }
        else if (source[0] == 255 && source[1] == 216)
        {
            format = "jpeg";
            status = fvm_swf_decode_jpeg(source, size, budget, &width, &height, &pixels);
        }
        else if (!memcmp(source, "GIF87a", 6) || !memcmp(source, "GIF89a", 6))
        {
            format = "gif";
            status = fvm_swf_decode_gif(source, size, budget, &width, &height, &pixels);
        }
    }
    free(pixels);
    if (status != FVM_OK)
    {
        strcpy(output->message, "Invalid image or image exceeds the scene budget");
        return;
    }
    char text[48];
    int length = snprintf(text, sizeof(text), "%s|%u|%u", format, width, height);
    if (length <= 0 || (size_t)length >= sizeof(text))
    {
        return;
    }
    output->artifact = malloc((size_t)length);
    if (!output->artifact)
    {
        strcpy(output->message, "Could not return image dimensions");
        return;
    }
    memcpy(output->artifact, text, (size_t)length);
    output->artifact_size = (size_t)length;
    output->stage = DVM_COMPILE_OK;
}
