/* Copyright (c) 2026 bhgv
 * EN: Check decoded FLV audio timing, PCM values and owner-to-mixer delivery.
 * RU: Проверить временные метки FLV, значения PCM и выдачу из VM в микшер.
 */
#include "../src/standard/connection/flv_playback.hpp"
#include "../src/multimedia/audio/flv_codec.hpp"
#include "../src/swf/script_sound.h"
#include "../src/swf/sound_mp3.hpp"
#include "swf_mp3_fixture.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{


/* EN: Stop the test with the failed condition. / RU: Остановить тест с описанием нарушенного условия. */
void check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Hold a native voice and the host's observable command counts.
 * RU: Хранить нативный голос и счётчики видимых команд хоста. */
struct Output
{
    FVM_SWFSoundVoice *voice; /* Host-owned PCM snapshot. */
    unsigned long instance;  /* Numeric identity of the most recently adopted voice. */
    unsigned starts;         /* Successful snapshot count. */
    unsigned stops;          /* Matching stop commands. */


    /* EN: Prepare an idle host. / RU: Подготовить бездействующий хост. */
    Output() : voice(0), instance(0), starts(0), stops(0)
    {
    }
};


/* [GC:] EN: Exercise the actual PCM source preparation, using no native device.
 * RU: Проверить реальную подготовку источника PCM без нативного устройства. */
FVM_Result sound(FVM_Context *context, FVM_Object *, FVM_ScriptSoundRequest *request, void *userdata)
{
    Output &out = *static_cast<Output *>(userdata);
    if (request->operation == FVM_SCRIPT_SOUND_START)
    {
        if (out.voice || !request->pcm || request->sound_id || !request->instance)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = fvm_script_sound_open(context, request, 256 * 1024, &out.voice);
        if (result == FVM_OK)
        {
            out.instance = request->instance;
            ++out.starts;
        }
        return result;
    }
    if (request->instance != out.instance)
    {
        return FVM_OK;
    }
    if (request->operation == FVM_SCRIPT_SOUND_STOP)
    {
        fvm_swf_sound_voice_close(out.voice);
        out.voice = 0;
        ++out.stops;
    }
    else if (request->operation == FVM_SCRIPT_SOUND_POSITION && out.voice)
    {
        request->seconds = 0;
    }
    return FVM_OK;
}


/* EN: Consume the entire adopted voice and release native ownership.
 * RU: Прочитать весь принятый голос и освободить нативную память. */
size_t consume(Output &out, short *pcm, size_t values)
{
    FVM_SWFSoundVoiceInfo info;
    info.struct_size = sizeof(info);
    size_t read = 0;
    check(out.voice && fvm_swf_sound_voice_info(out.voice, &info) == FVM_OK &&
        fvm_swf_sound_voice_read(out.voice, info.frames_per_play, pcm, values, &read) == FVM_OK, "read the voice");
    fvm_swf_sound_voice_close(out.voice);
    out.voice = 0;
    return read;
}


/* EN: Verify PCM conversion, timestamp gaps, seek, stop, and publish before EOF.
 * RU: Проверить преобразование PCM, паузы между метками, перемотку, остановку и выдачу до конца файла. */
void raw_pcm(FVM_Context *context, Output &output)
{
    FVM_FLVAudio audio;
    const unsigned char first[] = {0x30, 0, 128, 255};
    const unsigned char next[] = {0x30, 65, 128};
    check(audio.append(context, first, sizeof(first), 50) == FVM_OK && audio.has_samples() &&
        audio.first_time() == 50 && audio.end_time(50) > 0, "PCM supports the 5.5 kHz unsigned format");
    check(audio.play(context, 0, 49, 0, false) == FVM_OK && !output.voice, "audio cannot start before its FLV time");
    check(audio.play(context, 0, 50.4, 0, false) == FVM_OK && output.voice,
        "first PCM starts before EOF even when the owner polls late");
    check(audio.append(context, next, sizeof(next), 52) == FVM_OK, "append another timestamp");
    check(audio.play(context, 0, 52, 0, false) == FVM_OK && output.starts == 1, "do not overlap mixer voices");
    short samples[32];
    check(consume(output, samples, 32) == 3 && samples[0] == -32768 && !samples[1] && samples[2] == 32512,
        "unsigned PCM expands exactly");
    check(audio.play(context, 0, 52, 0, true) == FVM_OK && output.voice, "resume from the preceding source boundary");
    check(consume(output, samples, 32) == 10 && !samples[0] && !samples[7] &&
        samples[8] == (65 - 128) * 256 && !samples[9] && audio.finished(), "timestamp gaps become silence");
    check(audio.stop(context, 0) == FVM_OK && output.stops == 1, "stop the last numeric identity");
    audio.seek(0.4, 50);
    check(audio.play(context, 0, 0.4, 50, true) == FVM_OK && output.voice &&
        consume(output, samples, 32) == 11 && samples[0] == 32512, "seek to an exact decoded sample");
    audio.reset();
    audio.seek(2, 50);
    check(audio.append(context, first, sizeof(first), 50) == FVM_OK &&
        audio.play(context, 0, 2, 50, false) == FVM_OK && !output.voice,
        "an explicit seek waits for its sample to arrive");
    check(audio.append(context, next, sizeof(next), 52) == FVM_OK &&
        audio.play(context, 0, 2, 50, true) == FVM_OK && consume(output, samples, 32) == 2 &&
        samples[0] == (65 - 128) * 256 && !samples[1], "the delayed packet starts at the explicit seek position");
    audio.reset();
    const unsigned char stereo[] = {0x3f, 0x34, 0x12, 0xcd, 0xab};
    check(audio.append(context, stereo, sizeof(stereo), 0) == FVM_OK &&
        audio.play(context, 0, 0, 0, true) == FVM_OK &&
        consume(output, samples, 32) == 2 && samples[0] == 4660 && samples[1] == -21555,
        "16-bit little-endian PCM retains both signed channels");
}


/* EN: Exercise mixed buffering and subsecond PCM scheduling with decoded S16.
 * RU: Проверить общий буфер и выдачу коротких порций декодированного S16. */
void mixed_tracks(FVM_Context *context, Output &output)
{
    FVM_FLVPlayback playback;
    const unsigned long origin = 100;
    playback.origin = origin;
    const FVM_FLVFrame frame = {0, 3, 0, origin + 80};
    playback.frames.push_back(frame);
    FVM_FLVAudio &audio = playback.audio;
    unsigned char pcm[1 + 2200];
    pcm[0] = 0x30;
    for (size_t i = 1; i < sizeof(pcm); ++i)
    {
        pcm[i] = static_cast<unsigned char>(i % 251);
    }
    check(audio.append(context, pcm, sizeof(pcm), origin) == FVM_OK && playback.end_time(false) == 80 &&
        playback.end_time(true) > 390, "use the shorter buffered track until EOF");
    short samples[1024];
    check(audio.play(context, 0, 0, origin, false, 80) == FVM_OK &&
        consume(output, samples, 1024) == 440 && samples[0] == -32512,
        "do not submit PCM beyond the latest available video timestamp");
    check(audio.play(context, 0, 80, origin, false, 80) == FVM_OK && !output.voice,
        "wait for the common buffered horizon to advance");

    playback.frames[0].time = origin + 275;
    check(audio.play(context, 0, 250, origin, false, playback.end_time(false)) == FVM_OK &&
        consume(output, samples, 1024) == 137 && samples[0] == (pcm[1 + 1378] - 128) * 256,
        "recover from a mixer underrun at the current video sample");
    check(audio.play(context, 0, 200, origin, true, playback.end_time()) == FVM_OK && !output.voice,
        "an early mixer completion must wait for the media clock");
    check(audio.play(context, 0, 275, origin, true, playback.end_time()) == FVM_OK &&
        consume(output, samples, 1024) == 551 && samples[0] == (pcm[1 + 1515] - 128) * 256,
        "at EOF the longer audio track continues by source time");
    check(audio.play(context, 0, 370, origin, true, playback.end_time()) == FVM_OK && output.voice &&
        !audio.finished(true) && audio.finished(false), "delay mixed Play.Stop until the last voice retires");
    check(consume(output, samples, 1024) == 134 &&
        audio.play(context, 0, 400, origin, true, playback.end_time()) == FVM_OK && audio.finished(true),
        "report drained completion on the owner poll");

    audio.reset();
    check(audio.append(context, pcm, sizeof(pcm), origin) == FVM_OK &&
        audio.play(context, 0, 0, origin, false, 250) == FVM_OK && output.voice &&
        audio.play(context, 0, 250, origin, false, 250) == FVM_OK &&
        consume(output, samples, 1024) == 551, "the current voice can outlive the exhausted lead");
    check(audio.play(context, 0, 250, origin, false, 250) == FVM_OK &&
        consume(output, samples, 1024) == 551 && samples[0] == (pcm[1 + 551] - 128) * 256,
        "drain remaining buffered audio after the playhead stops advancing");
}


/* EN: Compare assembly of separate MPEG tags against an independent PCM oracle.
 * RU: Сравнить сборку отдельных MPEG-тегов с эталонными PCM-сэмплами. */
void raw_mp3(FVM_Context *context, Output &output)
{
    FVM_FLVAudio audio;
    const mp3_fixture::Fixture &fixture = mp3_fixture::fixtures[0];
    unsigned char tag[1500];
    tag[0] = 0x2f; /* MPEG header geometry must take precedence over these stereo/rate flags. */
    size_t offset = 0, frames = 0;
    while (offset < fixture.size)
    {
        FVM_SWFMP3Frame packet;
        check(fvm_swf_mp3_probe(fixture.data + offset, fixture.size - offset, &packet) == FVM_OK &&
            packet.bytes < sizeof(tag), "find the next bounded MPEG packet");
        std::memcpy(tag + 1, fixture.data + offset, packet.bytes);
        const unsigned long time = static_cast<unsigned long>(frames * 1000.0 / fixture.rate + 0.5);
        check(audio.append(context, tag, packet.bytes + 1, time) == FVM_OK, "retain reservoir history across FLV tags");
        frames += packet.samples;
        offset += packet.bytes;
    }
    check(frames == fixture.frames, "complete MPEG sample count");
    short pcm[8192];
    size_t written = 0;
    while (!audio.finished())
    {
        check(audio.play(context, 0, 0, 0, true) == FVM_OK && output.voice, "prepare a bounded MP3 voice");
        written += consume(output, pcm + written, sizeof(pcm) / sizeof(*pcm) - written);
    }
    check(written == fixture.frames, "all MPEG samples sent once");
    for (size_t i = 0; i < sizeof(mp3_fixture::positions) / sizeof(*mp3_fixture::positions); ++i)
    {
        const long value = pcm[mp3_fixture::positions[i]];
        check(std::labs(value - fixture.golden[i]) <= 2, "independent MPEG golden sample");
    }
}


/* EN: Decode two AAC-LC blocks with the optional native codec and compare source-rate PCM.
 * RU: Декодировать два блока AAC-LC дополнительным кодеком и сравнить PCM исходной частоты. */
void raw_aac(FVM_Context *context, Output &output)
{
    /* FFmpeg's AAC encoder generated a 523.25 Hz mono sine at 8 kHz, 10 kbps.
     * Its independent FLV demuxer and PCM decoder supplied the reference samples. */
    const unsigned char config[] = {
        0xaf, 0x00, 0x15, 0x88, 0x56, 0xe5, 0x00,
    };
    const unsigned char first[] = {
        0xaf, 0x01, 0xde, 0x02, 0x00, 0x4c, 0x61, 0x76, 0x63, 0x36, 0x31, 0x2e, 0x31, 0x39, 0x2e,
        0x31, 0x30, 0x31, 0x00, 0x02, 0x38, 0xa5, 0x53, 0xd2, 0xce, 0x3b, 0xbd, 0x7f, 0x5b, 0xba,
        0xdf, 0xce, 0x7e, 0x2e, 0xf9, 0x95, 0xa9, 0x48, 0x88, 0x89, 0x11, 0x20, 0xc5, 0x62, 0x71,
        0x58, 0x9c, 0x56, 0x53, 0xf7, 0xdf, 0xb5, 0xfb, 0xef, 0xda, 0xfd, 0xf7, 0xed, 0x71, 0x58,
        0x9c, 0x56, 0x27, 0x15, 0x89, 0xe3, 0x5c, 0x67, 0x8d, 0x71, 0x9e, 0xad, 0xc6, 0x7f, 0x9d,
        0xfd, 0x1f, 0xeb, 0x7f, 0x57, 0xfa, 0x5f, 0xd5, 0x28, 0x92, 0x89, 0x28, 0x93, 0x46, 0x4d,
        0x29, 0x34, 0xa5, 0xb3, 0x58, 0xe6, 0xb1, 0xd3, 0xb1, 0xd1, 0xb1, 0xd1, 0xb3, 0xd5, 0x96,
        0xcf, 0xad, 0xa3, 0x63, 0xac, 0xae, 0x45, 0x97, 0x7f, 0x4f, 0xd4, 0xff, 0xa7, 0xcc, 0x34,
        0x89, 0x92, 0x86, 0xcf, 0x67, 0xab, 0x2f, 0xcd, 0x5f, 0x9a, 0xbf, 0x35, 0x7e, 0x52, 0xa9,
        0x4a, 0xa7, 0xd5, 0x4a, 0x55, 0x29, 0x54, 0xa5, 0x76, 0x96, 0x06, 0x06, 0x06, 0x06, 0x06,
        0x06, 0x06, 0x36, 0x6e, 0x59, 0x41, 0x81, 0x81, 0x8d, 0x83, 0x03, 0x03, 0x22, 0x96, 0x59,
        0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59,
        0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59,
        0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59,
        0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59,
        0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59,
        0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59,
        0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x59, 0x65, 0x96, 0x5e,
    };
    const unsigned char second[] = {
        0xaf, 0x01, 0x01, 0x10, 0x9c, 0xd9, 0xa8, 0xf5, 0x64, 0x8c, 0x42, 0xe6, 0x8c, 0x67, 0x67,
        0x03, 0xf0, 0xef, 0xc6, 0xff, 0xe9, 0xfe, 0xdf, 0x5c, 0x79, 0xbd, 0x6a, 0xf8, 0xeb, 0xff,
        0xa3, 0xf4, 0xfd, 0x3f, 0xf6, 0x6b, 0xcf, 0x17, 0xab, 0xd7, 0xf1, 0xf3, 0xbf, 0xe3, 0xd7,
        0xfb, 0xe9, 0x60, 0x0c, 0x28, 0x28, 0x29, 0xa6, 0xa0, 0x8e, 0xcd, 0x8d, 0x91, 0xd8, 0xd8,
        0xd9, 0xb1, 0x18, 0xd9, 0x1b, 0x46, 0x31, 0x22, 0x10, 0x92, 0x18, 0xb2, 0xb0, 0x32, 0x08,
        0xf4, 0xfd, 0xf9, 0xf2, 0x78, 0xe1, 0x49, 0x50, 0x8d, 0x05, 0xca, 0x57, 0x8d, 0x76, 0x13,
        0xdd, 0x81, 0xd3, 0x5d, 0x34, 0xac, 0x0b, 0x9e, 0x0e, 0x2f, 0x7e, 0xb8, 0x87, 0x84, 0x63,
        0xe5, 0x0b, 0xcf, 0x46, 0x3e, 0x5f, 0x27, 0x9e, 0x8c, 0x7c, 0xb8, 0xbc, 0xf0, 0x1f, 0x2f,
        0x97, 0x17, 0x9e, 0x79, 0x40, 0x71, 0x9f, 0x89, 0x3c, 0xc7, 0x98, 0x00, 0x1f, 0x22, 0x20,
        0xa6, 0x31, 0x2c, 0x61, 0xce, 0x05, 0x00, 0x95, 0xf7, 0xff, 0x9b, 0x4b, 0x65, 0x31, 0xea,
        0xf2, 0xe8, 0xd4, 0x98, 0xed, 0xe5, 0xd1, 0xda, 0xb8, 0xe7, 0x96, 0x16, 0x78, 0xdd, 0x31,
        0xce, 0x53, 0xc7, 0x60, 0x1e, 0x16, 0xd8, 0xc7, 0x40, 0x1b, 0xad, 0xb0, 0x61, 0x86, 0x18,
        0x7b, 0xef, 0x0b, 0xc2, 0xf0, 0x83, 0x0c, 0x30, 0x8f, 0x0b, 0xc2, 0xf0, 0xbc, 0x20, 0xc0,
        0x78, 0x5e, 0x17, 0x85, 0xca, 0x0f, 0xff, 0x55, 0xff, 0xea, 0x80, 0xff, 0xf5, 0x5f, 0xfe,
        0xab, 0xff, 0xd5, 0x00, 0x7f, 0xfa, 0xaf, 0xff, 0x55, 0xff, 0xea, 0xbf, 0xfd, 0x50, 0x01,
        0xff, 0xea, 0xbf, 0xfd, 0x57, 0xff, 0xaa, 0xff, 0xf5, 0x5f, 0xfe, 0xab, 0x80,
    };
    FVM_FLVCodec *have = 0;
    const FVM_Result available = fvm_flv_aac_open(config + 2, sizeof(config) - 2, &have);
    fvm_flv_codec_close(have);
    FVM_FLVAudio audio;
    check(audio.append(context, config, sizeof(config), 0) == FVM_OK &&
        audio.append(context, first, sizeof(first), 0) == FVM_OK, "AAC handles configuration followed by a raw tag");
    if (available == FVM_UNSUPPORTED)
    {
        check(!audio.has_samples(), "build without an AAC decoder skips the track");
        return;
    }
    check(available == FVM_OK && audio.append(context, second, sizeof(second), 128) == FVM_OK,
        "AAC decoder keeps history between consecutive access units");
    check(audio.has_samples() && audio.play(context, 0, 0, 0, true) == FVM_OK && output.voice,
        "AAC samples reach the same native voice path");
    short pcm[2048];
    const size_t first_count = consume(output, pcm, sizeof(pcm) / sizeof(*pcm));
    check(audio.play(context, 0, 0, 0, true) == FVM_OK && output.voice &&
        first_count + consume(output, pcm + first_count, sizeof(pcm) / sizeof(*pcm) - first_count) == 2048,
        "two AAC-LC blocks produce 2048 sample frames");
    const size_t indices[] = {31, 128, 500, 1000, 1100, 1300, 1450, 1900, 2047};
    const short golden[] = {6, -13, -95, 84, -609, 1386, -3140, 3794, -1957};
    for (size_t i = 0; i < sizeof(indices) / sizeof(*indices); ++i)
    {
        check(std::labs(static_cast<long>(pcm[indices[i]]) - golden[i]) <= 3,
            "independent AAC golden sample");
    }
}


/* EN: Decode the first complete FLV tag as it arrives, even before EOF.
 * RU: Декодировать первый полный тег FLV сразу по получении, до завершения загрузки. */
void raw_adpcm(FVM_Context *context, Output &output)
{
    /* EN: A hand-packed stereo tag using four-bit codes. Independent FFmpeg FLV decoding
     * yielded the six native samples below.
     * RU: Стереотег с четырёхбитными кодами упакован вручную. Шесть отсчётов сверены с FFmpeg. */
    const unsigned char flv[] = {
        'F', 'L', 'V', 1, 4, 0, 0, 0, 9, 0, 0, 0, 0,
        8, 0, 0, 9, 0, 0, 0, 0, 0, 0, 0,
        0x1f, 0x80, 0xfa, 0x08, 0xfc, 0x18, 0x21, 0x30, 0x00,
        0, 0, 0, 20,
    };
    const short expected[] = {1000, -1000, 1018, -1018, 1020, -1016};
    FVM_FLVPlayback media;
    const size_t split = sizeof(flv) - 5;
    check(media.append(context, flv, split, false) == FVM_OK && !media.ready(),
        "a partial FLV tag cannot publish an ADPCM frame");
    check(media.append(context, flv + split, sizeof(flv) - split, false) == FVM_OK && media.ready(),
        "complete ADPCM plays before HTTP EOF without a video track");
    check(media.audio.play(context, 0, 0, 0, false) == FVM_OK && output.voice,
        "ADPCM reaches the first native PCM voice");
    short pcm[6] = {0};
    check(consume(output, pcm, sizeof(pcm) / sizeof(*pcm)) == sizeof(pcm) / sizeof(*pcm) &&
        std::memcmp(pcm, expected, sizeof(pcm)) == 0, "decode stereo predictors and differential values exactly");
    check(media.append(context, 0, 0, true) == FVM_OK && media.audio.finished(),
        "the final append preserves the exact ADPCM length");
    FVM_FLVAudio audio;
    const unsigned char short_packet[] = {0x1f, 0x80, 0xfa, 0x08, 0xfc, 0x18};
    check(audio.append(context, short_packet, sizeof(short_packet), 0) == FVM_INVALID_ARGUMENT &&
        !audio.has_samples(), "reject an incomplete stereo predictor header");
}


/* EN: Compare native Asao packet conversion with an independent FFmpeg FLV decode.
 * RU: Сравнить преобразование пакетов Asao с независимым декодированием FLV в FFmpeg. */
void raw_nellymoser(FVM_Context *context, Output &output)
{
    /* EN: The first two 64-byte blocks of a 523.25 Hz mono sine at 8 kHz, encoded with
     * FFmpeg's nellymoser encoder. For each fixed-rate selector the SoundRate flags
     * are intentionally misleading.
     * RU: Первые два 64-байтовых блока синусоиды 523,25 Гц, 8 кГц, моно, закодированы
     * в FFmpeg. Для форматов с фиксированной частотой флаги SoundRate намеренно отличаются. */
    unsigned char first[] = {
        0x5f, 0xa0, 0x8c, 0x52, 0x4e, 0x8a, 0x75, 0x39, 0xae, 0xb9, 0xe6, 0x1c, 0x7c, 0xef, 0x41, 0x18,
        0xb7, 0x48, 0xb7, 0x48, 0xb7, 0x48, 0xcf, 0x8a, 0xd3, 0x80, 0x8b, 0x25, 0xf6, 0x0a, 0x2f, 0xf0,
        0xf0, 0xf0, 0xf0, 0x70, 0x66, 0xe6, 0xcc, 0xcc, 0x6c, 0x78, 0x87, 0x77, 0x88, 0x67, 0xa8, 0xdb,
        0x31, 0xe5, 0x6d, 0x41, 0x3d, 0x1b, 0xb7, 0x6d, 0xd3, 0xd2, 0x52, 0xd3, 0x72, 0xff, 0xff, 0xff,
        0x7f,
    };
    const unsigned char second[] = {
        0x5f, 0xc5, 0x9c, 0xb4, 0xd6, 0xbb, 0x7b, 0x20, 0x6a, 0xb1, 0xe5, 0x9a, 0x73, 0xce, 0xc5, 0xa8,
        0x95, 0x53, 0xbc, 0x43, 0x3a, 0x33, 0x4b, 0xbc, 0xdf, 0x54, 0xbf, 0x56, 0x46, 0x57, 0x21, 0xd6,
        0xa8, 0x8c, 0x4a, 0xb5, 0xa4, 0xa4, 0x99, 0x99, 0x39, 0x69, 0x93, 0x6c, 0x17, 0xb1, 0xb8, 0x04,
        0xcd, 0x0a, 0x16, 0x94, 0xab, 0x2a, 0xd3, 0x6b, 0xd2, 0x0a, 0xad, 0xb0, 0xe1, 0xe1, 0xe1, 0xcc,
        0x4c,
    };
    FVM_FLVCodec *backend = 0;
    const FVM_Result available = fvm_flv_nellymoser_open(8000, &backend);
    fvm_flv_codec_close(backend);
    FVM_FLVAudio audio;
    check(audio.append(context, first, sizeof(first), 0) == FVM_OK, "process the first Asao tag");
    if (available == FVM_UNSUPPORTED)
    {
        check(!audio.has_samples(), "skip Asao without the optional decoder");
        return;
    }
    check(available == FVM_OK && audio.end_time(0) == 32, "use the 8 kHz selector and mono geometry");
    check(audio.append(context, second, sizeof(second) - 1, 32) == FVM_INVALID_ARGUMENT &&
        audio.end_time(0) == 32, "a partial block leaves the decoded timeline unchanged");
    check(audio.append(context, second, sizeof(second), 32) == FVM_OK && audio.end_time(0) == 64 &&
        audio.play(context, 0, 0, 0, true) == FVM_OK && output.voice, "preserve overlap between two FLV tags");
    short pcm[512];
    check(consume(output, pcm, sizeof(pcm) / sizeof(*pcm)) == sizeof(pcm) / sizeof(*pcm),
        "two Asao blocks produce 512 mono frames");
    const size_t indices[] = {30, 128, 192, 255, 256, 300, 340, 400, 460, 511};
    const short golden[] = {28, 363, 3813, 3878, 2899, 4172, -3204, -4108, -4016, 1302};
    for (size_t i = 0; i < sizeof(indices) / sizeof(*indices); ++i)
    {
        check(std::labs(static_cast<long>(pcm[indices[i]]) - golden[i]) <= 3,
            "independent Asao golden sample");
    }

    audio.reset();
    first[0] = 0x4f;
    check(audio.append(context, first, sizeof(first), 0) == FVM_OK && audio.end_time(0) == 16,
        "use 16 kHz for the fixed 16 kHz selector");
    audio.reset();
    first[0] = 0x6a;
    const double duration = 256000.0 / 22050;
    check(audio.append(context, first, sizeof(first), 0) == FVM_OK && audio.end_time(0) == duration,
        "use the descriptor rate for the general Nellymoser selector");
}


#include "avm1_flv_audio_mixer.inc"
}


/* EN: Exercise FLV audio with the core's real PCM voice decoder.
 * RU: Проверить звук FLV с настоящей подготовкой голосов PCM ядра. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK, "create a core context");
    Output output;
    check(fvm_script_sound_set_callback(context, sound, &output) == FVM_OK, "bind the owner's PCM sink");
    raw_pcm(context, output);
    raw_mp3(context, output);
    raw_aac(context, output);
    raw_adpcm(context, output);
    raw_nellymoser(context, output);
    mixed_tracks(context, output);
    continuous_audio(context);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}
