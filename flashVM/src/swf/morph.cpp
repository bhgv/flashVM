/* Copyright (c) 2026 bhgv
 * EN: Connect paired morph edges without changing their correspondence at intersections.
 * RU: Сборка парных рёбер морфинга с сохранением соответствия в пересечениях.
 */
#include "morph.hpp"
#include "shape_edges.hpp"
#include "../details/hash_table.hpp"
#include <cstdio>

namespace
{


/* EN: Walk one endpoint edge stream; only the start assigns styles.
 * RU: Обход рёбер одной фигуры; стили задаёт начальная фигура. */
class EdgeStream
{
    FVM_SWFReader &reader_;            /* Exact boundary of this endpoint's SHAPE record. */
    unsigned fill_bits_, line_bits_;  /* Widths of style selectors. */
    unsigned long fills_, lines_;    /* Available style counts. */
    long x_, y_;                       /* Position in twips. */
    bool boundary_, end_;              /* Stroke separation and SHAPE end marker. */
    size_t records_;                   /* Bound even non-drawing changes. */

  public:
    unsigned long fill0, fill1, line;  /* Styles carried by the current start edge. */


    /* EN: Prepare to read the first edge or move. / RU: Подготовиться к чтению первого ребра или переноса. */
    EdgeStream(FVM_SWFReader &reader, unsigned long fills, unsigned long lines)
        : reader_(reader), fill_bits_((unsigned)reader.bits(4)), line_bits_((unsigned)reader.bits(4)),
          fills_(fills), lines_(lines), x_(0), y_(0), boundary_(true), end_(false), records_(0),
          fill0(0), fill1(0), line(0)
    {
    }


    /* EN: Return one endpoint edge, or report its end separately from malformed input.
     * RU: Вернуть одно ребро, отличая конец фигуры от некорректного ввода. */
    FVM_Result next(FVM_SWFEdge &edge)
    {
        if (end_)
        {
            return FVM_NOT_FOUND;
        }
        while (++records_ <= 131072)
        {
            if (reader_.bits(1))
            {
                edge.begin = boundary_;
                boundary_ = false;
                return fvm_swf_read_edge(reader_, x_, y_, edge) ? FVM_OK : FVM_INVALID_ARGUMENT;
            }
            const unsigned flags = (unsigned)reader_.bits(5);
            if (!reader_.good())
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (!flags)
            {
                end_ = true;
                return reader_.finished() ? FVM_NOT_FOUND : FVM_INVALID_ARGUMENT;
            }
            if (flags & 16)
            {
                return FVM_INVALID_ARGUMENT;
            }
            boundary_ = boundary_ || (flags & 9) != 0;
            if (flags & 1)
            {
                const unsigned width = (unsigned)reader_.bits(5);
                x_ = reader_.signed_bits(width);
                y_ = reader_.signed_bits(width);
                if (!fvm_swf_shape_coordinate(x_) || !fvm_swf_shape_coordinate(y_))
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            if (flags & 2)
            {
                fill0 = reader_.bits(fill_bits_);
            }
            if (flags & 4)
            {
                fill1 = reader_.bits(fill_bits_);
            }
            if (flags & 8)
            {
                line = reader_.bits(line_bits_);
            }
            if (!reader_.good() || fill0 > fills_ || fill1 > fills_ || line > lines_)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        return FVM_UNSUPPORTED;
    }
};


/* EN: The endpoints of one edge pair move together. / RU: Координаты пары рёбер движутся вместе. */
struct Pair
{
    FVM_SWFEdge start; /* Edge at ratio zero. */
    FVM_SWFEdge end;   /* Corresponding edge at maximum ratio. */
};

typedef fvm_detail::vector<Pair> Pairs;
typedef fvm_detail::map<unsigned long, Pairs> Groups;


/* EN: Group a pair by the exact key of its moving vertex.
 * RU: Сгруппировать пару по точному ключу движущейся вершины. */
fvm_detail::string key(const Pair &edge, bool end)
{
    char buffer[96];
    std::sprintf(buffer, "%ld,%ld,%ld,%ld", end ? edge.start.x1 : edge.start.x0,
        end ? edge.start.y1 : edge.start.y0, end ? edge.end.x1 : edge.end.x0,
        end ? edge.end.y1 : edge.end.y0);
    return fvm_detail::string(buffer);
}


/* EN: Append matching coordinate commands to both endpoints.
 * RU: Добавить соответствующие команды координат в обе фигуры. */
void command(FVM_SWFMorphPaint &paint, const Pair &pair, FVM_PathVerb verb)
{
    FVM_SWFShapePaint *paints[] = {&paint.start, &paint.end};
    const FVM_SWFEdge *edges[] = {&pair.start, &pair.end};
    const double scale = FVM_SWF_TWIPS_PER_PIXEL;
    for (unsigned index = 0; index < 2; ++index)
    {
        const FVM_SWFEdge &edge = *edges[index];
        FVM_PathCommand value = {};
        value.verb = verb;
        if (verb == FVM_PATH_QUADRATIC)
        {
            value.x[0] = edge.curve ? edge.cx / scale : (edge.x0 + edge.x1) / (2 * scale);
            value.y[0] = edge.curve ? edge.cy / scale : (edge.y0 + edge.y1) / (2 * scale);
            value.x[1] = edge.x1 / scale;
            value.y[1] = edge.y1 / scale;
        }
        else if (verb != FVM_PATH_CLOSE)
        {
            value.x[0] = (verb == FVM_PATH_MOVE ? edge.x0 : edge.x1) / scale;
            value.y[0] = (verb == FVM_PATH_MOVE ? edge.y0 : edge.y1) / scale;
        }
        paints[index]->commands.push_back(value);
    }
}


/* EN: Link one fill's boundaries using paired vertices, preserving holes.
 * RU: Соединить границы заливки по парным вершинам с сохранением отверстий. */
void outline(const Pairs &pairs, FVM_SWFMorphPaint &paint)
{
    fvm_detail::map<fvm_detail::string, size_t> heads;
    fvm_detail::vector<size_t> next(pairs.size());
    fvm_detail::vector<unsigned char> used(pairs.size());
    for (size_t index = pairs.size(); index; --index)
    {
        size_t &head = heads[key(pairs[index - 1], false)];
        next[index - 1] = head;
        head = index;
    }
    for (size_t first = 0; first < pairs.size(); ++first)
    {
        if (used[first])
        {
            continue;
        }
        const fvm_detail::string origin = key(pairs[first], false);
        command(paint, pairs[first], FVM_PATH_MOVE);
        size_t current = first + 1;
        while (current)
        {
            const size_t index = current - 1;
            const Pair &edge = pairs[index];
            used[index] = 1;
            command(paint, edge, edge.start.curve || edge.end.curve ? FVM_PATH_QUADRATIC : FVM_PATH_LINE);
            const fvm_detail::string endpoint = key(edge, true);
            if (endpoint == origin)
            {
                break;
            }
            size_t &head = heads[endpoint];
            while (head && used[head - 1])
            {
                head = next[head - 1];
            }
            current = head;
        }
        command(paint, pairs[first], FVM_PATH_CLOSE);
    }
}


/* EN: Keep authored stroke order and finish loops at matching endpoint boundaries.
 * RU: Сохранить порядок штрихов и замкнуть петли с совпадающими концами. */
void strokes(const Pairs &pairs, FVM_SWFMorphPaint &paint)
{
    fvm_detail::string origin, endpoint;
    bool open = false;
    for (size_t index = 0; index < pairs.size(); ++index)
    {
        const Pair &edge = pairs[index];
        const fvm_detail::string start = key(edge, false);
        if (!open || edge.start.begin || edge.end.begin || start != endpoint)
        {
            command(paint, edge, FVM_PATH_MOVE);
            origin = start;
            open = true;
        }
        command(paint, edge, edge.start.curve || edge.end.curve ? FVM_PATH_QUADRATIC : FVM_PATH_LINE);
        endpoint = key(edge, true);
        if (!paint.start.no_close && endpoint == origin)
        {
            command(paint, edge, FVM_PATH_CLOSE);
            open = false;
        }
    }
}


/* EN: Assign the same styles to each pair of edges before connecting contours.
 * RU: Назначить общий стиль каждой паре рёбер перед сборкой контуров. */
FVM_Result read_pairs(FVM_SWFReader &first, FVM_SWFReader &last, FVM_SWFMorphPaints &fills,
    FVM_SWFMorphPaints &lines, FVM_SWFMorph &out)
{
    EdgeStream start(first, (unsigned long)fills.size(), (unsigned long)lines.size()), end(last, 0, 0);
    Groups filled, stroked;
    size_t count = 0;
    for (;;)
    {
        Pair edge;
        const FVM_Result a = start.next(edge.start);
        const FVM_Result b = end.next(edge.end);
        if (a == FVM_NOT_FOUND && b == FVM_NOT_FOUND)
        {
            break;
        }
        if (a != FVM_OK || b != FVM_OK)
        {
            return a == FVM_UNSUPPORTED || b == FVM_UNSUPPORTED ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
        }
        if (++count > 65536)
        {
            return FVM_UNSUPPORTED;
        }
        if (start.fill0 && start.fill0 != start.fill1)
        {
            Pair reversed = {fvm_swf_reverse_edge(edge.start), fvm_swf_reverse_edge(edge.end)};
            filled[start.fill0].push_back(reversed);
        }
        if (start.fill1 && start.fill1 != start.fill0)
        {
            filled[start.fill1].push_back(edge);
        }
        if (start.line)
        {
            stroked[start.line].push_back(edge);
        }
    }

    for (size_t index = 0; index < fills.size(); ++index)
    {
        const Groups::iterator found = filled.find((unsigned long)index + 1);
        if (found != filled.end())
        {
            outline(found->second, fills[index]);
            out.start.paints.push_back(fills[index].start);
            out.end.paints.push_back(fills[index].end);
        }
    }
    for (size_t index = 0; index < lines.size(); ++index)
    {
        const Groups::iterator found = stroked.find((unsigned long)index + 1);
        if (found != stroked.end())
        {
            strokes(found->second, lines[index]);
            out.start.paints.push_back(lines[index].start);
            out.end.paints.push_back(lines[index].end);
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See morph.hpp. / См. morph.hpp. */
FVM_Result fvm_swf_read_morph(const unsigned char *data, size_t size, bool extended, FVM_SWFMorph &out)
{
    FVM_SWFReader header(data, size);
    out.start.id = out.end.id = (unsigned)header.integer(2);
    if (!out.start.id || !fvm_swf_read_rect(header, out.start.bounds) || !fvm_swf_read_rect(header, out.end.bounds))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (extended)
    {
        FVM_PathBounds edge_bounds;
        if (!fvm_swf_read_rect(header, edge_bounds) || !fvm_swf_read_rect(header, edge_bounds) ||
            (header.integer(1) & ~3UL))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    const size_t offset = (size_t)header.integer(4), begin = header.position();
    if (!header.good() || offset >= size - begin)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFReader first(data + begin, offset), last(data + begin + offset, size - begin - offset);
    FVM_SWFMorphPaints fills, lines;
    const FVM_Result result = fvm_swf_read_morph_styles(first, extended, fills, lines);
    return result == FVM_OK ? read_pairs(first, last, fills, lines, out) : result;
}
