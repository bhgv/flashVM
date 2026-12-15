/* Copyright (c) 2026 bhgv
 * EN: Decode bounded single-frame GIF resources with giflib.
 * RU: Декодировать ограниченные однокадровые GIF с помощью giflib.
 */
#include "swf_image_internal.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#ifdef FVM_HAS_IMAGE_CODECS
#include "gif_lib.h"


/* One bounded input cursor for the GIF C reader. */
typedef struct FVM_ImageInput
{
    const unsigned char *bytes; /* Borrowed immutable input for this decoding call. */
    size_t size;                /* Total number of available input bytes. */
    size_t position;            /* Next byte consumed by a library reader. */
} FVM_ImageInput;


/* Read at most the available GIF bytes without seeking or exposing unbounded memory. */
static int gif_input(GifFileType *gif, GifByteType *dest, int count)
{
    FVM_ImageInput *input = (FVM_ImageInput *)gif->UserData;
    size_t available = input->size - input->position;
    if (count < 0)
    {
        return 0;
    }
    if ((size_t)count > available)
    {
        count = (int)available;
    }
    memcpy(dest, input->bytes + input->position, (size_t)count);
    input->position += (size_t)count;
    return count;
}


/* Preserve giflib's allocation error while treating other decoder failures as malformed input. */
static FVM_Result gif_result(int error)
{
    return error == D_GIF_ERR_NOT_ENOUGH_MEM ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
}
#endif


/* Stream one full-canvas GIF frame without allowing an animated slurp to allocate many images.
 */
FVM_Result fvm_swf_decode_gif(
    const unsigned char *bytes, size_t size, size_t limit, unsigned *width, unsigned *height, unsigned char **pixels)
{
    if (!width || !height || !pixels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *width = *height = 0;
    *pixels = NULL;
    if (!bytes || size < 13 || (memcmp(bytes, "GIF87a", 6) && memcmp(bytes, "GIF89a", 6)))
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_HAS_IMAGE_CODECS
    {
        FVM_ImageInput input;
        GifFileType *gif;
        GifRecordType record;
        GifByteType *extension;
        ColorMapObject *palette;
        unsigned char *output = NULL, *row = NULL;
        FVM_Result result = FVM_INVALID_ARGUMENT;
        int error = 0, code, transparent = NO_TRANSPARENT_COLOR, seen = 0;
        int x, y, pass, start, step;
        size_t count;
        input.bytes = bytes;
        input.size = size;
        input.position = 0;
        gif = DGifOpen(&input, gif_input, &error);
        if (!gif)
        {
            return gif_result(error);
        }
        if (gif->SWidth <= 0 || gif->SHeight <= 0)
        {
            goto cleanup;
        }
        if (gif->SWidth > 2880 || gif->SHeight > 2880)
        {
            result = FVM_UNSUPPORTED;
            goto cleanup;
        }
        count = (size_t)gif->SWidth * gif->SHeight * 4;
        if (limit && count > limit)
        {
            result = FVM_OUT_OF_MEMORY;
            goto cleanup;
        }
        output = (unsigned char *)malloc(count);
        row = (unsigned char *)malloc((size_t)gif->SWidth);
        if (!output || !row)
        {
            result = FVM_OUT_OF_MEMORY;
            goto cleanup;
        }
        for (;;)
        {
            if (DGifGetRecordType(gif, &record) == GIF_ERROR)
            {
                goto library_error;
            }
            if (record == TERMINATE_RECORD_TYPE)
            {
                break;
            }
            if (record == EXTENSION_RECORD_TYPE)
            {
                if (DGifGetExtension(gif, &code, &extension) == GIF_ERROR)
                {
                    goto library_error;
                }
                if (code == GRAPHICS_EXT_FUNC_CODE)
                {
                    if (!extension || extension[0] != 4)
                    {
                        goto cleanup;
                    }
                    if (!seen)
                    {
                        transparent = extension[1] & 1 ? extension[4] : NO_TRANSPARENT_COLOR;
                    }
                }
                while (extension)
                {
                    if (DGifGetExtensionNext(gif, &extension) == GIF_ERROR)
                    {
                        goto library_error;
                    }
                }
                continue;
            }
            if (record != IMAGE_DESC_RECORD_TYPE)
            {
                goto cleanup;
            }
            if (seen)
            {
                result = FVM_UNSUPPORTED;
                goto cleanup;
            }
            /* Check image dimensions before giflib multiplies them in its native long counter. */
            if (input.size - input.position < 9)
            {
                goto cleanup;
            }
            {
                const unsigned char *header = input.bytes + input.position;
                unsigned image_width = header[4] | ((unsigned)header[5] << 8);
                unsigned image_height = header[6] | ((unsigned)header[7] << 8);
                if (header[0] || header[1] || header[2] || header[3] || image_width != (unsigned)gif->SWidth ||
                    image_height != (unsigned)gif->SHeight)
                {
                    result = FVM_UNSUPPORTED;
                    goto cleanup;
                }
            }
            if (DGifGetImageDesc(gif) == GIF_ERROR)
            {
                goto library_error;
            }
            if (gif->Image.Left || gif->Image.Top || gif->Image.Width != gif->SWidth ||
                gif->Image.Height != gif->SHeight)
            {
                result = FVM_UNSUPPORTED;
                goto cleanup;
            }
            palette = gif->Image.ColorMap ? gif->Image.ColorMap : gif->SColorMap;
            if (!palette || palette->ColorCount <= 0 ||
                (transparent != NO_TRANSPARENT_COLOR && transparent >= palette->ColorCount))
            {
                goto cleanup;
            }
            for (pass = 0; pass < (gif->Image.Interlace ? 4 : 1); ++pass)
            {
                static const int starts[4] = {0, 4, 2, 1};
                static const int steps[4] = {8, 8, 4, 2};
                start = gif->Image.Interlace ? starts[pass] : 0;
                step = gif->Image.Interlace ? steps[pass] : 1;
                for (y = start; y < gif->SHeight; y += step)
                {
                    if (DGifGetLine(gif, row, gif->SWidth) == GIF_ERROR)
                    {
                        goto library_error;
                    }
                    for (x = 0; x < gif->SWidth; ++x)
                    {
                        unsigned char *p = output + ((size_t)y * gif->SWidth + x) * 4;
                        GifColorType *color;
                        if (row[x] >= palette->ColorCount)
                        {
                            goto cleanup;
                        }
                        color = palette->Colors + row[x];
                        p[3] = row[x] == transparent ? 0 : 255;
                        p[0] = p[3] ? color->Red : 0;
                        p[1] = p[3] ? color->Green : 0;
                        p[2] = p[3] ? color->Blue : 0;
                    }
                }
            }
            seen = 1;
        }
        if (!seen || input.position != size)
        {
            goto cleanup;
        }
        *width = (unsigned)gif->SWidth;
        *height = (unsigned)gif->SHeight;
        *pixels = output;
        output = NULL;
        result = FVM_OK;
        goto cleanup;
    library_error:
        result = gif_result(gif->Error);
    cleanup:
        (void)DGifCloseFile(gif, &error);
        free(output);
        free(row);
        return result;
    }
#else
    (void)limit;
    return FVM_UNSUPPORTED;
#endif
}
