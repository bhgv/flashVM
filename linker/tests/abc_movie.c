/* Copyright (c) 2026 bhgv
 * EN: Check both SWF 9 encodings and rejection before output.
 * RU: Сверить оба представления SWF 9 и отказ до выдачи результата.
 */
#include "swl.h"
#include <stdio.h>
#include <string.h>
#include <zlib.h>

static const unsigned char abc[] = {
    16, 0, 46, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0
}; /* ABC 46.16 with empty pools and program tables. / Пустой ABC 46.16. */

static const unsigned char tags[] = {
    0x44, 0x11, 8, 0, 0, 0,
    0x95, 0x14, 0, 0, 0, 0, 0, 16, 0, 46, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0x99, 0x14, 1, 0, 0, 0, 'b', 'o', 'o', 't', 0, 16, 0, 46, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0x0f, 0x13, 1, 0, 0, 0, 'd', 'e', 'm', 'o', '.', 'E', 'n', 't', 'r', 'y', 0,
    0x40, 0, 0, 0
}; /* Expected root stream with two blocks and ID 0. / Поток с двумя блоками и ID 0. */


typedef struct
{
    unsigned calls; /* Callback count. / Число вызовов. */
    int compressed; /* Expected output encoding. / Ожидаемое сжатие. */
    int reject;     /* Simulate a writer failure when set. / Сымитировать ошибку записи. */
} Output;


/* EN: Check the borrowed header and decoded body of the single output.
 * RU: Сверить заимствованный заголовок и распакованное тело одного результата. */
static int inspect(void *user, const unsigned char *data, size_t size)
{
    Output *output = user;
    ++output->calls;
    unsigned char body[256];
    uLongf length = sizeof(body);
    if (output->reject || size < 8 || data[0] != (output->compressed ? 'C' : 'F') ||
        memcmp(data + 1, "WS\x09", 3) != 0)
    {
        return 0;
    }
    if (output->compressed)
    {
        if (uncompress(body, &length, data + 8, (uLong)(size - 8)) != Z_OK)
        {
            return 0;
        }
    }
    else
    {
        length = (uLongf)(size - 8);
        if (length > sizeof(body))
        {
            return 0;
        }
        memcpy(body, data + 8, length);
    }
    const unsigned char frame[] = {0, 30, 1, 0}; /* 30 fps, one frame. / 30 кадров/с, один кадр. */
    return length == 10 + sizeof(frame) + sizeof(tags) &&
        data[4] == length + 8 && !data[5] && !data[6] && !data[7] &&
        (body[0] >> 3) == 17 && memcmp(body + 10, frame, sizeof(frame)) == 0 &&
        memcmp(body + 10 + sizeof(frame), tags, sizeof(tags)) == 0;
}


/* EN: Exercise ordered blocks, both encodings and failure paths.
 * RU: Проверить порядок блоков, оба представления и пути ошибок. */
int main(void)
{
    const SwlOptions options = {320, 240, 30, 0};
    SwlAbcBlock blocks[] = {{abc, sizeof(abc), NULL, 0}, {abc, sizeof(abc), "boot", 1}};
    char error[128] = {0};
    for (int compressed = 0; compressed <= 1; ++compressed)
    {
        Output output = {0, compressed, 0};
        if (!swl_link_abc_movie(&options, blocks, 2, "demo.Entry", compressed, inspect, &output, error, sizeof(error)) ||
            output.calls != 1)
        {
            fprintf(stderr, "SWF 9 output differs: %s\n", error);
            return 1;
        }
    }
    Output output = {0, 0, 1};
    if (swl_link_abc_movie(NULL, blocks, 2, NULL, 0, inspect, &output, error, sizeof(error)) ||
        output.calls != 1 || strcmp(error, "output callback failed") != 0)
    {
        fprintf(stderr, "SWF 9 writer failure did not propagate\n");
        return 1;
    }
    blocks[1].size = 3;
    if (swl_link_abc_movie(&options, blocks, 2, NULL, 0, inspect, &output, error, sizeof(error)) ||
        output.calls != 1 || strcmp(error, "invalid ABC block or version") != 0)
    {
        fprintf(stderr, "Invalid ABC produced SWF output\n");
        return 1;
    }
    return 0;
}
