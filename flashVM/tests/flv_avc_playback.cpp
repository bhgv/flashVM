/* Copyright (c) 2026 bhgv
 * EN: Check decoded presentation order, progressive EOF and IDR seek with actual AVC.
 * RU: Проверить порядок показа, прогрессивный EOF и IDR-перемотку на реальном AVC.
 */
#include "flv_avc_fixture.hpp"
#include "../src/standard/connection/flv_playback.hpp"
#include "../src/multimedia/video/avc_decoder.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace
{
using namespace flv_avc_test;


/* EN: Advance the existing owner path until the requested timestamp is settled.
 * RU: Продвинуть штатный путь владельца до указанной отметки. */
bool settle(FVM_Context *context, FVM_FLVPlayback &media, double time)
{
    for (unsigned int poll = 0; poll < 64; ++poll)
    {
        bool changed = false;
        if (media.advance(context, time, changed) != FVM_OK)
        {
            return false;
        }
        if (media.caught_up(time))
        {
            return true;
        }
    }
    return false;
}


/* EN: Verify dimensions and the actual decoded center pixel of one frame.
 * RU: Проверить размер и действительный центральный пиксель кадра. */
bool picture(const FVM_FLVPlayback &media, size_t index)
{
    return media.width == Width && media.height == Height &&
        media.pixels.size() == Width * Height * 4 &&
        color(media.pixels.begin() + (Width * (Height / 2) + Width / 2) * 4, index);
}


/* EN: Feed consecutive small parts across headers, NALs and backwards links.
 * RU: Подать небольшие части через границы заголовков, NAL и обратных ссылок. */
bool chunks(FVM_Context *context, FVM_FLVPlayback &media, const Bytes &file, size_t end)
{
    size_t cursor = 0;
    while (cursor < end)
    {
        const size_t count = std::min(static_cast<size_t>(1 + cursor % 37), end - cursor);
        if (media.append(context, &file[cursor], count, false) != FVM_OK)
        {
            return false;
        }
        cursor += count;
        if (media.ready() && !media.origin)
        {
            media.origin = media.first_time();
        }
    }
    return true;
}


/* EN: Check one complete source against the independent raw frame sequence.
 * RU: Проверить полный источник по независимой последовательности исходных кадров. */
bool complete(FVM_Context *context, FVM_FLVPlayback &media)
{
    if (media.frames.size() != FrameCount || media.avc.keys.size() != 2)
    {
        return false;
    }
    const double first = media.frames[0].presentation - media.origin;
    const double last = first + (FrameCount - 1) * Period;
    bool reordered = false;
    for (size_t i = 1; i < media.frames.size(); ++i)
    {
        reordered = reordered || media.frames[i].presentation < media.frames[i - 1].presentation;
    }
    if (!reordered || media.end_time() != last || media.playback_complete())
    {
        return false;
    }
    if (first > 0 && (!settle(context, media, first - 1) || !media.pixels.empty()))
    {
        return false;
    }
    for (size_t i = 0; i < FrameCount; ++i)
    {
        const double time = first + i * Period;
        if (i && (!settle(context, media, time - 1) || !picture(media, i - 1)))
        {
            std::fprintf(stderr, "AVC early frame at %lu\n", static_cast<unsigned long>(i));
            return false;
        }
        if (!settle(context, media, time) || !picture(media, i))
        {
            std::fprintf(stderr, "AVC presentation mismatch at %lu (time %.0f)\n",
                static_cast<unsigned long>(i), time);
            return false;
        }
    }
    if (!media.playback_complete() || media.decoded_frames != FrameCount)
    {
        return false;
    }
    const double second_key = first + 6 * Period;
    if (media.seek(second_key + Period) != second_key ||
        !settle(context, media, second_key) || !picture(media, 6) ||
        !settle(context, media, second_key + Period) || !picture(media, 7))
    {
        return false;
    }
    if (media.seek(0) != 0 || !settle(context, media, 0) ||
        (first > 0 && !media.pixels.empty()) ||
        !settle(context, media, first) || !picture(media, 0))
    {
        return false;
    }
    return true;
}


/* EN: Announce EOF only after the last partial tag; do not drain delayed pictures early.
 * RU: Сообщить EOF после последнего неполного тега; не сбрасывать задержанные кадры раньше. */
bool progressive(FVM_Context *context, const Bytes &file)
{
    FVM_FLVPlayback media;
    const size_t tail = file.size() - 3;
    if (!chunks(context, media, file, tail) || !media.ready() || media.avc.final || media.avc.eos)
    {
        return false;
    }
    const double first = media.frames[0].presentation - media.origin;
    if (!settle(context, media, first) || !picture(media, 0) ||
        !settle(context, media, media.end_time(false)) || media.playback_complete() ||
        media.avc.draining)
    {
        return false;
    }
    if (media.append(context, &file[tail], file.size() - tail, true) != FVM_OK ||
        !media.avc.final || !settle(context, media, media.end_time()) ||
        !media.playback_complete() || media.decoded_frames != FrameCount ||
        !picture(media, FrameCount - 1))
    {
        return false;
    }
    return true;
}
}


/* EN: Require the selected decoder profile; never count a missing decoder as MEDIA success.
 * RU: Требовать выбранный профиль; не считать отсутствие декодера успехом MEDIA. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    const Bytes file = read_fixture(argv[1]);
    const bool require_media = !std::strcmp(argv[2], "MEDIA");
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Config config;
    if (file.size() < 32 || (require_media != fvm_avc_decoder_has()) ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool ok;
    {
        FVM_FLVPlayback media;
        const FVM_Result read = media.append(context, &file[0], file.size(), true);
        media.origin = media.first_time();
        ok = require_media ? read == FVM_OK && complete(context, media) && progressive(context, file) :
            read == FVM_UNSUPPORTED && !media.ready() && !media.decoder;
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    std::printf("%s FLV AVC %s (source-generated B frames, delayed EOF and rewind)\n",
                ok ? "PASS" : "FAIL", require_media ? "MEDIA" : "NO_MEDIA");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
