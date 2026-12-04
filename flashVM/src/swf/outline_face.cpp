/* Copyright (c) 2026 bhgv
 * EN: Encode validated SWF glyph paths and metrics as an unhinted TrueType outline face.
 * RU: Кодирование проверенных контуров и метрик SWF в шрифт TrueType без хинтинга.
 */
#include "outline_face.hpp"
#include "outline_face_constants.h"
#include "outline_kerning.hpp"
#include "flashvm/swf.h"
#include <cmath>
#include <cstring>

namespace
{
typedef fvm_detail::vector<unsigned char> Bytes; /* Encoded table payload. */


/* EN: Append the low width bytes of value in big-endian order.
 * RU: Добавить width младших байтов value в порядке от старшего. */
void integer(Bytes &bytes, unsigned long value, unsigned int width)
{
    while (width)
    {
        bytes.push_back((unsigned char)(value >> (--width * 8)));
    }
}


/* EN: Store a big-endian integer at a validated offset.
 * RU: Записать целое от старшего байта по проверенному смещению. */
void put(Bytes &bytes, size_t offset, unsigned long value, unsigned int width)
{
    while (width)
    {
        bytes[offset + width - 1] = (unsigned char)value;
        value >>= 8;
        --width;
    }
}


/* EN: Pad glyph and table records to a four-byte boundary.
 * RU: Дополнить запись глифа или таблицу до границы четырёх байтов. */
void align(Bytes &bytes)
{
    while (bytes.size() % 4)
    {
        bytes.push_back(0);
    }
}


/* EN: Sum big-endian words, using virtual zero padding for the final word.
 * RU: Сложить 32-битные слова от старшего байта, дополнив последнее нулями. */
unsigned long checksum(const Bytes &bytes)
{
    unsigned long sum = 0, word = 0;
    for (size_t i = 0; i < bytes.size(); ++i)
    {
        word = (word << 8) | bytes[i];
        if (i % 4 == 3)
        {
            sum += word;
            word = 0;
        }
    }
    return (sum + (word << ((4 - bytes.size() % 4) % 4 * 8))) & 0xffffffffUL;
}


/* EN: One outline point in y-up TrueType font units.
 * RU: Одна точка контура TrueType в координатах с осью y вверх. */
struct Point
{
    long x;          /* Horizontal position from the glyph origin. */
    long y;          /* Vertical position above the baseline. */
    bool on_curve;   /* False for a quadratic control point. */
};


/* EN: Signed font-unit envelope of the accounted points.
 * RU: Знаковые границы учтённых точек в единицах шрифта. */
struct Bounds
{
    long min_x; /* Leftmost point. */
    long min_y; /* Lowest point. */
    long max_x; /* Rightmost point. */
    long max_y; /* Highest point. */


    /* EN: Include the origin in an empty envelope.
     * RU: Включить начало координат в пустой прямоугольник. */
    Bounds() : min_x(0), min_y(0), max_x(0), max_y(0)
    {
    }


    /* EN: Extend the envelope to x and y. / RU: Расширить границы до x и y. */
    void add(long x, long y)
    {
        min_x = min_x < x ? min_x : x;
        min_y = min_y < y ? min_y : y;
        max_x = max_x > x ? max_x : x;
        max_y = max_y > y ? max_y : y;
    }
};


/* EN: Convert one SWF coordinate, checking the simple-glyph representation.
 * RU: Преобразовать координату SWF и проверить диапазон простого глифа. */
bool coordinate(double value, long &out)
{
    if (!(value >= FVM_SFNT_VALUE_LOW && value <= FVM_SFNT_VALUE_HIGH))
    {
        return false;
    }
    out = (long)std::floor(value + 0.5);
    return true;
}


/* EN: Turn closed paths into TrueType points and contour end indices.
 * RU: Преобразовать замкнутые контуры в точки и индексы концов TrueType. */
bool points_for(const fvm_detail::vector<FVM_PathCommand> &path, double scale,
    fvm_detail::vector<Point> &points, fvm_detail::vector<size_t> &ends, Bounds &bounds)
{
    size_t start = 0;
    bool open = false;
    for (size_t i = 0; i < path.size(); ++i)
    {
        const FVM_PathCommand &command = path[i];
        if (command.verb == FVM_PATH_CLOSE)
        {
            if (!open || points.size() == start)
            {
                return false;
            }
            ends.push_back(points.size() - 1);
            open = false;
            continue;
        }
        if (command.verb == FVM_PATH_MOVE)
        {
            if (open)
            {
                return false;
            }
            start = points.size();
            open = true;
        }
        else if (!open || (command.verb != FVM_PATH_LINE && command.verb != FVM_PATH_QUADRATIC))
        {
            return false;
        }
        const unsigned int count = command.verb == FVM_PATH_QUADRATIC ? 2 : 1;
        for (unsigned int p = 0; p < count; ++p)
        {
            Point point;
            if (!coordinate(command.x[p] * scale, point.x) || !coordinate(-command.y[p] * scale, point.y) ||
                points.size() == FVM_SFNT_GLYPH_LIMIT)
            {
                return false;
            }
            point.on_curve = p + 1 == count;
            if (points.empty())
            {
                bounds.min_x = bounds.max_x = point.x;
                bounds.min_y = bounds.max_y = point.y;
            }
            else
            {
                bounds.add(point.x, point.y);
            }
            points.push_back(point);
        }
    }
    return !open && ends.size() <= (size_t)FVM_SFNT_VALUE_HIGH;
}


/* EN: Write signed point deltas on one axis, keeping cumulative decoding exact.
 * RU: Записать знаковые разности координат, сохраняя точное восстановление. */
bool deltas(const fvm_detail::vector<Point> &points, bool vertical, Bytes &glyphs)
{
    long previous = 0;
    for (size_t i = 0; i < points.size(); ++i)
    {
        const long next = vertical ? points[i].y : points[i].x;
        const long delta = next - previous;
        if (delta < FVM_SFNT_VALUE_LOW || delta > FVM_SFNT_VALUE_HIGH)
        {
            return false;
        }
        integer(glyphs, (unsigned long)delta, 2);
        previous = next;
    }
    return true;
}


/* EN: Write the glyph and update maxp counts. An absent path uses an empty range.
 * RU: Записать глиф и обновить maxp. Пустой контур занимает пустой диапазон. */
bool glyph(const fvm_detail::vector<FVM_PathCommand> &path, double scale, Bounds &bounds,
    size_t &max_points, size_t &max_contours, Bytes &glyphs)
{
    fvm_detail::vector<Point> points;
    fvm_detail::vector<size_t> ends;
    if (!points_for(path, scale, points, ends, bounds))
    {
        return false;
    }
    if (points.empty())
    {
        return true;
    }
    max_points = points.size() > max_points ? points.size() : max_points;
    max_contours = ends.size() > max_contours ? ends.size() : max_contours;
    integer(glyphs, ends.size(), 2);
    integer(glyphs, (unsigned long)bounds.min_x, 2);
    integer(glyphs, (unsigned long)bounds.min_y, 2);
    integer(glyphs, (unsigned long)bounds.max_x, 2);
    integer(glyphs, (unsigned long)bounds.max_y, 2);
    for (size_t i = 0; i < ends.size(); ++i)
    {
        integer(glyphs, ends[i], 2);
    }
    integer(glyphs, 0, 2); /* No executable glyph instructions. */
    for (size_t i = 0; i < points.size(); ++i)
    {
        glyphs.push_back(points[i].on_curve ? FVM_SFNT_ON_CURVE : 0);
    }
    return deltas(points, false, glyphs) && deltas(points, true, glyphs);
}


/* EN: Assign each code to its first embedded glyph; reserve glyph zero.
 * RU: Связать код с первым встроенным глифом, оставив глиф ноль служебным. */
void assign_glyphs(const FVM_SWFFont &font, fvm_detail::vector<unsigned int> &glyphs)
{
    for (size_t i = 0; i < font.codes.size(); ++i)
    {
        if (!glyphs[font.codes[i]])
        {
            glyphs[font.codes[i]] = (unsigned int)i + 1;
        }
    }
}


/* EN: Write one Unicode cmap from the code table, sorted by code for lookup.
 * RU: Записать Unicode cmap из таблицы кодов, упорядочив коды для поиска. */
void cmap(const fvm_detail::vector<unsigned int> &glyphs, Bytes &table)
{
    integer(table, 0, 2);
    integer(table, 1, 2);
    integer(table, 3, 2); /* Microsoft Unicode encoding. */
    integer(table, 10, 2); /* Unicode full repertoire. */
    integer(table, 12, 4);
    integer(table, FVM_SFNT_CMAP_FORMAT, 2);
    integer(table, 0, 2);
    integer(table, 0, 4);
    integer(table, 0, 4);
    integer(table, 0, 4);
    unsigned long groups = 0;
    for (size_t code = 0; code < glyphs.size();)
    {
        if (!glyphs[code])
        {
            ++code;
            continue;
        }
        size_t end = code + 1;
        while (end < glyphs.size() && glyphs[end] == glyphs[code] + (end - code))
        {
            ++end;
        }
        integer(table, code, 4);
        integer(table, end - 1, 4);
        integer(table, glyphs[code], 4);
        ++groups;
        code = end;
    }
    put(table, 16, table.size() - 12, 4);
    put(table, 24, groups, 4);
}


/* EN: Include a named table in the pending sfnt.
 * RU: Включить именованную таблицу в собираемый sfnt. */
struct Table
{
    const char *tag; /* Four ASCII bytes in directory order. */
    Bytes &data;    /* Mutable payload owned by the caller. */
};


/* EN: Write the table directory and padded data, then seal the head checksum.
 * RU: Записать каталог таблиц и данные с выравниванием, затем записать сумму head. */
void assemble(const Table *tables, size_t count, Bytes &bytes)
{
    size_t power = 1, selector = 0;
    while (power * 2 <= count)
    {
        power *= 2;
        ++selector;
    }
    integer(bytes, FVM_SFNT_VERSION, 4);
    integer(bytes, count, 2);
    integer(bytes, power * 16, 2);
    integer(bytes, selector, 2);
    integer(bytes, (count - power) * 16, 2);
    bytes.resize(12 + count * 16);
    size_t head_offset = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const size_t entry = 12 + i * 16;
        const Bytes &table = tables[i].data;
        std::memcpy(bytes.begin() + entry, tables[i].tag, 4);
        put(bytes, entry + 4, checksum(table), 4);
        put(bytes, entry + 8, bytes.size(), 4);
        put(bytes, entry + 12, table.size(), 4);
        if (!std::memcmp(tables[i].tag, "head", 4))
        {
            head_offset = bytes.size();
        }
        if (!table.empty())
        {
            const size_t offset = bytes.size();
            bytes.resize(offset + table.size());
            std::memcpy(bytes.begin() + offset, table.begin(), table.size());
        }
        align(bytes);
    }
    put(bytes, head_offset + 8, FVM_SFNT_CHECKSUM - checksum(bytes), 4);
}
}


/* EN/RU: See outline_face.hpp. / См. outline_face.hpp. */
FVM_Result fvm_swf_outline_face(const FVM_SWFFont &font, Bytes &bytes)
{
    if (font.glyphs.empty() || font.glyphs.size() != font.codes.size() || font.glyphs.size() > FVM_SFNT_GLYPH_LIMIT)
    {
        return FVM_UNSUPPORTED;
    }
    const bool high = font.tag == FVM_SWF_TAG_DEFINE_FONT3;
    const long reduction = high ? 2 : 1;
    const double scale = high ? FVM_SWF_TWIPS_PER_PIXEL / 2.0 : FVM_SWF_TWIPS_PER_PIXEL;
    const long em = high ? FVM_SFNT_FONT3_EM : (long)FVM_SWF_FONT_EM_UNITS;
    const bool layout = (font.flags & FVM_SWF_FONT_HAS_LAYOUT) != 0;
    const unsigned long count = (unsigned long)font.glyphs.size() + 1;
    const long ascent = font.ascent > 0 ? font.ascent / reduction : em * 3 / 4;
    long descent = font.descent / reduction;
    if (descent < 0)
    {
        descent = -descent;
    }
    if (!layout)
    {
        descent = em / 4;
    }
    const long leading = font.leading / reduction;
    Bounds extent;
    size_t max_points = 0, max_contours = 0;
    long max_advance = 0;
    unsigned long advance_sum = 0;
    Bytes offsets, outlines, metrics;
    integer(offsets, 0, 4); /* The missing glyph has an empty outline and zero advance. */
    integer(metrics, 0, 4);
    for (size_t i = 0; i < font.glyphs.size(); ++i)
    {
        Bounds bounds;
        integer(offsets, outlines.size(), 4);
        if (!glyph(font.glyphs[i], scale, bounds, max_points, max_contours, outlines))
        {
            return FVM_UNSUPPORTED;
        }
        align(outlines);
        extent.add(bounds.min_x, bounds.min_y);
        extent.add(bounds.max_x, bounds.max_y);
        long advance = layout ? font.advances[i] / reduction :
            font.glyphs[i].empty() ? em / 4 : bounds.max_x - bounds.min_x;
        advance = advance > 0 ? advance : 0;
        max_advance = advance > max_advance ? advance : max_advance;
        advance_sum += (unsigned long)advance;
        integer(metrics, (unsigned long)advance, 2);
        integer(metrics, (unsigned long)bounds.min_x, 2);
    }
    integer(offsets, outlines.size(), 4);
    if (outlines.empty())
    {
        outlines.resize(4); /* Keep a table entry for empty outlines with equal loca offsets. */
    }
    fvm_detail::vector<unsigned int> glyphs(FVM_SFNT_CODE_COUNT);
    assign_glyphs(font, glyphs);
    Bytes codes, kern;
    cmap(glyphs, codes);
    fvm_swf_outline_kerning(font, glyphs, kern);
    if (kern.empty())
    {
        integer(kern, 0, 4); /* Version zero with no pair subtables. */
    }

    Bytes head(54), hhea(36), maxp(32), os2(78), post(32);
    put(head, 0, FVM_SFNT_VERSION, 4);
    put(head, 12, FVM_SFNT_MAGIC, 4);
    put(head, 18, (unsigned long)em, 2);
    put(head, 36, (unsigned long)extent.min_x, 2);
    put(head, 38, (unsigned long)extent.min_y, 2);
    put(head, 40, (unsigned long)extent.max_x, 2);
    put(head, 42, (unsigned long)extent.max_y, 2);
    const bool bold = (font.flags & FVM_SWF_FONT_BOLD) != 0;
    const bool italic = (font.flags & FVM_SWF_FONT_ITALIC) != 0;
    put(head, 44, (bold ? FVM_SFNT_BOLD : 0) | (italic ? FVM_SFNT_ITALIC : 0), 2);
    put(head, 50, 1, 2); /* 'loca' contains four-byte offsets. */
    put(hhea, 0, FVM_SFNT_VERSION, 4);
    put(hhea, 4, (unsigned long)ascent, 2);
    put(hhea, 6, (unsigned long)-descent, 2);
    put(hhea, 8, (unsigned long)leading, 2);
    put(hhea, 10, (unsigned long)max_advance, 2);
    put(hhea, 18, 1, 2); /* Vertical caret slope. */
    put(hhea, 34, count, 2);
    put(maxp, 0, FVM_SFNT_VERSION, 4);
    put(maxp, 4, count, 2);
    put(maxp, 6, max_points, 2);
    put(maxp, 8, max_contours, 2);
    put(maxp, 14, 1, 2); /* Only the glyph outline zone is present. */
    const unsigned long average = advance_sum / font.glyphs.size();
    put(os2, 2, average <= (unsigned long)FVM_SFNT_VALUE_HIGH ? average : FVM_SFNT_VALUE_HIGH, 2);
    put(os2, 4, bold ? 700 : 400, 2);
    put(os2, 6, 5, 2); /* Normal width class. */
    put(os2, 68, (unsigned long)ascent, 2);
    put(os2, 70, (unsigned long)-descent, 2);
    put(os2, 72, (unsigned long)leading, 2);
    put(os2, 74, (unsigned long)ascent, 2);
    put(os2, 76, (unsigned long)descent, 2);
    put(post, 0, 0x00030000UL, 4); /* No glyph names. */
    put(post, 8, (unsigned long)(-em / 10), 2);
    put(post, 10, (unsigned long)(em / 20), 2);

    const Table tables[] = {{"OS/2", os2}, {"cmap", codes}, {"glyf", outlines}, {"head", head}, {"hhea", hhea},
        {"hmtx", metrics}, {"kern", kern}, {"loca", offsets}, {"maxp", maxp}, {"post", post}};
    Bytes encoded;
    assemble(tables, sizeof(tables) / sizeof(tables[0]), encoded);
    bytes.swap(encoded);
    return FVM_OK;
}
