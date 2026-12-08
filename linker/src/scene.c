/* Copyright (c) 2026 bhgv
 * EN: Link one prepared root timeline and its dictionary in memory.
 * RU: Собирать в памяти подготовленный корневой таймлайн и словарь.
 */
#include "scene.h"
#include <stdlib.h>
#include <string.h>


/* EN: Append one bounded tag. The caller retains the reusable body.
 * RU: Добавить тег в пределах бюджета. Тело остаётся у вызывающей стороны. */
static void append(Buffer *movie, unsigned tag, const Buffer *body)
{
    size_t header = body->size < 63 ? 2 : 6;
    if (body->failed || movie->size + header + body->size > SWL_SCENE_MOVIE_LIMIT)
    {
        movie->failed = 1;
        return;
    }
    swl_tag(movie, tag, body->data, body->size);
}


/* EN: Read a root or sprite timeline with its exact frame count. A single
 * reusable tag body is borrowed per scope. The authored plan hoists all
 * definitions to the root, so a nested sprite cannot grow parser recursion.
 * RU: Прочитать таймлайн с точным числом кадров. Тело тега переиспользуется
 * в каждой области. Определения вынесены в корень и не углубляют рекурсию. */
static void timeline(SceneInput *input, Buffer *output, unsigned frames, int sprite)
{
    Buffer body = {0};
    const char *word;
    size_t length;
    while (!input->failed && !output->failed && swl_scene_token(input, &word, &length))
    {
        if (length != 1)
        {
            break;
        }
        char code = *word;
        body.size = 0;
        if (code == 'T' && !sprite)
        {
            swl_word(&body, swl_scene_int(input, 1, 65535));
            unsigned count = swl_scene_int(input, 1, 65535);
            swl_word(&body, count);
            timeline(input, &body, count, 1);
            append(output, 39, &body);
            continue;
        }
        if (sprite && (!code || !strchr("PDLAFE", code)))
        {
            break;
        }
        int tag = swl_scene_record(input, &body, code);
        if (tag < 0 || input->failed)
        {
            break;
        }
        if (code == 'F')
        {
            if (!frames)
            {
                break;
            }
            --frames;
        }
        append(output, (unsigned)tag, &body);
        if (code == 'E' && !frames)
        {
            free(body.data);
            return;
        }
        if (code == 'E')
        {
            break;
        }
    }
    free(body.data);
    input->failed = 1;
}


/* EN: See swl.h for complete buffer, writer and error ownership.
 * RU: Полные правила владения входом, записью и ошибкой описаны в swl.h. */
int swl_link_scene(const void *plan, size_t size, int compressed, SwlWriter writer,
    void *user, char *error, size_t capacity)
{
    if (!plan || !size || size > SWL_SCENE_PLAN_LIMIT || !writer || (compressed != 0 && compressed != 1))
    {
        return swl_fail(error, capacity, "invalid scene plan or link options");
    }
    const char *text = plan;
    SceneInput input = {text, text + size, 0};
    const char *word;
    size_t length;
    if (!swl_scene_token(&input, &word, &length) || length != 5 || memcmp(word, "SWLP1", 5))
    {
        return swl_fail(error, capacity, "unknown scene plan version");
    }
    unsigned fps = swl_scene_int(&input, 1, 255);
    unsigned frames = swl_scene_int(&input, 1, 65535);
    Buffer output = {0};
    const unsigned char header[8] = {'F', 'W', 'S', 8, 0, 0, 0, 0};
    const double stage[4] = {0, 0, 1000, 600};
    const unsigned char attributes[4] = {0, 0, 0, 0};
    const unsigned char white[3] = {255, 255, 255};
    swl_bytes(&output, header, sizeof(header));
    swl_scene_rect(&output, stage);
    swl_word(&output, fps * 256);
    swl_word(&output, frames);
    swl_tag(&output, 69, attributes, sizeof(attributes));
    swl_tag(&output, 9, white, sizeof(white));
    timeline(&input, &output, frames, 0);
    if (input.failed || output.failed || swl_scene_token(&input, &word, &length))
    {
        free(output.data);
        return swl_fail(error, capacity, output.failed ? "scene SWF exceeds 4 MiB or allocation failed" :
            "invalid scene geometry or timeline");
    }
    unsigned at;
    for (at = 0; at < 4; ++at)
    {
        output.data[4 + at] = (unsigned char)(output.size >> (8 * at));
    }
    if (compressed && !swl_compress_movie(&output, sizeof(header), error, capacity))
    {
        free(output.data);
        return 0;
    }
    int ok = writer(user, output.data, output.size);
    free(output.data);
    return ok ? 1 : swl_fail(error, capacity, "scene output callback failed");
}
