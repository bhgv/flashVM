/* Copyright (c) 2026 bhgv
 * EN: Convert counted binary32 audio to bounded S16 without floating point
 * rounding mode, alignment or host byte order dependencies.
 * RU: Преобразовывать binary32 в ограниченный S16 независимо от округления
 * вещественных чисел, выравнивания и порядка байтов хоста.
 */
#include "flashvm/sound_sample_data.h"
#include "sound_constants.h"
#include <climits>
#include <stdint.h>

namespace
{
const uint32_t SignMask = 0x80000000U; /* EN/RU: Sign / Знак. */
const uint32_t FractionMask = 0x7fffffU; /* EN/RU: Fraction / Мантисса. */
const uint32_t HiddenBit = 0x800000U; /* EN/RU: Normal leading bit / Ведущий бит. */
const unsigned int ExponentShift = 23; /* EN/RU: Exponent offset / Смещение экспоненты. */
const unsigned int ExponentMask = 255; /* EN/RU: Exponent field / Поле экспоненты. */
const unsigned int UnitExponent = 127; /* EN/RU: Exponent of 1 / Экспонента единицы. */
const unsigned int HalfLSBExponent = 111; /* EN/RU: Exponent of 2^-16 / Экспонента половины LSB. */


/* EN: Read a binary32 word from four possibly unaligned octets in selected order.
 * RU: Прочитать binary32 из четырёх потенциально невыровненных байт в заданном порядке. */
uint32_t read_word(const unsigned char *data, bool little)
{
    uint32_t bits = 0;
    for (unsigned int i = 0; i < FVM_SOUND_EXTRACT_FLOAT_BYTES; ++i)
    {
        bits = (bits << 8) | data[little ? FVM_SOUND_EXTRACT_FLOAT_BYTES - 1 - i : i];
    }
    return bits;
}


/* EN: Scale a raw binary32 value to signed PCM, deterministically rounding
 * away from zero on ties; apply the sign only after bounding the magnitude.
 * RU: Масштабировать binary32 до S16, округляя половины от нуля;
 * применить знак только после ограничения модуля. */
short decode(uint32_t bits)
{
    const bool negative = (bits & SignMask) != 0;
    const unsigned int exponent = (bits >> ExponentShift) & ExponentMask;
    const uint32_t fraction = bits & FractionMask;
    if ((exponent == ExponentMask && fraction) || exponent < HalfLSBExponent)
    {
        return 0;
    }
    if (exponent >= UnitExponent)
    {
        return negative ? FVM_SWF_SOUND_SHORT_MIN : FVM_SWF_SOUND_SHORT_MAX;
    }
    const unsigned int shift = ExponentShift + UnitExponent - 15 - exponent;
    const uint32_t scaled = ((HiddenBit | fraction) + (static_cast<uint32_t>(1) << (shift - 1))) >> shift;
    if (scaled >= FVM_SWF_SOUND_SIGN_BIT)
    {
        return negative ? FVM_SWF_SOUND_SHORT_MIN : FVM_SWF_SOUND_SHORT_MAX;
    }
    return static_cast<short>(negative ? -static_cast<long>(scaled) : static_cast<long>(scaled));
}
}


/* EN/RU: See sound_sample_data.h. / См. sound_sample_data.h. */
extern "C" FVM_Result fvm_sound_sample_data_pcm(const unsigned char *data, size_t bytes,
    int little, short *destination, size_t capacity, size_t *frames, int *stream_open)
{
    if (frames)
    {
        *frames = 0;
    }
    if (stream_open)
    {
        *stream_open = 0;
    }
    if (!frames || !stream_open || (little != 0 && little != 1) ||
        (bytes && !data) || (!destination && capacity) ||
        bytes % FVM_SOUND_EXTRACT_FRAME_BYTES ||
        bytes / FVM_SOUND_EXTRACT_FRAME_BYTES > FVM_SOUND_SAMPLE_DATA_MAX_FRAMES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (CHAR_BIT != 8 || sizeof(short) != FVM_SWF_SOUND_PCM_BYTES ||
        SHRT_MIN != FVM_SWF_SOUND_SHORT_MIN || SHRT_MAX != FVM_SWF_SOUND_SHORT_MAX)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t count = bytes / FVM_SOUND_EXTRACT_FRAME_BYTES;
    const size_t samples = count * FVM_SOUND_EXTRACT_CHANNELS;
    if (destination)
    {
        if (capacity < samples)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (size_t i = 0; i < samples; ++i)
        {
            destination[i] = decode(read_word(data + i * FVM_SOUND_EXTRACT_FLOAT_BYTES, little != 0));
        }
    }
    *frames = count;
    *stream_open = count >= FVM_SOUND_SAMPLE_DATA_MIN_FRAMES ? 1 : 0;
    return FVM_OK;
}
