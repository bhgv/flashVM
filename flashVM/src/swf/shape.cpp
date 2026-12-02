/* Copyright (c) 2026 bhgv
 * EN: Assemble directed SWF edges into the paths shared by shapes and embedded glyphs.
 * RU: Сборка направленных рёбер SWF в общие контуры фигур и встроенных глифов.
 */
#include "format_constants.h"
#include "shape.hpp"
#include "shape_styles.hpp"
#include "geometry.hpp"
#include "reader.hpp"
#include "../details/hash_table.hpp"
#include <cstdio>
#include <cstring>
#include <new>

namespace
{ /* Native edge geometry uses exact integer twips until final command construction. */


struct Edge
{
    long x0, y0; /* Start point in twips. */
    long cx, cy; /* Quadratic control point, ignored for a straight edge. */
    long x1, y1; /* End point in twips. */
    bool curve;  /* Whether this is a quadratic rather than straight edge. */
    bool begin;  /* Explicit move/style boundary that must break a stroke contour. */


    /* Initialize an empty straight edge. */
    Edge() : x0(0), y0(0), cx(0), cy(0), x1(0), y1(0), curve(false), begin(false)
    {
    }
};

typedef fvm_detail::vector<Edge> Edges;
typedef fvm_detail::map<unsigned long, Edges> Groups;


/* Read a one-based style index; zero deselects painting instead of addressing a bank. */
bool index(FVM_SWFReader &reader, unsigned int bits, unsigned long count, unsigned long offset, unsigned long &out)
{
    unsigned long value = reader.bits(bits);
    if (!reader.good() || value > count)
    {
        return false;
    }
    out = value ? offset + value : 0;
    return true;
}


/* Reverse the orientation of an edge on the opposite side of a fill boundary. */
Edge reversed(const Edge &edge)
{
    Edge out = edge;
    out.x0 = edge.x1;
    out.y0 = edge.y1;
    out.x1 = edge.x0;
    out.y1 = edge.y0;
    return out;
}


/* Build a collision-free text key for an exact twip endpoint using portable long formatting. */
fvm_detail::string point_key(long x, long y)
{
    char buffer[64];
    std::sprintf(buffer, "%ld,%ld", x, y);
    return fvm_detail::string(buffer);
}


/* Append one zero-initialized path command, converting only its used points to pixels. */
void command(FVM_SWFShapePaint &paint, FVM_PathVerb verb, long x0, long y0, long x1 = 0, long y1 = 0)
{
    FVM_PathCommand value;
    std::memset(&value, 0, sizeof(value));
    value.verb = verb;
    value.x[0] = x0 / (double)FVM_SWF_TWIPS_PER_PIXEL;
    value.y[0] = y0 / (double)FVM_SWF_TWIPS_PER_PIXEL;
    value.x[1] = x1 / (double)FVM_SWF_TWIPS_PER_PIXEL;
    value.y[1] = y1 / (double)FVM_SWF_TWIPS_PER_PIXEL;
    paint.commands.push_back(value);
}


/* Assemble exact connected contours in linear expected time, preserving holes and shared edges. */
void contours(const Edges &edges, FVM_SWFShapePaint &paint)
{
    fvm_detail::map<fvm_detail::string, unsigned long> heads;
    fvm_detail::vector<unsigned long> next(edges.size());
    fvm_detail::vector<unsigned char> used(edges.size());
    for (size_t i = edges.size(); i; --i)
    {
        fvm_detail::string key = point_key(edges[i - 1].x0, edges[i - 1].y0);
        next[i - 1] = heads[key];
        heads[key] = (unsigned long)i;
    }
    for (size_t start = 0; start < edges.size(); ++start)
    {
        if (used[start])
        {
            continue;
        }
        command(paint, FVM_PATH_MOVE, edges[start].x0, edges[start].y0);
        unsigned long current = (unsigned long)start + 1;
        long end_x = edges[start].x0, end_y = edges[start].y0;
        while (current)
        {
            unsigned long i = current - 1;
            const Edge &edge = edges[i];
            used[i] = 1;
            if (edge.curve)
            {
                command(paint, FVM_PATH_QUADRATIC, edge.cx, edge.cy, edge.x1, edge.y1);
            }
            else
            {
                command(paint, FVM_PATH_LINE, edge.x1, edge.y1);
            }
            end_x = edge.x1;
            end_y = edge.y1;
            if (end_x == edges[start].x0 && end_y == edges[start].y0)
            {
                break;
            }
            fvm_detail::string key = point_key(end_x, end_y);
            current = heads[key];
            while (current && used[current - 1])
            {
                current = next[current - 1];
            }
            heads[key] = current;
        }
        if (!paint.stroke || (end_x == edges[start].x0 && end_y == edges[start].y0))
        {
            command(paint, FVM_PATH_CLOSE, 0, 0);
        }
    }
}


/* Preserve original stroke order and explicit path breaks, including coincident endpoints. */
void stroke_contours(const Edges &edges, FVM_SWFShapePaint &paint)
{
    bool open = false;
    long x = 0, y = 0, start_x = 0, start_y = 0;
    for (size_t i = 0; i < edges.size(); ++i)
    {
        const Edge &edge = edges[i];
        if (!open || edge.begin || edge.x0 != x || edge.y0 != y)
        {
            command(paint, FVM_PATH_MOVE, edge.x0, edge.y0);
            start_x = edge.x0;
            start_y = edge.y0;
            open = true;
        }
        if (edge.curve)
        {
            command(paint, FVM_PATH_QUADRATIC, edge.cx, edge.cy, edge.x1, edge.y1);
        }
        else
        {
            command(paint, FVM_PATH_LINE, edge.x1, edge.y1);
        }
        x = edge.x1;
        y = edge.y1;
        if (!paint.no_close && x == start_x && y == start_y)
        {
            command(paint, FVM_PATH_CLOSE, 0, 0);
            open = false;
        }
    }
}


/* EN: Decode the bounded edge records against initial style banks. Appended
 * banks are allowed for DefineShape2 and later. The glyph caller supplies just
 * one fill. out owns all completed contours.
 * RU: Декодировать рёбра с начальными таблицами стилей. DefineShape2 и более
 * новые фигуры могут добавлять стили. У глифа лишь одна заливка. out владеет контурами. */
FVM_Result read_records(FVM_SWFReader &reader, unsigned int tag,
    fvm_detail::vector<FVM_SWFShapePaint> &fills, fvm_detail::vector<FVM_SWFShapePaint> &lines,
    unsigned long fill_count, unsigned long line_count, FVM_SWFShape &out)
{
    unsigned long fill_offset = 0, line_offset = 0;
    unsigned int fill_bits = (unsigned int)reader.bits(4), line_bits = (unsigned int)reader.bits(4);
    unsigned long fill0 = 0, fill1 = 0, line = 0, edge_count = 0, record_count = 0;
    long x = 0, y = 0;
    bool stroke_break = true;
    Groups filled, stroked;
    for (;;)
    {
        if (++record_count > 131072)
        {
            return FVM_OUT_OF_MEMORY;
        }
        bool edge_record = reader.bits(1) != 0;
        if (!reader.good())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!edge_record)
        {
            unsigned long flags = reader.bits(5);
            if (!reader.good())
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (!flags)
            {
                break;
            }
            if (flags & 9)
            {
                stroke_break = true;
            }
            if (flags & 1)
            {
                unsigned int count = (unsigned int)reader.bits(5);
                x = reader.signed_bits(count);
                y = reader.signed_bits(count);
                if (!fvm_swf_shape_coordinate(x) || !fvm_swf_shape_coordinate(y))
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            if ((flags & 2) && !index(reader, fill_bits, fill_count, fill_offset, fill0))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if ((flags & 4) && !index(reader, fill_bits, fill_count, fill_offset, fill1))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if ((flags & 8) && !index(reader, line_bits, line_count, line_offset, line))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (flags & 16)
            {
                if (tag == FVM_SWF_TAG_DEFINE_SHAPE)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                reader.align();
                fill_offset = (unsigned long)fills.size();
                line_offset = (unsigned long)lines.size();
                FVM_Result r = fvm_swf_read_styles(reader, tag, fills, lines, fill_count, line_count);
                if (r != FVM_OK)
                {
                    return r;
                }
                fill_bits = (unsigned int)reader.bits(4);
                line_bits = (unsigned int)reader.bits(4);
            }
            if (!reader.good())
            {
                return FVM_INVALID_ARGUMENT;
            }
            continue;
        }
        if (++edge_count > 65536)
        {
            return FVM_OUT_OF_MEMORY;
        }
        Edge edge;
        edge.begin = stroke_break;
        stroke_break = false;
        edge.x0 = x;
        edge.y0 = y;
        bool straight = reader.bits(1) != 0;
        unsigned int count = (unsigned int)reader.bits(4) + 2;
        if (straight)
        {
            if (reader.bits(1))
            {
                x += reader.signed_bits(count);
                y += reader.signed_bits(count);
            }
            else if (reader.bits(1))
            {
                y += reader.signed_bits(count);
            }
            else
            {
                x += reader.signed_bits(count);
            }
        }
        else
        {
            edge.curve = true;
            edge.cx = x + reader.signed_bits(count);
            edge.cy = y + reader.signed_bits(count);
            x = edge.cx + reader.signed_bits(count);
            y = edge.cy + reader.signed_bits(count);
            if (!fvm_swf_shape_coordinate(edge.cx) || !fvm_swf_shape_coordinate(edge.cy))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        if (!reader.good() || !fvm_swf_shape_coordinate(x) || !fvm_swf_shape_coordinate(y))
        {
            return FVM_INVALID_ARGUMENT;
        }
        edge.x1 = x;
        edge.y1 = y;
        if (fill0 && fill0 != fill1)
        {
            filled[fill0].push_back(reversed(edge));
        }
        if (fill1 && fill0 != fill1)
        {
            filled[fill1].push_back(edge);
        }
        if (line)
        {
            stroked[line].push_back(edge);
        }
    }
    if (!reader.finished())
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned long i = 1; i <= fills.size(); ++i)
    {
        Groups::iterator group = filled.find(i);
        if (group == filled.end())
        {
            continue;
        }
        FVM_SWFShapePaint paint = fills[i - 1];
        contours(group->second, paint);
        out.paints.push_back(paint);
    }
    for (unsigned long i = 1; i <= lines.size(); ++i)
    {
        Groups::iterator group = stroked.find(i);
        if (group == stroked.end())
        {
            continue;
        }
        FVM_SWFShapePaint paint = lines[i - 1];
        stroke_contours(group->second, paint);
        out.paints.push_back(paint);
    }
    return FVM_OK;
}
/* EN: Decode a complete shape before publishing its native descriptor.
 * RU: Декодировать фигуру целиком до публикации её дескриптора. */
FVM_Result decode(const unsigned char *bytes, size_t size, unsigned int tag, FVM_SWFShape &out)
{
    FVM_SWFReader reader(bytes, size);
    out.id = (unsigned int)reader.integer(2);
    if (!out.id || !fvm_swf_read_rect(reader, out.bounds))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (tag == FVM_SWF_TAG_DEFINE_SHAPE4)
    {
        FVM_PathBounds edge_bounds;
        if (!fvm_swf_read_rect(reader, edge_bounds))
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned long flags = reader.integer(1);
        if (!reader.good() || (flags & FVM_SWF_SHAPE4_RESERVED_MASK))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    fvm_detail::vector<FVM_SWFShapePaint> fills, lines;
    unsigned long fill_count = 0, line_count = 0;
    FVM_Result r = fvm_swf_read_styles(reader, tag, fills, lines, fill_count, line_count);
    if (r != FVM_OK)
    {
        return r;
    }
    return read_records(reader, tag, fills, lines, fill_count, line_count, out);
}
} // namespace


/* Publish a decoded solid shape only after complete validation; allocation failures leave it
 * intact. */
FVM_Result fvm_swf_read_shape(const unsigned char *bytes, size_t size, unsigned int tag, FVM_SWFShape &out)
{
    if (!bytes || (tag != FVM_SWF_TAG_DEFINE_SHAPE && tag != FVM_SWF_TAG_DEFINE_SHAPE2 &&
                   tag != FVM_SWF_TAG_DEFINE_SHAPE3 && tag != FVM_SWF_TAG_DEFINE_SHAPE4))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_SWFShape value;
        FVM_Result r = decode(bytes, size, tag, value);
        if (r != FVM_OK)
        {
            return r;
        }
        out.id = value.id;
        out.bounds = value.bounds;
        out.paints.swap(value.paints);
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See shape.hpp. / См. shape.hpp. */
FVM_Result fvm_swf_read_glyph(const unsigned char *bytes, size_t size,
    fvm_detail::vector<FVM_PathCommand> &out)
{
    FVM_SWFReader reader(bytes, size);
    fvm_detail::vector<FVM_SWFShapePaint> fills(1), lines;
    FVM_SWFShape shape;
    FVM_Result result = read_records(reader, FVM_SWF_TAG_DEFINE_SHAPE, fills, lines, 1, 0, shape);
    if (result == FVM_OK && !shape.paints.empty())
    {
        out.swap(shape.paints[0].commands);
    }
    return result;
}
