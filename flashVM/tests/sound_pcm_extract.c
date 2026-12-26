/* Copyright (c) 2026 bhgv
 * EN: Independently verify stereo float wire values, boundaries and rational seeks.
 * RU: Независимо сверить байты stereo float, границы и рациональные позиции.
 */
#include "flashvm/sound_pcm_extract.h"
#include <stdio.h>
#include <string.h>


/* EN: Report the first failing contract by name to the native CTest log.
 * RU: Вывести имя первого нарушенного контракта в нативный журнал CTest. */
static int check(int ok, const char *name)
{
    if (!ok)
    {
        fprintf(stderr, "PCM extract: %s\n", name);
        return 0;
    }
    return 1;
}


/* EN: Exercise query and output calls using only original numeric PCM test vectors.
 * RU: Проверить запрос числа кадров и запись на собственных числовых PCM-векторах. */
int main(void)
{
    const short mono[] = {-32768, 16384};
    const short stereo[] = {32767, -32768, 123, -456, 0, 0, -8192, 4096, 32767, 1};
    const unsigned char expected[] = {
        0xbf,0x80,0,0, 0xbf,0x80,0,0,
        0xbe,0x80,0,0, 0xbe,0x80,0,0,
        0x3f,0,0,0,    0x3f,0,0,0,
        0x3f,0,0,0,    0x3f,0,0,0
    };
    unsigned char output[65], split[64], little[64];
    size_t written = 91, count = 0, i, j;
    memset(output, 0xa5, sizeof(output));
    if (!check(fvm_sound_pcm_extract(mono, 2, 22050, 1, 0, 99, 0, 0, 0, &written) == FVM_OK &&
        written == 4, "query EOF-clamped count") ||
        !check(fvm_sound_pcm_extract(mono, 2, 22050, 1, 0, 99, 0, output + 1, 32, &written) == FVM_OK &&
        written == 4 && !memcmp(output + 1, expected, sizeof(expected)) && output[0] == 0xa5 &&
        output[33] == 0xa5, "unaligned mono interpolation, repeat, hold last and preserve guards") ||
        !check(fvm_sound_pcm_extract(mono, 2, 22050, 1, 0, 4, 1, little, sizeof(little), &written) == FVM_OK &&
        written == 4, "little endian"))
    {
        return 1;
    }
    for (i = 0; i < sizeof(expected); i += FVM_SOUND_EXTRACT_FLOAT_BYTES)
    {
        for (j = 0; j < FVM_SOUND_EXTRACT_FLOAT_BYTES; ++j)
        {
            if (!check(little[i + j] == expected[i + FVM_SOUND_EXTRACT_FLOAT_BYTES - 1 - j], "byte order"))
            {
                return 1;
            }
        }
    }

    /* EN: Nonintegral 48 kHz rate; separate reads must reproduce the whole span.
     * RU: Некратная частота 48 кГц; отдельные чтения воспроизводят весь интервал. */
    if (!check(fvm_sound_pcm_extract(stereo, 5, 48000, 2, 0, 8, 0, output, sizeof(output), &count) == FVM_OK &&
        count == 5, "fractional-rate extent") ||
        !check(fvm_sound_pcm_extract(stereo, 5, 48000, 2, 0, 2, 0, split, sizeof(split), &written) == FVM_OK &&
        written == 2, "first chunk") ||
        !check(fvm_sound_pcm_extract(stereo, 5, 48000, 2, 2, 8, 0, split + 16, sizeof(split) - 16, &written) == FVM_OK &&
        written == count - 2 && !memcmp(output, split, count * FVM_SOUND_EXTRACT_FRAME_BYTES), "rational random seek"))
    {
        return 1;
    }

    memset(output, 0x5a, sizeof(output));
    if (!check(fvm_sound_pcm_extract(mono, 2, 22050, 1, 0, 4, 0, output, 31, &written) == FVM_INVALID_ARGUMENT &&
        !written, "insufficient output capacity") ||
        !check(fvm_sound_pcm_extract(mono, 2, 0, 1, 0, 4, 0, output, sizeof(output), &written) == FVM_INVALID_ARGUMENT &&
        !written, "invalid source rate") ||
        !check(fvm_sound_pcm_extract(mono, 2, 44100, 3, 0, 4, 0, output, sizeof(output), &written) == FVM_INVALID_ARGUMENT &&
        !written, "invalid geometry") ||
        !check(fvm_sound_pcm_extract(mono, 2, 44100, 1, 0, 4, 2, output, sizeof(output), &written) == FVM_INVALID_ARGUMENT &&
        !written, "invalid endianness") ||
        !check(fvm_sound_pcm_extract(mono, 2, 44100, 1, 9, 3, 0, output, sizeof(output), &written) == FVM_OK &&
        !written, "seek past EOF") ||
        !check(fvm_sound_pcm_extract(0, 0, 44100, 1, 0, 3, 0, output, sizeof(output), &written) == FVM_OK &&
        !written, "empty source") ||
        !check(fvm_sound_pcm_extract(mono, (size_t)-1, 1, 1, 0, 1, 0, 0, 0, &written) == FVM_INVALID_ARGUMENT &&
        !written, "overflowing source extent"))
    {
        return 1;
    }
    for (i = 0; i < sizeof(output); ++i)
    {
        if (!check(output[i] == 0x5a, "rejected or empty call changed output"))
        {
            return 1;
        }
    }
    puts("PCM extract: wire, mono/stereo, seek, capacity and EOF passed");
    return 0;
}
