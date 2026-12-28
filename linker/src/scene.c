/* Copyright (c) 2026 bhgv
 * EN: Link one prepared root timeline and its dictionary in memory.
 * RU: Собирать в памяти подготовленный корневой таймлайн и словарь.
 */
#include "scene.h"
#include <stdlib.h>
#include <string.h>

#define SWL_TAG_SYMBOL_CLASS 76U     /* SymbolClass, SWF 9. */
#define SWL_TAG_SCENE_LABEL_DATA 86U /* DefineSceneAndFrameLabelData, SWF 9. */
#define SWL_ENCODED_PAYLOAD 0x7fU    /* Data bits of an EncodedU32 group. / Биты данных. */
#define SWL_ENCODED_CONTINUES 0x80U  /* More EncodedU32 bytes follow. / Продолжение числа. */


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


/* EN: Write the unsigned SWF scene count or offset in low seven-bit groups.
 * RU: Записать число сцен или смещение группами по семь младших битов. */
static void encoded_uint(Buffer *body, unsigned value)
{
    while (value > SWL_ENCODED_PAYLOAD)
    {
        swl_byte(body, (value & SWL_ENCODED_PAYLOAD) | SWL_ENCODED_CONTINUES);
        value >>= 7;
    }
    swl_byte(body, value);
}


/* EN: Consume the optional leading SWLP1 scene declarations. Preserve the
 * first timeline record for the normal parser and emit standard SWF 9 offsets.
 * RU: Прочитать необязательные начальные декларации сцен SWLP1. Оставить
 * первую запись таймлайна штатному разбору, записать смещения по SWF 9. */
static void named_scenes(SceneInput *input, Buffer *movie, unsigned frames)
{
    Buffer records = {0};
    unsigned count = 0, previous = 0;
    while (!input->failed && !records.failed)
    {
        const char *before = input->at;
        const char *record;
        size_t length;
        if (!swl_scene_token(input, &record, &length) || length != 1 || *record != 'N')
        {
            input->at = before;
            break;
        }
        const unsigned frame = swl_scene_int(input, 1, (int)frames);
        if (input->failed || frame <= previous)
        {
            input->failed = 1;
            break;
        }
        encoded_uint(&records, frame - 1);
        swl_scene_name(input, &records, 0);
        previous = frame;
        ++count;
    }
    if (records.failed)
    {
        movie->failed = 1;
    }
    if (count && !input->failed && !movie->failed)
    {
        Buffer payload = {0};
        encoded_uint(&payload, count);
        swl_bytes(&payload, records.data, records.size);
        encoded_uint(&payload, 0); /* Frame labels use their timeline records. / Метки идут в таймлайне. */
        append(movie, SWL_TAG_SCENE_LABEL_DATA, &payload);
        free(payload.data);
    }
    free(records.data);
}


/* EN: Read a root or sprite timeline with its exact frame count. A single
 * reusable tag body is borrowed per scope. The authored plan hoists all
 * definitions to the root, so a nested sprite cannot grow parser recursion.
 * RU: Прочитать таймлайн с точным числом кадров. Тело тега переиспользуется
 * в каждой области. Определения вынесены в корень и не углубляют рекурсию. */
static void timeline(SceneInput *input, Buffer *output, unsigned frames, int sprite, int avm2)
{
    Buffer body = {0};
    const char *word;
    size_t length;
    unsigned unbound_sprite = 0;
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
            unbound_sprite = swl_scene_int(input, 1, 65535);
            swl_word(&body, unbound_sprite);
            unsigned count = swl_scene_int(input, 1, 65535);
            swl_word(&body, count);
            timeline(input, &body, count, 1, avm2);
            append(output, 39, &body);
            continue;
        }
        if (code == 'Y' && avm2 && unbound_sprite)
        {
            swl_word(&body, 1);
            swl_word(&body, unbound_sprite);
            swl_scene_name(input, &body, 0);
            if (input->failed)
            {
                break;
            }
            append(output, SWL_TAG_SYMBOL_CLASS, &body);
            unbound_sprite = 0;
            continue;
        }
        unbound_sprite = 0;
        if (sprite && (!code || !strchr("PDLAFE", code)))
        {
            break;
        }
        if (avm2 && (code == 'A' || code == 'H'))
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
        if (tag == SWL_SCENE_WINDING_TAG && !output->failed)
        {
            /* Shape definitions are root-only; output is the FWS buffer here. */
            output->data[3] = SWL_SCENE_WINDING_VERSION;
        }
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


/* EN: Stage the borrowed plan and optional ABC sequence in one output buffer.
 * RU: Собрать заимствованный план и необязательные блоки ABC в одном буфере. */
static int link_scene(const void *plan, size_t size, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, unsigned target, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity)
{
    if (!plan || !size || size > SWL_SCENE_PLAN_LIMIT || !writer ||
        (!target && compressed != 0 && compressed != 1))
    {
        return swl_fail(error, capacity, "invalid scene plan or link options");
    }
    if (target && !swl_validate_abc_target(target, (SwlAbcEncoding)compressed, error, capacity))
    {
        return 0;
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
    const int avm2 = blocks != NULL;
    const unsigned char header[8] = {'F', 'W', 'S', avm2 ? 9 : 8, 0, 0, 0, 0};
    const double stage[4] = {0, 0, 1000, 600};
    const unsigned char attributes[4] = {avm2 ? SWL_SWF_AS3 : 0, 0, 0, 0};
    const unsigned char white[3] = {255, 255, 255};
    swl_bytes(&output, header, sizeof(header));
    swl_scene_rect(&output, stage);
    swl_word(&output, fps * 256);
    swl_word(&output, frames);
    swl_tag(&output, 69, attributes, sizeof(attributes));
    swl_tag(&output, 9, white, sizeof(white));
    if (avm2)
    {
        named_scenes(&input, &output, frames);
        if (!swl_abc_tags(&output, blocks, count, document_class, error, capacity))
        {
            free(output.data);
            return 0;
        }
    }
    timeline(&input, &output, frames, 0, avm2);
    if (input.failed || output.failed || swl_scene_token(&input, &word, &length))
    {
        free(output.data);
        return swl_fail(error, capacity, output.failed ? "scene SWF exceeds 4 MiB or allocation failed" :
            avm2 ? "invalid AS3 scene geometry, timeline or AVM1 action record" :
                "invalid scene geometry or timeline");
    }
    /* EN: The parser tracked the minimum wire version; only now select an
     * exact target. Legacy entries keep their historical automatic promotion.
     * RU: Парсер определил минимальную версию; теперь выбрать точную.
     * Старые входы сохраняют прежнее автоматическое повышение. */
    if (target)
    {
        if (target < output.data[3])
        {
            free(output.data);
            return swl_fail(error, capacity, "scene records require a higher SWF target");
        }
        output.data[3] = (unsigned char)target;
        return swl_finish_movie(&output, compressed, writer, user, error, capacity);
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


/* EN/RU: See swl.h. / См. swl.h. */
int swl_link_scene(const void *plan, size_t size, int compressed, SwlWriter writer,
    void *user, char *error, size_t capacity)
{
    return link_scene(plan, size, NULL, 0, NULL, 0, compressed, writer, user, error, capacity);
}


/* EN/RU: See swl.h. / См. swl.h. */
int swl_link_abc_scene(const void *plan, size_t size, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, int compressed, SwlWriter writer, void *user, char *error, size_t capacity)
{
    if (!blocks || !count)
    {
        return swl_fail(error, capacity, "missing scene ABC blocks");
    }
    return link_scene(plan, size, blocks, count, document_class, 0, compressed, writer, user, error, capacity);
}


/* EN/RU: See swl.h. / См. swl.h. */
int swl_link_abc_scene_ex(const void *plan, size_t size, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, unsigned swf_version, SwlAbcEncoding encoding,
    SwlWriter writer, void *user, char *error, size_t capacity)
{
    if (!blocks || !count)
    {
        return swl_fail(error, capacity, "missing scene ABC blocks");
    }
    if (!swf_version)
    {
        return swl_fail(error, capacity, "invalid ABC movie target or options");
    }
    return link_scene(plan, size, blocks, count, document_class, swf_version,
        encoding, writer, user, error, capacity);
}
