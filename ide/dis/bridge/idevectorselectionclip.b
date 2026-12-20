# Copyright (c) 2026 bhgv
# EN: Partition fill and stroke geometry at rectangular selection boundaries.
# RU: Разделить заливки и штрихи по границам рамки выделения.


# EN: Opaque scalable shapes can be separated; keep paint tied to bounds intact.
# RU: Разделять простые фигуры, сохраняя целостность оформления, зависящего от габаритов.
splittable(shape: ref Shape): int
{
    return shape.raster == nil && !shape.author &&
        (len shape.paint != 4 || (shape.paint[1] == 100 && shape.paint[2] == 100 && shape.paint[3] < 0));
}


# EN: Preserve the original stroke RGB when a combined path loses its fill.
# RU: Сохранить исходный цвет штриха при отделении его от заливки.
strokepiece(shape: ref Shape, nodes: array of Node): ref Shape
{
    color := shape.color;
    if (len shape.paint == 4) {
        color = shape.paint[0];
    }
    return ref Shape(color, shape.width, 0, nodes, nil, 0, nil, "", nil, nil);
}


# EN: Append one copied curve to a path buffer; start a new subpath after a gap.
# RU: Добавить скопированную кривую, начав новый подконтур после разрыва.
selectionspan(nodes: array of Node, used: int, edge: CutCurve, join: int): int
{
    if (used+2 > len nodes) {
        return -1;
    }
    a := Point(int edge.a.x, int edge.a.y);
    d := Point(int edge.d.x, int edge.d.y);
    if (a.x == d.x && a.y == d.y && edge.verb == Segment) {
        return used;
    }
    if (!used || !join || nodes[used-1].x != a.x || nodes[used-1].y != a.y) {
        nodes[used++] = Node(Move, a.x, a.y, 0, 0, 0, 0);
    }
    nodes[used++] = cutnode(edge, edge.d);
    return used;
}


# EN: Elevate one edge for clipping, preserving its original verb on output.
# RU: Повысить степень ребра для отсечения и сохранить его исходную команду.
selectioncurve(a, start: CutPoint, n: Node): CutCurve
{
    d := cutpoint(n.x, n.y);
    verb := n.verb;
    if (verb == Close) {
        d = start;
        verb = Segment;
    }
    b := cutlerp(a, d, 1.0/3.0);
    c := cutlerp(a, d, 2.0/3.0);
    if (verb == Quadratic) {
        q := cutpoint(n.cx, n.cy);
        b = cutlerp(a, q, 2.0/3.0);
        c = cutlerp(d, q, 2.0/3.0);
    } else if (verb == Cubic) {
        b = cutpoint(n.cx, n.cy);
        c = cutpoint(n.c2x, n.c2y);
    }
    return CutCurve(verb, a, b, c, d);
}


# EN: Separate an individual pressed stroke edge from its complete source.
# RU: Отделить отдельное ребро штриха, попавшее под указатель.
strokesegment(shape: ref Shape, edge: int): (array of Node, array of Node)
{
    outside := array[MaxNodes] of Node;
    inside := array[2] of Node;
    count := 0;
    selected := 0;
    start := cutpoint(0, 0);
    a := start;
    join := 0;
    for (i := 0; i < len shape.nodes; i++) {
        n := shape.nodes[i];
        if (n.verb == Move) {
            start = a = cutpoint(n.x, n.y);
            join = 0;
            continue;
        }
        curve := selectioncurve(a, start, n);
        if (i == edge) {
            selected = selectionspan(inside, 0, curve, 0);
            join = 0;
        } else {
            count = selectionspan(outside, count, curve, join);
            if (count < 0) {
                return (nil, nil);
            }
            join = 1;
        }
        a = curve.d;
    }
    if (selected < 2) {
        return (nil, nil);
    }
    return (outside[:count], inside[:selected]);
}


# EN: Select the connected subpath of a double-clicked stroke.
# RU: Выделить связный подконтур штриха по двойному щелчку.
strokecontour(shape: ref Shape, edge: int): (array of Node, array of Node)
{
    nodes := shape.nodes;
    first := edge;
    last := edge+1;
    while (first > 0 && nodes[first].verb != Move) {
        first--;
    }
    while (last < len nodes && nodes[last].verb != Move) {
        last++;
    }
    outside := array[len nodes-(last-first)] of Node;
    outside[0:] = nodes[:first];
    outside[first:] = nodes[last:];
    return (outside, nodes[first:last]);
}


# EN: Read the requested axis of a Bezier point.
# RU: Прочитать заданную ось точки Безье.
selectaxis(p: CutPoint, vertical: int): real
{
    if (vertical) {
        return p.y;
    }
    return p.x;
}


# EN: Add crossings of one rectangle edge using monotonic cubic intervals.
# A root exactly at a tangent changes no inside interval.
# RU: Добавить пересечения с одной стороной рамки по монотонным участкам.
# Касание не меняет принадлежность соседних участков.
selectionroots(edge: CutCurve, vertical: int, boundary: real, roots: array of real, count: int, math: Math): int
{
    a := selectaxis(edge.a, vertical);
    b := selectaxis(edge.b, vertical);
    c := selectaxis(edge.c, vertical);
    d := selectaxis(edge.d, vertical);
    if ((a <= boundary && b <= boundary && c <= boundary && d <= boundary) ||
        (a >= boundary && b >= boundary && c >= boundary && d >= boundary)) {
        return count;
    }
    extrema := array[4] of real;
    extrema[0] = 0.0;
    size := 1;
    qa := d-3.0*c+3.0*b-a;
    qb := 2.0*(c-2.0*b+a);
    qc := b-a;
    if (qa >= -0.00000001 && qa <= 0.00000001) {
        if (qb < -0.00000001 || qb > 0.00000001) {
            t := -qc/qb;
            if (t > 0.0 && t < 1.0) {
                extrema[size++] = t;
            }
        }
    } else {
        discriminant := qb*qb-4.0*qa*qc;
        if (discriminant > 0.0) {
            root := math->sqrt(discriminant);
            first := (-qb-root)/(2.0*qa);
            last := (-qb+root)/(2.0*qa);
            if (first > last) {
                (first, last) = (last, first);
            }
            if (first > 0.0 && first < 1.0) {
                extrema[size++] = first;
            }
            if (last > 0.0 && last < 1.0) {
                extrema[size++] = last;
            }
        }
    }
    extrema[size++] = 1.0;
    for (i := 1; i < size; i++) {
        lo := extrema[i-1];
        hi := extrema[i];
        (p, ignored) := cuteval(edge, lo);
        (q, unused) := cuteval(edge, hi);
        left := selectaxis(p, vertical);
        right := selectaxis(q, vertical);
        if ((left < boundary) == (right < boundary) || left == right) {
            continue;
        }
        for (k := 0; k < 30; k++) {
            mid := (lo+hi)*0.5;
            (at, tangent) := cuteval(edge, mid);
            if ((selectaxis(at, vertical) < boundary) == (left < boundary)) {
                lo = mid;
            } else {
                hi = mid;
            }
        }
        roots[count++] = (lo+hi)*0.5;
    }
    return count;
}


# EN: Partition a borrowed SVG stroke by its centerline within the marquee.
# Retain the original Bezier degree and handles outside the cut intervals.
# RU: Разделить штрих по его осевой линии в пределах рамки.
# Сохранить степень кривых и исходные ручки вне разрезанных участков.
clipstroke(shape: ref Shape, l, t, r, b: int, math: Math): (int, array of Node, array of Node)
{
    paths := array[] of {array[MaxNodes] of Node, array[MaxNodes] of Node};
    used := array[2] of {* => 0};
    roots := array[14] of real;
    start := cutpoint(0, 0);
    a := start;
    previous := -1;
    for (i := 0; i < len shape.nodes; i++) {
        n := shape.nodes[i];
        if (n.verb == Move) {
            start = a = cutpoint(n.x, n.y);
            previous = -1;
            continue;
        }
        curve := selectioncurve(a, start, n);
        a = curve.d;
        roots[0] = 0.0;
        size := selectionroots(curve, 0, real l, roots, 1, math);
        size = selectionroots(curve, 0, real r, roots, size, math);
        size = selectionroots(curve, 1, real t, roots, size, math);
        size = selectionroots(curve, 1, real b, roots, size, math);
        roots[size++] = 1.0;
        for (j := 2; j < size-1; j++) {
            value := roots[j];
            k := j;
            while (k > 1 && roots[k-1] > value) {
                roots[k] = roots[k-1];
                k--;
            }
            roots[k] = value;
        }
        for (j = 1; j < size; j++) {
            lo := roots[j-1];
            hi := roots[j];
            if (hi-lo < 0.0000001) {
                continue;
            }
            (p, unused) := cuteval(curve, (lo+hi)*0.5);
            inside := p.x >= real l && p.x <= real r && p.y >= real t && p.y <= real b;
            used[inside] = selectionspan(paths[inside], used[inside], cutslice(curve, lo, hi), previous == inside);
            if (used[inside] < 0) {
                return (0, nil, nil);
            }
            previous = inside;
        }
    }
    return (1, paths[0][:used[0]], paths[1][:used[1]]);
}
