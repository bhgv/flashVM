/* Copyright (c) 2026 bhgv
 * EN: Pack bounded SWF RECT and MATRIX fields with the drawing editor's rounding rules.
 * RU: Упаковывать поля SWF RECT и MATRIX с округлением графического редактора.
 */
#include "scene.h"
#include <math.h>


/* EN: Append the low width bits of value to the cursor, most significant first.
 * RU: Добавить width младших битов value в курсор, начиная со старшего. */
void swl_scene_put(SceneBits *bits, int32_t value, unsigned width)
{
    while (width && !bits->body->failed)
    {
        if (!bits->free)
        {
            swl_byte(bits->body, 0);
            if (bits->body->failed)
            {
                return;
            }
            bits->free = 8;
        }
        unsigned take = width < bits->free ? width : bits->free;
        width -= take;
        bits->free -= take;
        unsigned part = ((uint32_t)value >> width) & ((1U << take) - 1);
        bits->body->data[bits->body->size - 1] |= (unsigned char)(part << bits->free);
    }
}


/* EN: Return the common signed field width for these four bounded values.
 * RU: Вернуть общую разрядность четырёх ограниченных знаковых чисел. */
unsigned swl_scene_width(double a, double b, double c, double d)
{
    double high = fmax(fmax(a, b), fmax(c, d));
    double low = fmin(fmin(a, b), fmin(c, d));
    double magnitude = ceil(fmax(high, -1 - low));
    unsigned width = 2;
    while (width < 32 && magnitude >= ldexp(1.0, width - 1))
    {
        ++width;
    }
    return width;
}


/* EN: Append an outward-rounded rectangle in twips from pixel bounds.
 * RU: Добавить прямоугольник с округлением наружу из пикселей в твипы. */
void swl_scene_rect(Buffer *body, const double box[4])
{
    double x0 = floor(20 * box[0]);
    double y0 = floor(20 * box[1]);
    double x1 = ceil(20 * box[2]);
    double y1 = ceil(20 * box[3]);
    unsigned width = swl_scene_width(x0, x1, y0, y1);
    SceneBits bits = {body, 0};
    if (width > 31)
    {
        body->failed = 1;
        return;
    }
    swl_scene_put(&bits, width, 5);
    swl_scene_put(&bits, (int32_t)x0, width);
    swl_scene_put(&bits, (int32_t)x1, width);
    swl_scene_put(&bits, (int32_t)y0, width);
    swl_scene_put(&bits, (int32_t)y1, width);
}


/* EN: Pack two signed components, with an optional presence bit.
 * RU: Упаковать две знаковые компоненты с необязательным битом присутствия. */
static void pair(SceneBits *bits, double a, double b, int optional, int present)
{
    unsigned width = present ? swl_scene_width(a, b, 0, 0) : 0;
    if (width > 31)
    {
        bits->body->failed = 1;
        return;
    }
    if (optional)
    {
        swl_scene_put(bits, present, 1);
        if (!present)
        {
            return;
        }
    }
    swl_scene_put(bits, width, 5);
    if (width)
    {
        swl_scene_put(bits, (int32_t)a, width);
        swl_scene_put(bits, (int32_t)b, width);
    }
}


/* EN: Append a matrix from [a,b,c,d,x,y] in pixels and unitless coefficients.
 * RU: Упаковать матрицу [a,b,c,d,x,y] с пикселями и безразмерными коэффициентами. */
void swl_scene_matrix(Buffer *body, const double matrix[6])
{
    double a = floor(matrix[0] * 65536 + 0.5);
    double b = floor(matrix[1] * 65536 + 0.5);
    double c = floor(matrix[2] * 65536 + 0.5);
    double d = floor(matrix[3] * 65536 + 0.5);
    double x = floor(matrix[4] * 20 + 0.5);
    double y = floor(matrix[5] * 20 + 0.5);
    SceneBits bits = {body, 0};
    pair(&bits, a, d, 1, a != 65536 || d != 65536);
    pair(&bits, b, c, 1, b != 0 || c != 0);
    pair(&bits, x, y, 0, x != 0 || y != 0);
}
