/* Copyright (c) 2026 bhgv
 * EN: Frame splitting, stale offsets, invalid formats and fail-closed streams.
 * RU: Дробление кадров, устаревшие смещения, неверные форматы и отказ потока.
 */
#include "fake.h"
#include <stdio.h>
#include <string.h>


/* EN: Always cancel this request before admission; state unused.
 * RU: Всегда отменять запрос до допуска; state не используется. */
static int stop(void *state)
{
    (void)state;
    return 1;
}


/* EN: Check both directions with uneven chunks and one incomplete frame.
 * RU: Проверить оба направления с неравными блоками и неполным кадром. */
static int exercise(unsigned channels)
{
    FakePcm fake = {0};
    DvmPcmFormat format = {48000, channels};
    DvmPcmStream *input = dvm_pcm_open(&fake_pcm, &fake, DVM_PCM_CAPTURE, format);
    DvmPcmStream *output = dvm_pcm_open(&fake_pcm, &fake, DVM_PCM_PLAYBACK, format);
    unsigned char bytes[10003];
    unsigned char expected[sizeof(bytes)];
    const size_t chunks[] = {1, 2, 5001, 4999};
    size_t used = 17;
    size_t position = 0;
    int good = input && output;
    for (size_t i = 0; i < sizeof(bytes); ++i)
    {
        expected[i] = (unsigned char)i;
    }
    for (size_t i = 0; good && i < sizeof(chunks) / sizeof(chunks[0]); ++i)
    {
        good = dvm_pcm_recv(input, position, bytes + position, chunks[i], &used, NULL, NULL) &&
            used == chunks[i] &&
            dvm_pcm_send(output, position, bytes + position, chunks[i], &used, NULL, NULL) &&
            used == chunks[i];
        position += chunks[i];
    }
    size_t frame = 2U * channels;
    good = good && position == sizeof(bytes) && !memcmp(bytes, expected, sizeof(bytes)) &&
        fake.read_bytes == ((position + frame - 1) / frame) * frame &&
        fake.written_bytes == position / frame * frame &&
        !dvm_pcm_recv(input, 0, bytes, 1, &used, NULL, NULL) && used == 0 &&
        !dvm_pcm_send(input, position, bytes, 1, &used, NULL, NULL) && used == 0 &&
        !dvm_pcm_recv(input, position, bytes, 1, &used, stop, NULL) && used == 0 &&
        dvm_pcm_recv(input, position, bytes, 1, &used, NULL, NULL) && used == 1;
    fake.fail_send = 1;
    good = good && !dvm_pcm_send(output, position, bytes, frame, &used, NULL, NULL) && used == 0;
    fake.fail_send = 0;
    good = good && !dvm_pcm_send(output, position, bytes, frame, &used, NULL, NULL) && used == 0;
    dvm_pcm_close(input);
    dvm_pcm_close(output);
    return good && fake.opened == 2 && fake.closed == 2;
}


/* EN: Run contract tests for mono/stereo and invalid admission.
 * RU: Выполнить тесты контракта для моно/стерео и неверного допуска. */
int main(void)
{
    DvmPcmFormat bad = {48000, 3};
    if (dvm_pcm_valid(bad) || dvm_pcm_open(&fake_pcm, NULL, DVM_PCM_CAPTURE, bad) ||
        !exercise(1) || !exercise(2))
    {
        fputs("PCM stream contract failed\n", stderr);
        return 1;
    }
    return 0;
}
