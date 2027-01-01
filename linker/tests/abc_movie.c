/* Copyright (c) 2026 bhgv
 * EN: Check both SWF 9 encodings and rejection before output.
 * RU: Сверить оба представления SWF 9 и отказ до выдачи результата.
 */
#include "swl_swc.h"
#include "../src/swc_tags.h"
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
    unsigned version; /* Expected SWF version / Ожидаемая версия SWF. */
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
        memcmp(data + 1, "WS", 2) != 0 || data[3] != output->version)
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


/* EN: Inspect the named scenes, bound sprite and 130-frame header of a borrowed FWS.
 * RU: Сверить имена сцен, привязанный спрайт и заголовок 130 кадров в заимствованном FWS. */
static int inspect_scene(void *user, const unsigned char *data, size_t size)
{
    unsigned *calls = user;
    ++*calls;
    if (size < 16 || memcmp(data, "FWS\x09", 4))
    {
        return 0;
    }
    size_t cursor = 8 + (5 + 4 * (data[8] >> 3) + 7) / 8;
    const unsigned char rate_frames[] = {0, 24, 130, 0};
    if (cursor + sizeof(rate_frames) > size ||
        memcmp(data + cursor, rate_frames, sizeof(rate_frames)))
    {
        return 0;
    }
    cursor += sizeof(rate_frames);
    const unsigned char scene[] = {2, 0, 'A', 0, 0x81, 1, 'B', 0, 0};
    const unsigned char sprite_id[] = {7, 0};
    const unsigned char binding[] = {1, 0, 7, 0, 'a', '.', 'C', 0};
    int named = 0, sprite = 0, bound = 0;
    while (cursor + 2 <= size)
    {
        const unsigned header = data[cursor] | (unsigned)data[cursor + 1] << 8;
        const unsigned length = header & 63U;
        cursor += 2;
        if (length == 63 || length > size - cursor)
        {
            return 0;
        }
        const unsigned tag = header >> 6;
        if (tag == 86)
        {
            named = length == sizeof(scene) && !memcmp(data + cursor, scene, sizeof(scene));
        }
        else if (tag == WireSprite)
        {
            sprite = length >= sizeof(sprite_id) && !memcmp(data + cursor, sprite_id, sizeof(sprite_id));
        }
        else if (tag == WireSymbolClass)
        {
            bound = sprite && length == sizeof(binding) && !memcmp(data + cursor, binding, sizeof(binding));
        }
        else if (tag == WireFrame)
        {
            return named && bound;
        }
        cursor += length;
    }
    return 0;
}


/* EN: Verify named scenes before frame tags and reject legacy code in either scope.
 * RU: Проверить имена сцен и отклонить действия AVM1 в любой области таймлайна. */
static int scene_links(const SwlAbcBlock *block)
{
    const char prefix[] = "SWLP1 24 130 N 1 A N 130 B T 7 1 F E Y a.C ";
    char plan[sizeof(prefix) + 2 * 130 + 1] = {0};
    char *next = plan + sizeof(prefix) - 1;
    memcpy(plan, prefix, sizeof(prefix) - 1);
    for (unsigned i = 0; i < 130; ++i)
    {
        *next++ = 'F';
        *next++ = ' ';
    }
    *next = 'E';
    unsigned calls = 0;
    char error[128] = {0};
    if (!swl_link_abc_scene(plan, strlen(plan), block, 1, NULL, 0, inspect_scene, &calls, error, sizeof(error)) ||
        calls != 1)
    {
        fprintf(stderr, "AS3 scene offsets differ: %s\n", error);
        return 0;
    }
    const char *rejected[] = {
        "SWLP1 24 1 A 00 F E",
        "SWLP1 24 1 T 2 1 A 00 F E F E",
        "SWLP1 24 1 H 3 2 1 -1 F E",
        "SWLP1 24 2 N 2 B N 1 A F F E",
        "SWLP1 24 1 Y a.C T 7 1 F E F E",
        "SWLP1 24 1 T 7 1 Y a.C F E F E",
        "SWLP1 24 1 T 7 1 F E Y a.C Y a.A F E"
    };
    for (size_t i = 0; i < sizeof(rejected) / sizeof(*rejected); ++i)
    {
        if (swl_link_abc_scene(rejected[i], strlen(rejected[i]), block, 1, NULL, 0,
            inspect_scene, &calls, error, sizeof(error)) || calls != 1)
        {
            fprintf(stderr, "Invalid AS3 timeline reached the writer\n");
            return 0;
        }
    }
    const char avm2_only[] = "SWLP1 24 1 T 7 1 F E Y a.C F E";
    return !swl_link_scene(avm2_only, sizeof(avm2_only) - 1, 0,
                           inspect_scene, &calls, error, sizeof(error)) && calls == 1;
}


/* EN: Check both remapped IDs and retained SOUNDINFO fields in the merged movie.
 * RU: Сверить оба новых ID и сохранённые поля SOUNDINFO в связанном фильме. */
static int inspect_button_sound(void *user, const unsigned char *data, size_t size)
{
    unsigned *calls = user;
    ++*calls;
    size_t cursor = 0;
    if (size < 8 || memcmp(data, "FWS\x09", 4) || !swl_wire_start(data + 8, size - 8, &cursor))
    {
        return 0;
    }
    const unsigned char expected[] = {2, 0, 0, 0, 1, 0, 12, 3, 0, 1, 0, 0, 0, 0, 0, 128, 0, 128, 0, 0, 0, 0};
    const unsigned char binding[] = {1, 0, 2, 0, 'a', '.', 'B', 0};
    int sound = 0, symbol = 0;
    SwlWireTag record;
    while (swl_wire_tag(data + 8, size - 8, &cursor, &record))
    {
        if (record.code == WireButtonSound)
        {
            sound = record.size == sizeof(expected) && !memcmp(record.data, expected, sizeof(expected));
        }
        if (record.code == WireSymbolClass)
        {
            symbol = record.size == sizeof(binding) && !memcmp(record.data, binding, sizeof(binding));
        }
    }
    return sound && symbol;
}


/* EN: Link one in-memory SWC dictionary and reject a non-sound event reference.
 * RU: Связать словарь SWC в памяти и отклонить ссылку события на другой тип ресурса. */
static int button_sound_links(const SwlAbcBlock *entry)
{
    unsigned char storage[] = {
        8, 0, 0, 24, 1, 0, /* RECT, rate and frame count. */
        0x89, 0x03, 6, 0, 4, 2, 0, 0, 0, 128, 129, /* DefineSound, ID 6, PCM fixtures. */
        0x86, 0x08, 9, 0, 0, 0, 0, 0, /* Actionless DefineButton2, ID 9. */
        0x08, 0x13, 1, 0, 9, 0, 'a', '.', 'B', 0, /* SymbolClass for ID 9. */
        0x56, 0x04, 9, 0, 0, 0, 6, 0, 12, 3, 0, 1, 0, 0, 0, 0, 0, 128, 0, 128, 0, 0, 0, 0,
        0x40, 0, 0, 0 /* ShowFrame, End. */
    };
    SwlAbcBlock library_block = {abc, sizeof(abc), "sound-library", 1};
    SwlSwc library = {0};
    library.storage = storage;
    library.storage_size = sizeof(storage);
    library.blocks = &library_block;
    library.block_count = 1;
    library.has_resources = 1;
    const SwlAbcProject project = {entry, 1, &library, 1, NULL, NULL, 0};
    unsigned calls = 0;
    char error[128] = {0};
    if (!swl_link_swc_project(NULL, &project, 0, inspect_button_sound, &calls, error, sizeof(error)) || calls != 1)
    {
        fprintf(stderr, "SWC button sound relocation failed: %s\n", error);
        return 0;
    }
    size_t at = 0;
    SwlWireTag record;
    if (!swl_wire_start(storage, sizeof(storage), &at))
    {
        return 0;
    }
    while (swl_wire_tag(storage, sizeof(storage), &at, &record))
    {
        if (record.code == WireButtonSound)
        {
            storage[(size_t)(record.data - storage) + 4] = 9; /* Sound slot refers to the button. */
            return !swl_link_swc_project(NULL, &project, 0, inspect_button_sound, &calls, error, sizeof(error)) &&
                calls == 1;
        }
    }
    return 0;
}


/* EN: Capture a small complete scene for exact wire comparisons.
 * RU: Скопировать небольшой фильм для точного сравнения форматов. */
typedef struct
{
    unsigned char bytes[2048];
    size_t size;
    unsigned calls;
} SceneMovie;


static int capture_scene(void *user, const unsigned char *data, size_t size)
{
    SceneMovie *movie = user;
    ++movie->calls;
    if (size > sizeof(movie->bytes))
    {
        return 0;
    }
    memcpy(movie->bytes, data, size);
    movie->size = size;
    return 1;
}


/* EN: Check complete FWS/CWS equivalence modulo the version byte, and
 * the declared size of ZWS. The latter uses the shared tested encoder.
 * RU: Сверить FWS/CWS побайтно кроме версии, для ZWS — объявленную
 * длину. Последний использует общий проверенный кодировщик. */
static int scene_encoding(const SceneMovie *reference, const SceneMovie *actual,
    unsigned version, SwlAbcEncoding encoding)
{
    const unsigned char *data = actual->bytes;
    const int compressed = encoding == SWL_ABC_CWS || encoding == SWL_ABC_AIR_CWS;
    const unsigned char signature = encoding == SWL_ABC_ZWS ? 'Z' : compressed ? 'C' : 'F';
    if (actual->calls != 1 || actual->size < 8 || reference->size < 8 ||
        data[0] != signature || memcmp(data + 1, "WS", 2) || data[3] != version ||
        memcmp(data + 4, reference->bytes + 4, 4))
    {
        return 0;
    }
    if (encoding == SWL_ABC_ZWS)
    {
        return actual->size > 17 && (size_t)(data[8] | (uint32_t)data[9] << 8 |
            (uint32_t)data[10] << 16 | (uint32_t)data[11] << 24) == actual->size - 17;
    }
    if (compressed)
    {
        unsigned char body[2048];
        uLongf amount = sizeof(body);
        return uncompress(body, &amount, data + 8, (uLong)(actual->size - 8)) == Z_OK &&
            amount == reference->size - 8 && !memcmp(body, reference->bytes + 8, amount);
    }
    return actual->size == reference->size &&
        !memcmp(data + 8, reference->bytes + 8, reference->size - 8);
}


/* EN: Preserve automatic versions for old callers and require explicit
 * scene targets to cover every authored record. Exercise both project paths.
 * RU: Сохранить автоверсии прежних вызовов; явная версия должна содержать
 * все записи плана. Проверить обе ветви проектов. */
static int scene_targets(const SwlAbcBlock *block)
{
    const char ordinary[] = "SWLP1 24 2 N 1 A N 2 B T 2 1 F E Y a.C F L second F E";
    const char winding[] = "SWLP1 24 1 W 1 16711680 255 -1 -1 255 0 M 0 0 L 10 0 L 10 10 Z ; F E";
    const char *plans[] = {ordinary, winding};
    char error[128] = {0};
    for (unsigned plan_index = 0; plan_index < 2; ++plan_index)
    {
        const char *plan = plans[plan_index];
        const size_t size = strlen(plan);
        const unsigned minimum = 9 + plan_index;
        SceneMovie reference = {{0}, 0, 0};
        if (!swl_link_abc_scene(plan, size, block, 1, "a.Entry", 0,
                capture_scene, &reference, error, sizeof(error)) || reference.bytes[3] != minimum)
        {
            fprintf(stderr, "legacy minimum scene version: %s\n", error);
            return 0;
        }
        const SwlAbcProject project = {block, 1, NULL, 0, "a.Entry", plan, size};
        for (unsigned version = 9; version <= 51; ++version)
        {
            const int air = version > 43;
            const int last = air ? SWL_ABC_AIR_CWS : SWL_ABC_ZWS;
            for (int format = air ? SWL_ABC_AIR_FWS : SWL_ABC_FWS; format <= last; ++format)
            {
                const SwlAbcEncoding encoding = (SwlAbcEncoding)format;
                const int allowed = version >= minimum && (!air || swl_is_air_target(version)) &&
                    (encoding != SWL_ABC_ZWS || (version >= 13 && swl_zws_available()));
                SceneMovie scene = {{0}, 0, 0};
                SceneMovie whole = {{0}, 0, 0};
                SceneMovie reachable = {{0}, 0, 0};
                const int linked = swl_link_abc_scene_ex(plan, size, block, 1, "a.Entry", version, encoding,
                    capture_scene, &scene, error, sizeof(error));
                const int linked_whole = swl_link_swc_project_ex(NULL, &project, version, encoding,
                    capture_scene, &whole, error, sizeof(error));
                const int linked_reachable = swl_link_swc_reachable_ex(NULL, &project, version, encoding,
                    capture_scene, &reachable, error, sizeof(error));
                if (linked != allowed || linked_whole != allowed || linked_reachable != allowed ||
                    scene.calls != (unsigned)allowed || whole.calls != (unsigned)allowed ||
                    reachable.calls != (unsigned)allowed ||
                    (allowed && (!scene_encoding(&reference, &scene, version, encoding) ||
                        !scene_encoding(&reference, &whole, version, encoding) ||
                        !scene_encoding(&reference, &reachable, version, encoding) ||
                        scene.size != whole.size || scene.size != reachable.size ||
                        memcmp(scene.bytes, whole.bytes, scene.size) ||
                        memcmp(scene.bytes, reachable.bytes, scene.size))))
                {
                    fprintf(stderr, "explicit scene %u target %u encoding %d: %s\n",
                        plan_index, version, format, error);
                    return 0;
                }
            }
        }
        SceneMovie rejected = {{0}, 0, 0};
        if (swl_link_abc_scene_ex(plan, size, block, 1, "a.Entry", 0, SWL_ABC_FWS,
                capture_scene, &rejected, error, sizeof(error)) ||
            swl_link_swc_project_ex(NULL, &project, 44, SWL_ABC_FWS,
                capture_scene, &rejected, error, sizeof(error)) ||
            swl_link_swc_reachable_ex(NULL, &project, 13, (SwlAbcEncoding)3,
                capture_scene, &rejected, error, sizeof(error)) || rejected.calls)
        {
            return 0;
        }
    }
    puts("SWL exact SWLP1 target, winding version and project encodings: PASS");
    return 1;
}


/* EN: Inspect the ZWS header; Python independently decodes every body byte.
 * RU: Сверить заголовок ZWS; Python независимо распаковывает каждый байт. */
static int inspect_zws(void *user, const unsigned char *data, size_t size)
{
    Output *output = user;
    ++output->calls;
    return !output->reject && size > 17 && !memcmp(data, "ZWS\015", 4) &&
        data[4] == 8 + 10 + 4 + sizeof(tags) && !data[5] && !data[6] && !data[7] &&
        (size_t)(data[8] | (uint32_t)data[9] << 8 | (uint32_t)data[10] << 16 |
            (uint32_t)data[11] << 24) == size - 17;
}


/* EN: All explicit versions, optional encoder and rejection before writer.
 * RU: Все явные версии, необязательный кодировщик и отказ до writer. */
static int target_versions(const SwlOptions *stage, const SwlAbcBlock *blocks)
{
    char error[128] = {0};
    for (unsigned version = 9; version <= 43; ++version)
    {
        for (int encoding = SWL_ABC_FWS; encoding <= SWL_ABC_CWS; ++encoding)
        {
            Output output = {0, encoding == SWL_ABC_CWS, 0, version};
            if (!swl_link_abc_movie_ex(stage, blocks, 2, "demo.Entry", version,
                    (SwlAbcEncoding)encoding, inspect, &output, error, sizeof(error)) || output.calls != 1)
            {
                fprintf(stderr, "explicit SWF %u encoding %d: %s\n", version, encoding, error);
                return 0;
            }
        }
    }
    for (unsigned version = 42; version <= 52; ++version)
    {
        const int admitted = version == 44 || version == 50 || version == 51;
        for (int format = SWL_ABC_AIR_FWS; format <= SWL_ABC_AIR_CWS; ++format)
        {
            Output air = {0, format == SWL_ABC_AIR_CWS, 0, version};
            if (swl_is_air_target(version) != admitted ||
                swl_link_abc_movie_ex(stage, blocks, 2, "demo.Entry", version,
                    (SwlAbcEncoding)format, inspect, &air, error, sizeof(error)) != admitted ||
                air.calls != (unsigned)admitted)
            {
                return 0;
            }
        }
    }
    Output output = {0, 0, 0, 13};
    if (swl_link_abc_movie_ex(stage, blocks, 2, "demo.Entry", 8, SWL_ABC_FWS, inspect, &output, error, sizeof(error)) ||
        swl_link_abc_movie_ex(stage, blocks, 2, "demo.Entry", 44, SWL_ABC_CWS, inspect, &output, error, sizeof(error)) ||
        swl_link_abc_movie_ex(stage, blocks, 2, "demo.Entry", 12, SWL_ABC_ZWS, inspect, &output, error, sizeof(error)) ||
        swl_link_abc_movie_ex(stage, blocks, 2, "demo.Entry", 13, (SwlAbcEncoding)3, inspect, &output, error, sizeof(error)) ||
        output.calls)
    {
        return 0;
    }
    int have_zws = swl_zws_available();
    if (swl_link_abc_movie_ex(stage, blocks, 2, "demo.Entry", 13, SWL_ABC_ZWS, inspect_zws, &output,
            error, sizeof(error)) != have_zws || output.calls != (unsigned)have_zws)
    {
        fprintf(stderr, "explicit ZWS contract: %s\n", error);
        return 0;
    }
    if (have_zws)
    {
        output.reject = 1;
        if (swl_link_abc_movie_ex(stage, blocks, 2, "demo.Entry", 13, SWL_ABC_ZWS, inspect_zws, &output,
                error, sizeof(error)) || output.calls != 2 || strcmp(error, "ZWS writer rejected output"))
        {
            return 0;
        }
    }
    puts("SWL explicit SWF 9..43 FWS/CWS and optional ZWS: PASS");
    return 1;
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
        Output output = {0, compressed, 0, 9};
        if (!swl_link_abc_movie(&options, blocks, 2, "demo.Entry", compressed, inspect, &output, error, sizeof(error)) ||
            output.calls != 1)
        {
            fprintf(stderr, "SWF 9 output differs: %s\n", error);
            return 1;
        }
    }
    if (!target_versions(&options, blocks))
    {
        return 1;
    }
    Output output = {0, 0, 1, 9};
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
    return scene_links(&blocks[0]) && scene_targets(&blocks[0]) && button_sound_links(&blocks[0]) ? 0 : 1;
}
