# Copyright (c) 2026 bhgv
# EN: Convert imported SVG primitives in their original real coordinates.
# RU: Преобразовывать примитивы SVG в исходных вещественных координатах.


# EN: Parse one primitive's attribute pairs and apply the inherited matrix.
# RU: Прочитать атрибуты примитива и применить матрицу родителя.
svgprimitive(name: string, attrs: array of string, matrix: SvgMatrix, r: ref Reader): array of Node
{
    path := ref SvgPath(array[MaxNodes] of Node, 0, matrix);
    zero := SvgPoint(0.0, 0.0);
    if (name == "rect") {
        x := svgvalue(attribute(attrs, "x", "0"), r);
        y := svgvalue(attribute(attrs, "y", "0"), r);
        w := svgvalue(attribute(attrs, "width", ""), r);
        h := svgvalue(attribute(attrs, "height", ""), r);
        if (!(w > 0.0 && h > 0.0)) {
            r.bad = 1;
            return nil;
        }
        svgappend(path, Move, SvgPoint(x, y), zero, zero, r);
        svgappend(path, Segment, SvgPoint(x+w, y), zero, zero, r);
        svgappend(path, Segment, SvgPoint(x+w, y+h), zero, zero, r);
        svgappend(path, Segment, SvgPoint(x, y+h), zero, zero, r);
        svgappend(path, Close, zero, zero, zero, r);
    } else if (name == "ellipse" || name == "circle") {
        x := svgvalue(attribute(attrs, "cx", "0"), r);
        y := svgvalue(attribute(attrs, "cy", "0"), r);
        rx, ry: real;
        if (name == "circle") {
            rx = ry = svgvalue(attribute(attrs, "r", ""), r);
        } else {
            rx = svgvalue(attribute(attrs, "rx", ""), r);
            ry = svgvalue(attribute(attrs, "ry", ""), r);
        }
        if (!(rx > 0.0 && ry > 0.0)) {
            r.bad = 1;
            return nil;
        }
        dx := rx*0.5522847498307934;
        dy := ry*0.5522847498307934;
        svgappend(path, Move, SvgPoint(x+rx, y), zero, zero, r);
        svgappend(path, Cubic, SvgPoint(x, y+ry), SvgPoint(x+rx, y+dy), SvgPoint(x+dx, y+ry), r);
        svgappend(path, Cubic, SvgPoint(x-rx, y), SvgPoint(x-dx, y+ry), SvgPoint(x-rx, y+dy), r);
        svgappend(path, Cubic, SvgPoint(x, y-ry), SvgPoint(x-rx, y-dy), SvgPoint(x-dx, y-ry), r);
        svgappend(path, Cubic, SvgPoint(x+rx, y), SvgPoint(x+dx, y-ry), SvgPoint(x+rx, y-dy), r);
        svgappend(path, Close, zero, zero, zero, r);
    } else if (name == "line") {
        a := SvgPoint(svgvalue(attribute(attrs, "x1", "0"), r), svgvalue(attribute(attrs, "y1", "0"), r));
        b := SvgPoint(svgvalue(attribute(attrs, "x2", "0"), r), svgvalue(attribute(attrs, "y2", "0"), r));
        svgappend(path, Move, a, zero, zero, r);
        svgappend(path, Segment, b, zero, zero, r);
    } else {
        points := ref Reader(attribute(attrs, "points", ""), 0, 0);
        verb := Move;
        for (;;) {
            space(points);
            if (points.bad || points.at == len points.text || r.bad) {
                break;
            }
            p := svgpair(points, zero);
            svgappend(path, verb, p, zero, zero, r);
            verb = Segment;
        }
        if (points.bad || path.used < 2) {
            r.bad = 1;
        }
        if (name == "polygon") {
            svgappend(path, Close, zero, zero, zero, r);
        }
    }
    if (r.bad) {
        return nil;
    }
    return path.nodes[0:path.used];
}
