/* Copyright (c) 2026 bhgv
 * EN: Convert one immutable S16 span using a rational 44.1 kHz source phase.
 * RU: Преобразовать неизменяемый интервал S16 с рациональной фазой 44,1 кГц.
 */
#include "flashvm/sound_pcm_extract.h"
#include "sound_constants.h"
#include <climits>
#include <cfloat>
#include <cstring>
#include <stdint.h>
#include <limits>

namespace
{
const double S16Scale = 32768.0; /* EN/RU: Signed PCM full scale / Масштаб S16. */


/* EN: Return ceil(frames*outputRate/rate) without overflowing size_t; rate is validated.
 * RU: Вернуть ceil(frames*outputRate/rate) без переполнения size_t; rate уже проверен. */
bool extent(size_t frames, unsigned int rate, size_t &count)
{
    const size_t whole = frames / rate;
    const uint64_t tail = static_cast<uint64_t>(frames % rate) * FVM_SOUND_EXTRACT_RATE;
    const size_t partial = static_cast<size_t>((tail + rate - 1) / rate);
    if (whole > (std::numeric_limits<size_t>::max() - partial) / FVM_SOUND_EXTRACT_RATE)
    {
        return false;
    }
    count = whole * FVM_SOUND_EXTRACT_RATE + partial;
    return true;
}


/* EN: Store one IEEE binary32 sample in requested endian order, even at unaligned output.
 * RU: Записать IEEE binary32 с заданным порядком байтов, даже без выравнивания выхода. */
void put_float(unsigned char *out, float value, bool little)
{
    uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    for (size_t byte = 0; byte < FVM_SOUND_EXTRACT_FLOAT_BYTES; ++byte)
    {
        out[little ? byte : FVM_SOUND_EXTRACT_FLOAT_BYTES - 1 - byte] = static_cast<unsigned char>(bits);
        bits >>= CHAR_BIT;
    }
}
}


/* EN/RU: See sound_pcm_extract.h. / См. sound_pcm_extract.h. */
extern "C" FVM_Result fvm_sound_pcm_extract(const short *pcm, size_t frames, unsigned int rate,
    unsigned int channels, size_t first, size_t length, int little, unsigned char *destination,
    size_t capacity, size_t *written)
{
    if (!written)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *written = 0;
    if (CHAR_BIT != 8 || sizeof(short) != FVM_SWF_SOUND_PCM_BYTES ||
        SHRT_MIN != FVM_SWF_SOUND_SHORT_MIN || SHRT_MAX != FVM_SWF_SOUND_SHORT_MAX ||
        sizeof(float) != FVM_SOUND_EXTRACT_FLOAT_BYTES || FLT_RADIX != 2 || FLT_MANT_DIG != 24 ||
        FLT_MAX_EXP != 128)
    {
        return FVM_UNSUPPORTED;
    }
    if (!rate || rate > FVM_SOUND_EXTRACT_MAX_RATE ||
        (channels != FVM_SWF_SOUND_MONO_CHANNELS && channels != FVM_SWF_SOUND_STEREO_CHANNELS) ||
        (frames && !pcm) || frames > std::numeric_limits<size_t>::max() / sizeof(short) / channels ||
        (little != 0 && little != 1) || (!destination && capacity))
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t total = 0;
    if (!extent(frames, rate, total))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t remaining = first < total ? total - first : 0;
    const size_t count = length < remaining ? length : remaining;
    if (!destination || !count)
    {
        *written = count;
        return FVM_OK;
    }
    if (count > capacity / FVM_SOUND_EXTRACT_FRAME_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* EN: A valid output position maps inside frames, so the integer product
     * is bounded by the validated source extent. Carry phase across each pair.
     * RU: Допустимая позиция выхода лежит внутри frames; целое произведение
     * ограничено проверенным интервалом. Переносить фазу между парами. */
    const uint64_t initial = static_cast<uint64_t>(first % FVM_SOUND_EXTRACT_RATE) * rate;
    size_t source = (first / FVM_SOUND_EXTRACT_RATE) * rate +
        static_cast<size_t>(initial / FVM_SOUND_EXTRACT_RATE);
    unsigned int phase = static_cast<unsigned int>(initial % FVM_SOUND_EXTRACT_RATE);
    for (size_t pair = 0; pair < count; ++pair)
    {
        const size_t next = source < frames - 1 ? source + 1 : source;
        for (size_t channel = 0; channel < FVM_SOUND_EXTRACT_CHANNELS; ++channel)
        {
            const size_t lane = channels == FVM_SWF_SOUND_MONO_CHANNELS ? 0 : channel;
            const double a = pcm[source * channels + lane];
            const double b = pcm[next * channels + lane];
            const double sample = a + (b - a) * phase / FVM_SOUND_EXTRACT_RATE;
            put_float(destination + channel * FVM_SOUND_EXTRACT_FLOAT_BYTES,
                static_cast<float>(sample / S16Scale), little != 0);
        }
        destination += FVM_SOUND_EXTRACT_FRAME_BYTES;
        phase += rate;
        source += phase / FVM_SOUND_EXTRACT_RATE;
        phase %= FVM_SOUND_EXTRACT_RATE;
    }
    *written = count;
    return FVM_OK;
}
