/* Copyright (c) 2026 bhgv
 * EN: Bounds-checked ScreenVideo2 packet classification, independent of FFmpeg.
 * RU: Классификация пакета ScreenVideo2 с проверкой границ, независимо от FFmpeg.
 */
#include "../multimedia/video/swf_screen2.h"


/* EN: See swf_screen2.h. Reject unsupported palette/iframe headers and require
 * every tile to be present with independent compressed data before marking key.
 * RU: См. swf_screen2.h. Отклонить особые palette/iframe заголовки; ключевой
 * кадр требует наличия всех блоков с независимыми сжатыми данными.
 */
int fvm_screen2_packet_is_key(const unsigned char *data, size_t size)
{
    size_t cursor = 5;
    unsigned width, height, block_width, block_height, blocks, index;
    if (!data || size < cursor || (data[4] & 3u))
    {
        return 0;
    }
    block_width = ((unsigned)(data[0] >> 4) + 1u) * 16u;
    block_height = ((unsigned)(data[2] >> 4) + 1u) * 16u;
    width = ((unsigned)(data[0] & 15u) << 8) | data[1];
    height = ((unsigned)(data[2] & 15u) << 8) | data[3];
    if (!width || !height)
    {
        return 0;
    }
    blocks = ((width + block_width - 1u) / block_width) *
             ((height + block_height - 1u) / block_height);
    for (index = 0; index < blocks; ++index)
    {
        unsigned length, flags;
        if (size - cursor < 2)
        {
            return 0;
        }
        length = ((unsigned)data[cursor] << 8) | data[cursor + 1];
        cursor += 2;
        if (length < 2 || length > size - cursor)
        {
            return 0;
        }
        flags = data[cursor];
        /* EN: A difference or either zlib priming flag depends on other data.
         * RU: Разностный блок и оба флага priming требуют дополнительных данных.
         */
        if ((flags & 7u) || ((flags & 0x18u) != 0 && (flags & 0x18u) != 0x10u))
        {
            return 0;
        }
        cursor += length;
    }
    return cursor == size;
}
