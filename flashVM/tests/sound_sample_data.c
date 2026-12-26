/* Copyright (c) 2026 bhgv
 * EN: Verify exact S16 conversion and transactional admission in C89.
 * RU: Проверить точное преобразование S16 и атомарную проверку входа на C89.
 */
#include "flashvm/sound_sample_data.h"
#include <stdio.h>
#include <string.h>

/* EN/RU: Known binary32 words / Известные слова binary32. */
static const unsigned long words[] = {
    0x00000000UL, 0x80000000UL, 0x3f800000UL, 0xbf800000UL,
    0x3f000000UL, 0xbf000000UL, 0x40000000UL, 0xc0000000UL,
    0x7f800000UL, 0xff800000UL, 0x7fc00000UL, 0xffc00000UL,
    0x37800000UL, 0xb7800000UL, 0x377fffffUL, 0xb77fffffUL,
    0x3f7fffffUL, 0xbf7fffffUL, 0x00000001UL, 0x80000001UL
};
static const short expected[] = { /* EN/RU: Independent S16 oracle / Эталон S16. */
    0, 0, 32767, -32768, 16384, -16384, 32767, -32768, 32767, -32768,
    0, 0, 1, -1, 0, 0, 32767, -32768, 0, 0
};


/* EN: Write all known words in the selected order, then compare their PCM.
 * RU: Записать эталонные слова в заданном порядке и сравнить PCM. */
static int samples(int little)
{
    unsigned char data[sizeof(expected) * 2 + 1];
    short output[sizeof(expected) / sizeof(expected[0]) + 1];
    size_t i;
    size_t j;
    size_t frames;
    int more;
    for (i = 0; i < sizeof(words) / sizeof(words[0]); ++i)
    {
        for (j = 0; j < 4; ++j)
        {
            data[1 + i * 4 + (little ? j : 3 - j)] = (unsigned char)(words[i] >> (j * 8));
        }
    }
    output[sizeof(expected) / sizeof(expected[0])] = 123;
    if (fvm_sound_sample_data_pcm(data + 1, sizeof(data) - 1, little,
            output, sizeof(output) / sizeof(output[0]), &frames, &more) != FVM_OK ||
        frames != sizeof(expected) / sizeof(expected[0]) / 2 || more ||
        memcmp(output, expected, sizeof(expected)) ||
        output[sizeof(expected) / sizeof(expected[0])] != 123)
    {
        fprintf(stderr, "binary32 PCM mismatch, endian=%d\n", little);
        return 1;
    }
    return 0;
}


/* EN: Exercise query-only geometry and failed admission, without output edits.
 * RU: Проверить запрос геометрии и ошибки без изменения буфера результата. */
static int geometry(void)
{
    unsigned char data[FVM_SOUND_SAMPLE_DATA_MAX_FRAMES * FVM_SOUND_EXTRACT_FRAME_BYTES];
    size_t frames;
    int more;
    short sample = 42;
    size_t i;
    static const size_t counts[] = {0, 1, 2047, 2048, 8192};
    for (i = 0; i < sizeof(counts) / sizeof(counts[0]); ++i)
    {
        if (fvm_sound_sample_data_pcm(data, counts[i] * FVM_SOUND_EXTRACT_FRAME_BYTES, 0,
            0, 0, &frames, &more) != FVM_OK || frames != counts[i] ||
            more != (counts[i] >= FVM_SOUND_SAMPLE_DATA_MIN_FRAMES))
        {
            fprintf(stderr, "block boundary %lu failed\n", (unsigned long)counts[i]);
            return 1;
        }
    }
    if (fvm_sound_sample_data_pcm(data, 7, 0, &sample, 1, &frames, &more) != FVM_INVALID_ARGUMENT ||
        sample != 42 || frames || more ||
        fvm_sound_sample_data_pcm(data, 8, 0, &sample, 1, &frames, &more) != FVM_INVALID_ARGUMENT ||
        sample != 42 || frames || more ||
        fvm_sound_sample_data_pcm(data, sizeof(data) + 8, 0, 0, 0, &frames, &more) != FVM_INVALID_ARGUMENT ||
        frames || more || fvm_sound_sample_data_pcm(data, 8, 2, 0, 0, &frames, &more) != FVM_INVALID_ARGUMENT ||
        frames || more)
    {
        fprintf(stderr, "non-atomic rejection\n");
        return 1;
    }
    return 0;
}


/* EN: Run both endian and geometry tests. / RU: Запустить оба порядка и границы. */
int main(void)
{
    if (samples(0) || samples(1) || geometry())
    {
        return 1;
    }
    puts("SampleData PCM: both endian orders, rounding, saturation and block bounds passed");
    return 0;
}
