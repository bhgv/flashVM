/* Copyright (c) 2026 bhgv
 * EN: Drive video track selection and mono PCM from an independent FLV packet.
 * RU: Проверить выбор видеодорожки и моно PCM на независимо заданном FLV.
 */
#include "player9_movie.hpp"
#include "../../ports/thread_port.h"
#include "../../src/swf/script_sound.h"
#include "flashvm/avm1_data.h"
#include "flashvm/jit.h"
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
const unsigned int SampleCount = 4096; /* Keeps PCM active across the guest's first owner turns. */
const unsigned int SampleRate = 11025;  /* FLV PCM descriptor rate. */
const unsigned int FinalPicture = 3;   /* Last picture is at 3 s, after the cadence sample. */


/* EN: Track one counted stream request and the mixer operations issued for it.
 * RU: Учитывать один запрос потока и выданные для него команды микшера. */
struct Host
{
    FVM_Object *target;    /* Borrowed connection target held by the native GET. */
    unsigned long ticket;  /* Exact GET ticket. */
    unsigned long voice;   /* Playback instance controlled by receiveAudio. */
    unsigned int starts;   /* Count of validated PCM opens. */
    unsigned int stops;    /* Count of explicit voice stops. */
    unsigned int routes;   /* Count of updates to a voice already opened by the owner. */
};


/* EN: Append a width-byte network integer to the independent test packet.
 * RU: Добавить сетевое целое число длиной width в независимый тестовый пакет. */
void number(Bytes &packet, unsigned long value, unsigned int width)
{
    while (width)
    {
        --width;
        packet.push_back(static_cast<unsigned char>(value >> (width * 8)));
    }
}


/* EN: Append data as an FLV tag with an ordinary 24-bit millisecond timestamp.
 * RU: Добавить data как запись FLV с обычной 24-битной меткой времени в миллисекундах. */
void tag(Bytes &packet, unsigned char type, unsigned int time, const unsigned char *data, size_t count)
{
    packet.push_back(type);
    number(packet, count, 3);
    number(packet, time, 3);
    number(packet, 0, 4);
    packet.insert(packet.end(), data, data + count);
    number(packet, count + 11, 4);
}


/* EN: Assemble independent ScreenVideo keyframes and a PCM track at time zero.
 * RU: Собрать независимые ключевые кадры ScreenVideo и PCM с начала потока. */
Bytes media()
{
    const unsigned char header[] = {'F', 'L', 'V', 1, 5, 0, 0, 0, 9, 0, 0, 0, 0};
    const unsigned char red[] = {0x13, 0, 1, 0, 1, 0, 11, 0x78, 0x9c, 0x63, 0x60, 0x78,
                                 0x03, 0, 0, 0xef, 0, 0xed};
    Bytes packet(header, header + sizeof(header));
    Bytes audio(1, 0x36); /* Little-endian PCM, 11025 Hz, 16-bit mono. */
    for (unsigned int i = 0; i < SampleCount; ++i)
    {
        audio.push_back(0xe8);
        audio.push_back(0x03);
    }
    tag(packet, 8, 0, &audio[0], audio.size());
    for (unsigned int i = 0; i <= FinalPicture; ++i)
    {
        tag(packet, 9, i * 1000, red, sizeof(red));
    }
    return packet;
}


/* EN: Retain the identity of the expected owner GET for the test packet.
 * RU: Сохранить идентификатор ожидаемого запроса владельца для тестового пакета. */
FVM_Result acquire(FVM_Context *, FVM_Object *target, const FVM_AVM1DataRequestInfo *info,
                   unsigned long serial, void *userdata)
{
    Host &host = *static_cast<Host *>(userdata);
    const char name[] = "tracks.flv";
    if (host.ticket || !serial || info->method != FVM_AVM1_DATA_GET ||
        info->url_size != sizeof(name) - 1 || std::memcmp(info->url, name, sizeof(name) - 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    host.target = target;
    host.ticket = serial;
    return FVM_OK;
}


/* EN: Check PCM and record a stop from receiveAudio before the next owner turn.
 * RU: Сверить PCM и записать остановку из receiveAudio до следующего прохода владельца. */
FVM_Result sound(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *command, void *userdata)
{
    Host &host = *static_cast<Host *>(userdata);
    if (command->operation == FVM_SCRIPT_SOUND_START)
    {
        if (host.starts || !command->instance || !command->pcm || !command->pcm_frames ||
            command->pcm_rate != SampleRate || command->pcm_channels != 1 || command->pcm[0] != 1000 ||
            !command->has_effective_gains || command->effective_gains[FVM_SCRIPT_SOUND_LL] != 0.25 ||
            command->effective_gains[FVM_SCRIPT_SOUND_RR] != 0.5)
        {
            return FVM_INVALID_ARGUMENT;
        }
        ++host.starts;
        host.voice = command->instance;
    }
    if (command->operation == FVM_SCRIPT_SOUND_TRANSFORM)
    {
        if (command->instance != host.voice || !command->has_effective_gains ||
            command->effective_gains[FVM_SCRIPT_SOUND_LL] != 0.75 ||
            command->effective_gains[FVM_SCRIPT_SOUND_RR] != 0.75)
        {
            return FVM_INVALID_ARGUMENT;
        }
        ++host.routes;
    }
    if (command->operation == FVM_SCRIPT_SOUND_POSITION && command->instance == host.voice && !host.stops)
    {
        command->seconds = 0;
    }
    if (command->operation == FVM_SCRIPT_SOUND_STOP && command->instance && command->instance == host.voice)
    {
        ++host.stops;
    }
    command->outcome = FVM_SCRIPT_SOUND_PENDING;
    return FVM_OK;
}


/* EN: Run both track gates through the data and audio owner interfaces.
 * RU: Выполнить оба переключателя дорожек через интерфейсы данных и звука владельца. */
bool exercise(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, const Bytes &packet)
{
    Host host = {};
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, "stream-tracks.swf");
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_data_request_ex(movie.context, acquire, &host);
    }
    if (result == FVM_OK)
    {
        result = fvm_script_sound_set_streaming_callback(movie.context, sound, &host);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK)
    {
        const char location[] = "fixture.flv";
        result = host.ticket ? fvm_avm1_data_update(movie.context, host.target, host.ticket,
            FVM_AVM1_DATA_FINAL_URL, location, sizeof(location) - 1) : FVM_ERROR;
    }
    if (result == FVM_OK)
    {
        result = host.ticket ? fvm_avm1_data_update(movie.context, host.target, host.ticket,
            FVM_AVM1_DATA_COMPLETE, &packet[0], packet.size()) : FVM_ERROR;
    }
    const char *const expected[] = {"track routing 0.5 0.5", "audio only 3 3 false 0", "held without tracks true",
        "restored video true", "display cadence true true", "hidden video false 0", "resumed video true"};
    for (unsigned int i = 0; result == FVM_OK && movie.output.lines.size() < sizeof(expected) / sizeof(*expected) &&
         i < 700; ++i)
    {
        fvm_port_thread_sleep_us(5000);
        result = movie.poll();
        if (result == FVM_OK)
        {
            result = movie.advance();
        }
    }
    if (host.starts != 1 || host.stops != 1 || host.routes != 1)
    {
        std::fprintf(stderr, "FLV PCM operations differed (%u starts, %u routes, %u stops)\n",
                     host.starts, host.routes, host.stops);
        result = FVM_ERROR;
    }
    return movie.match(mode, expected, sizeof(expected) / sizeof(*expected), result);
}
}


/* EN: Execute the Flex variant under the interpreter and available native JIT.
 * RU: Выполнить сборку Flex в интерпретаторе и доступном нативном JIT. */
int main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!input || image.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const Bytes packet = media();
    const bool passed = exercise(runtime, FVM_EXECUTION_INTERPRETER, image, packet) &&
        (!fvm_jit_available() || exercise(runtime, FVM_EXECUTION_JIT, image, packet));
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
