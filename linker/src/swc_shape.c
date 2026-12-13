/* Copyright (c) 2026 bhgv
 * EN: Relocate bitmap references across all style changes in DefineShape.
 * RU: Перенумеровывать растры заливок во всех сменах стилей DefineShape.
 */
#include "swc_tags.h"

typedef struct
{
    unsigned char *data; /* Borrowed mutable copy of one shape. */
    size_t size;         /* Exact payload size. / Длина данных. */
    size_t bit;          /* Next bit, most significant bit first. */
    const uint16_t *map;  /* Borrowed old-to-new dictionary IDs. */
    unsigned version;    /* DefineShape revision from 1 to 4. */
    unsigned color;      /* Bytes in RGB or RGBA. / Длина цвета. */
    int failed;          /* Sticky cursor failure. / Ошибка чтения. */
} Shape;


/* EN: Advance the bit cursor with one bounds check.
 * RU: Передвинуть битовый курсор с проверкой границ. */
static int advance(Shape *shape, size_t count)
{
    if (shape->failed || count > shape->size * 8U - shape->bit)
    {
        shape->failed = 1;
        return 0;
    }
    shape->bit += count;
    return 1;
}


/* EN: Read a short unsigned bit field in SWF order.
 * RU: Прочитать короткое беззнаковое поле в порядке SWF. */
static unsigned bits(Shape *shape, unsigned count)
{
    size_t at = shape->bit;
    if (!advance(shape, count))
    {
        return 0;
    }
    unsigned value = 0;
    for (unsigned i = 0; i < count; ++i, ++at)
    {
        value = (value << 1) | ((shape->data[at / 8U] >> (7U - at % 8U)) & 1U);
    }
    return value;
}


/* EN: Borrow the requested aligned byte range from the shape copy.
 * RU: Заимствовать выровненный диапазон байтов из копии фигуры. */
static unsigned char *bytes(Shape *shape, size_t count)
{
    const size_t align = (8U - shape->bit % 8U) % 8U;
    return advance(shape, align + count * 8U) ? shape->data + shape->bit / 8U - count : NULL;
}


/* EN: Read one style count with its version-dependent extended encoding.
 * RU: Прочитать обычное или расширенное число стилей. */
static unsigned count_styles(Shape *shape)
{
    const unsigned count = bits(shape, 8);
    if (count != 255 || shape->version == 1)
    {
        return count;
    }
    const unsigned char *data = bytes(shape, 2);
    return data ? swl_wire_word(data) : 0;
}


/* EN: Consume the scale, skew and translation of a bounded SWF matrix.
 * RU: Прочитать масштабирование, скос и перенос матрицы SWF. */
static int matrix(Shape *shape)
{
    for (unsigned pair = 0; pair < 2; ++pair)
    {
        if (bits(shape, 1))
        {
            advance(shape, 2U * bits(shape, 5));
        }
    }
    advance(shape, 2U * bits(shape, 5));
    return bytes(shape, 0) != NULL;
}


/* EN: Consume one fill style and rewrite its bitmap ID when present.
 * RU: Прочитать тип заливки и при необходимости заменить ID растра. */
static int fill(Shape *shape)
{
    const unsigned type = bits(shape, 8);
    switch (type)
    {
    case 0x00: /* Solid color. */
        return bytes(shape, shape->color) != NULL;
    case 0x10: case 0x12: case 0x13: /* Linear, radial and focal gradients. */
    {
        if (!matrix(shape))
        {
            return 0;
        }
        const unsigned count = bits(shape, 8) & 15U;
        return bytes(shape, count * (1U + shape->color) + (type == 0x13 ? 2U : 0U)) != NULL;
    }
    case 0x40: case 0x41: case 0x42: case 0x43: /* Bitmap styles. */
    {
        unsigned char *id = bytes(shape, 2);
        return id && swl_wire_relocate(id, 2, shape->map) && matrix(shape);
    }
    default:
        return 0;
    }
}


/* EN: Consume one line style, including a filled DefineShape4 stroke.
 * RU: Прочитать стиль обводки, включая заливку обводки DefineShape4. */
static int line(Shape *shape)
{
    if (!bytes(shape, 2))
    {
        return 0;
    }
    if (shape->version < 4)
    {
        return bytes(shape, shape->color) != NULL;
    }
    const unsigned flags = bits(shape, 16);
    if (((flags >> 12) & 3U) == 2U && !bytes(shape, 2))
    {
        return 0;
    }
    return flags & 0x0800U ? fill(shape) : bytes(shape, 4) != NULL;
}


/* EN: Process the initial or replacement fill and line arrays.
 * RU: Обработать начальные или дополнительные таблицы заливок и обводок. */
static int styles(Shape *shape)
{
    const unsigned fills = count_styles(shape);
    for (unsigned i = 0; i < fills; ++i)
    {
        if (!fill(shape))
        {
            return 0;
        }
    }
    const unsigned lines = count_styles(shape);
    for (unsigned i = 0; i < lines; ++i)
    {
        if (!line(shape))
        {
            return 0;
        }
    }
    return !shape->failed;
}


/* EN: Consume edge operands by width, leaving their exact bytes intact.
 * RU: Прочитать поля ребра по ширине, сохранив исходные байты. */
static void edge(Shape *shape)
{
    const unsigned straight = bits(shape, 1);
    const unsigned width = bits(shape, 4) + 2U;
    if (!straight)
    {
        advance(shape, 4U * width);
    }
    else if (bits(shape, 1))
    {
        advance(shape, 2U * width);
    }
    else
    {
        advance(shape, 1U + width);
    }
}


/* EN: Walk style changes and edges until the exact end of the borrowed payload.
 * RU: Пройти смены стилей и рёбра до конца ограниченных данных. */
static int records(Shape *shape)
{
    unsigned fill_width = bits(shape, 4);
    unsigned line_width = bits(shape, 4);
    while (!shape->failed)
    {
        if (bits(shape, 1))
        {
            edge(shape);
            continue;
        }
        const unsigned flags = bits(shape, 5);
        if (!flags)
        {
            return bytes(shape, 0) == shape->data + shape->size;
        }
        if (flags & 1U) /* MoveTo */
        {
            advance(shape, 2U * bits(shape, 5));
        }
        advance(shape, ((flags & 2U) != 0) * fill_width + ((flags & 4U) != 0) * fill_width +
            ((flags & 8U) != 0) * line_width);
        if (flags & 16U) /* NewStyles */
        {
            if (!bytes(shape, 0) || !styles(shape))
            {
                return 0;
            }
            fill_width = bits(shape, 4);
            line_width = bits(shape, 4);
        }
    }
    return 0;
}


/* EN/RU: See swc_tags.h. / См. swc_tags.h. */
int swl_wire_shape(unsigned code, unsigned char *data, size_t size, const uint16_t *map)
{
    const unsigned version = code == WireShape ? 1U : code == WireShape2 ? 2U : code == WireShape3 ? 3U : 4U;
    Shape shape = {data, size, 16U, map, version, version < 3 ? 3U : 4U, size < 2};
    advance(&shape, 4U * bits(&shape, 5));
    if (!bytes(&shape, 0))
    {
        return 0;
    }
    if (version == 4)
    {
        advance(&shape, 4U * bits(&shape, 5));
        if (!bytes(&shape, 1))
        {
            return 0;
        }
    }
    return styles(&shape) && records(&shape);
}
