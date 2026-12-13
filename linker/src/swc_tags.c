/* Copyright (c) 2026 bhgv
 * EN: Read bounded SWF records shared by the SWC reader and assembler.
 * RU: Читать ограниченные записи SWF для распаковки и связывания SWC.
 */
#include "swc_tags.h"
#include <string.h>


/* EN/RU: See swc_tags.h. / См. swc_tags.h. */
unsigned swl_wire_word(const unsigned char *data)
{
    return data[0] | ((unsigned)data[1] << 8);
}


/* EN/RU: See swc_tags.h. / См. swc_tags.h. */
int swl_wire_tag(const unsigned char *data, size_t size, size_t *at, SwlWireTag *tag)
{
    size_t cursor = *at;
    if (cursor > size || size - cursor < 2)
    {
        return 0;
    }
    const unsigned header = swl_wire_word(data + cursor);
    cursor += 2;
    size_t length = header & 63U;
    if (length == 63)
    {
        if (size - cursor < 4)
        {
            return 0;
        }
        length = swl_u32(data + cursor);
        cursor += 4;
    }
    if (length > size - cursor)
    {
        return 0;
    }
    tag->start = *at;
    tag->code = header >> 6;
    tag->size = length;
    tag->data = data + cursor;
    *at = cursor + length;
    return 1;
}


/* EN/RU: See swc_tags.h. / См. swc_tags.h. */
int swl_wire_start(const unsigned char *body, size_t size, size_t *at)
{
    if (!size || !(body[0] >> 3))
    {
        return 0;
    }
    *at = (5U + 4U * (body[0] >> 3) + 7U) / 8U + 4U;
    return *at < size;
}


/* EN/RU: See swc_tags.h. / См. swc_tags.h. */
int swl_wire_relocate(unsigned char *data, size_t size, const uint16_t *map)
{
    if (size < 2)
    {
        return 0;
    }
    const unsigned id = map[swl_wire_word(data)];
    if (!id)
    {
        return 0;
    }
    data[0] = (unsigned char)id;
    data[1] = (unsigned char)(id >> 8);
    return 1;
}


/* EN/RU: See swc_tags.h. / См. swc_tags.h. */
int swl_wire_definition(unsigned code)
{
    switch (code)
    {
    case WireShape:
    case WireShape2:
    case WireShape3:
    case WireShape4:
    case WireMorph: case WireMorph2:
    case WireFont: case WireFont2: case WireFont3:
    case WireText: case WireText2: case WireEditText:
    case WireSound:
    case WireSprite:
    case WireButton2:
    case WireJpeg2:
    case WireJpeg3:
    case WireLossless:
    case WireLossless2:
    case WireVideo:
        return 1;
    default:
        return 0;
    }
}


/* EN/RU: See swc_tags.h. / См. swc_tags.h. */
int swl_wire_resource(unsigned code)
{
    return swl_wire_definition(code) || code == WireScalingGrid || code == WireVideoFrame ||
        code == WireFontInfo || code == WireFontInfo2 || code == WireFontZones || code == WireTextSettings;
}


/* EN/RU: See swc_tags.h. / См. swc_tags.h. */
int swl_wire_symbol(const SwlWireTag *tag, size_t *at, unsigned *id, const char **name)
{
    if (*at > tag->size || tag->size - *at < 4)
    {
        return 0;
    }
    const unsigned char *start = tag->data + *at;
    const unsigned char *end = memchr(start + 2, 0, tag->size - *at - 2);
    if (!end || end == start + 2)
    {
        return 0;
    }
    *id = swl_wire_word(start);
    *name = (const char *)start + 2;
    *at = (size_t)(end - tag->data) + 1U;
    return 1;
}
