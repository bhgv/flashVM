/* Copyright (c) 2026 bhgv
 * EN: Shared original in-memory FLV/ScreenVideo generator for owner tests.
 * RU: Общий оригинальный генератор FLV/ScreenVideo в памяти для тестов владельца.
 */
#ifndef FVM_TEST_STAGE_VIDEO_SCREEN_FIXTURE_HPP
#define FVM_TEST_STAGE_VIDEO_SCREEN_FIXTURE_HPP
#include <zlib.h>

namespace stage_video_fixture
{


/* EN: Append width big-endian bytes of value to the caller's byte sequence.
 * RU: Добавить width байт value от старшего к младшему в последовательность. */
template<class Bytes>
void big(Bytes &out, unsigned long value, unsigned int width)
{
    while (width)
    {
        --width;
        out.push_back(static_cast<unsigned char>(value >> (width * 8U)));
    }
}


/* EN: Initialize an FLV with a video track and no audio.
 * RU: Создать FLV с видеодорожкой без звука. */
template<class Bytes>
void header(Bytes &out)
{
    const unsigned char bytes[] = {'F', 'L', 'V', 1, 1, 0, 0, 0, 9, 0, 0, 0, 0};
    out.assign(bytes, bytes + sizeof(bytes));
}


/* EN: Append original 1x1 ScreenVideo keyframe at ms with RGB color.
 * Return false on compression failure, without changing the existing bytes.
 * RU: Добавить собственный ключевой кадр ScreenVideo 1x1 в момент ms с
 * цветом RGB. При ошибке сжатия вернуть false, не меняя существующие байты. */
template<class Bytes>
bool frame(Bytes &out, unsigned char red, unsigned char green, unsigned char blue, unsigned long ms)
{
    unsigned char raw[3] = {blue, green, red};
    unsigned char compressed[64];
    unsigned long length = sizeof(compressed);
    if (compress(compressed, &length, raw, sizeof(raw)) != Z_OK)
    {
        return false;
    }
    const unsigned long payload = length + 7;
    out.push_back(9);                 /* Video tag / Видеотег. */
    big(out, payload, 3);             /* FLV payload length / Размер данных. */
    big(out, ms, 3);                  /* Timestamp low bits / Младшие биты времени. */
    out.push_back(static_cast<unsigned char>(ms >> 24));
    big(out, 0, 3);                   /* FLV stream id / Идентификатор FLV. */
    out.push_back(0x13);              /* Keyframe ScreenVideo / Ключевой ScreenVideo. */
    big(out, 1, 2);                   /* Extent, width / Ширина. */
    big(out, 1, 2);                   /* Extent, height / Высота. */
    big(out, length, 2);              /* Compressed tile length / Размер плитки. */
    for (size_t i = 0; i < length; ++i)
    {
        out.push_back(compressed[i]);
    }
    big(out, 11 + payload, 4);        /* Previous tag size / Размер предыдущего тега. */
    return true;
}
}
#endif
