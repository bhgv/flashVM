# Copyright (c) 2026 bhgv
# EN: Rasterize portable vector paint and refine immutable brush snapshots.
# RU: Растеризовать векторную краску и уточнять неизменяемые снимки кисти.


# Bounded logical paint grid. Cell edges use the SVG canvas coordinates.
GridWidth: con 1000; # Raster authoring precision is one logical canvas unit.
GridHeight: con 600; # Paint never escapes the document page.
GridBytes: con 75000; # Packed immutable coverage, eight horizontal cells per byte.
RawContour: con 65536; # Explicit boundary complexity bound before approximation.


# Allocate private zeroed scalar storage using bounded doubling copies. Plain
# Limbo scalar arrays are uninitialized; mask bits must never inherit freed data.
# size is a positive internal byte count. Array copies run through Dis primitives,
# avoiding one interpreted assignment per cell of the full coverage/palette grid.
zerobytes(size: int): array of byte
{
    bytes := array[size] of byte;
    bytes[0] = byte 0;
    for (used := 1; used < size;) {
        next := used * 2;
        if (next > size) {
            next = size;
        }
        bytes[used:] = bytes[0:next - used];
        used = next;
    }
    return bytes;
}


# Read a borrowed packed area; outside the canvas is empty. No allocation/mutation.
covered(area: array of byte, x, y: int): int
{
    if (x < 0 || y < 0 || x >= GridWidth || y >= GridHeight) {
        return 0;
    }
    index := y * GridWidth + x;
    return (int area[index >> 3] & (1 << (index & 7))) != 0;
}


# Add one in-page cell to a private area. Out-of-page contributions are clipped.
cover(area: array of byte, x, y: int)
{
    if (x >= 0 && x < GridWidth && y >= 0 && y < GridHeight) {
        index := y * GridWidth + x;
        area[index >> 3] |= byte (1 << (index & 7));
    }
}


# Stamp a circular nib of integer diameter1..32 into caller-owned coverage.
# Pixel-centre sampling handles diameter1 and even diameters without empty dots.
nib(area: array of byte, p: Point, diameter: int)
{
    if (p.x == GridWidth) {
        p.x--;
    }
    if (p.y == GridHeight) {
        p.y--;
    }
    left := p.x - diameter / 2;
    top := p.y - diameter / 2;
    cx := 2 * left + diameter;
    cy := 2 * top + diameter;
    for (y := top; y < top + diameter; y++) {
        dy := 2 * y + 1 - cy;
        for (x := left; x < left + diameter; x++) {
            dx := 2 * x + 1 - cx;
            if (dx * dx + dy * dy <= diameter * diameter) {
                cover(area, x, y);
            }
        }
    }
}


# Sweep a nib along every major-axis cell between two copied samples, endpoints included.
# Interpolation fills fast pointer gaps; only bounded integer arithmetic is used.
sweep(area: array of byte, a, b: Point, diameter: int)
{
    dx := b.x - a.x;
    dy := b.y - a.y;
    steps := dx;
    if (steps < 0) {
        steps = -steps;
    }
    high := dy;
    if (high < 0) {
        high = -high;
    }
    if (high > steps) {
        steps = high;
    }
    if (steps == 0) {
        nib(area, a, diameter);
        return;
    }
    for (step := 0; step <= steps; step++) {
        nib(area, Point(a.x + dx * step / steps, a.y + dy * step / steps), diameter);
    }
}


# Private flattened edge; no mutable document or renderer handle is retained.
PaintEdge: adt
{
    a: Point; # Initial logical coordinate.
    b: Point; # Final logical coordinate.
};


# Rasterize immutable generic path geometry, or borrow its canonical brush coverage.
# Returned new masks are private; borrowed canonical masks are never written here.
# Curves use eight fixed subdivisions for union sampling; SVG geometry stays intact.
shapearea(shape: ref Shape, work: ref Work): array of byte
{
    if (shape.area != nil) {
        return shape.area;
    }
    area := zerobytes(GridBytes);
    edges := array[len shape.nodes * 33 + 1] of PaintEdge;
    count := 0;
    start := Point(0, 0);
    previous := start;
    opened := 0;
    for (index := 0; index < len shape.nodes; index++) {
        checkwork(work);
        node := shape.nodes[index];
        finish := Point(node.x, node.y);
        if (node.verb == Move) {
            if (opened && shape.fill) {
                edges[count++] = PaintEdge(previous, start);
            }
            start = finish;
            previous = start;
            opened = 1;
        } else if (node.verb == Quadratic || node.verb == Cubic) {
            origin := previous;
            for (part := 1; part <= 32; part++) {
                point := curvepoint(origin,node,part,32);
                edges[count++] = PaintEdge(previous, point);
                previous = point;
            }
        } else {
            if (node.verb == Close) {
                finish = start;
                opened = 0;
            }
            edges[count++] = PaintEdge(previous, finish);
            previous = finish;
        }
    }
    if (opened && shape.fill) {
        edges[count++] = PaintEdge(previous, start);
    }
    if (shape.width > 0) {
        for (index = 0; index < count; index++) {
            sweep(area, edges[index].a, edges[index].b, shape.width);
        }
    }
    if (!shape.fill) {
        return area;
    }
    crossings := array[count] of (int, int);
    for (y := 0; y < GridHeight; y++) {
        checkwork(work);
        used := 0;
        scan := 2 * y + 1;
        for (index = 0; index < count; index++) {
            edge := edges[index];
            direction := 0;
            if (2 * edge.a.y <= scan && scan < 2 * edge.b.y) {
                direction = 1;
            } else if (2 * edge.b.y <= scan && scan < 2 * edge.a.y) {
                direction = -1;
            }
            if (direction != 0) {
                x := 2 * edge.a.x + (scan - 2 * edge.a.y) * (edge.b.x - edge.a.x) / (edge.b.y - edge.a.y);
                at := used;
                while (at > 0 && crossings[at - 1].t0 > x) {
                    crossings[at] = crossings[at - 1];
                    at--;
                }
                crossings[at] = (x, direction);
                used++;
            }
        }
        winding := 0;
        last := 0;
        for (index = 0; index < used; index++) {
            (x, direction) := crossings[index];
            if (winding != 0) {
                for (cell := last / 2; 2 * cell + 1 < x; cell++) {
                    cover(area, cell, y);
                }
            }
            winding += direction;
            last = x;
        }
    }
    return area;
}


# Test touching/overlapping canonical coverage, including diagonal cell contact.
# Inputs are borrowed immutable masks; return1 without changing either one.
touches(a, b: array of byte, work: ref Work): int
{
    for (index := 0; index < GridBytes; index++) {
        if (index % 512 == 0) {
            checkwork(work);
        }
        bits := int a[index];
        if (bits == 0) {
            continue;
        }
        if ((bits & int b[index]) != 0) {
            return 1;
        }
        for (bit := 0; bit < 8; bit++) {
            if ((bits & (1 << bit)) == 0) {
                continue;
            }
            cell := index * 8 + bit;
            x := cell % GridWidth;
            y := cell / GridWidth;
            for (dy := -1; dy <= 1; dy++) {
                for (dx := -1; dx <= 1; dx++) {
                    if (covered(b, x + dx, y + dy)) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}


# Trace filled-cell edges with consistent winding. Separate loops and holes become
# explicit M/L/Z subpaths of one filled vector shape. No contour fitting runs in move.
# Return nil on explicit complexity limit; callers retain already committed raw ink.
contours(area: array of byte, work: ref Work): array of Node
{
    figureleft := GridWidth;
    figureright := 0;
    figuretop := GridHeight;
    figurebottom := 0;
    stride := GridWidth + 1;
    edges := zerobytes(stride * (GridHeight + 1));
    seeds := array[RawContour] of int;
    nseeds := 0;
    for (index := 0; index < GridBytes; index++) {
        if (index % 512 == 0) {
            checkwork(work);
        }
        bits := int area[index];
        if (bits == 0) {
            continue;
        }
        for (bit := 0; bit < 8; bit++) {
            if ((bits & (1 << bit)) == 0) {
                continue;
            }
            cell := index * 8 + bit;
            x := cell % GridWidth;
            y := cell / GridWidth;
            if (x < figureleft) {
                figureleft = x;
            }
            if (x+1 > figureright) {
                figureright = x+1;
            }
            if (y < figuretop) {
                figuretop = y;
            }
            if (y+1 > figurebottom) {
                figurebottom = y+1;
            }
            if (!covered(area, x, y - 1)) {
                vertex := y * stride + x;
                if (edges[vertex] == byte 0) {
                    if (nseeds == len seeds) {
                        return nil;
                    }
                    seeds[nseeds++] = vertex;
                }
                edges[vertex] |= byte 1;
            }
            if (!covered(area, x + 1, y)) {
                vertex := y * stride + x + 1;
                if (edges[vertex] == byte 0) {
                    if (nseeds == len seeds) {
                        return nil;
                    }
                    seeds[nseeds++] = vertex;
                }
                edges[vertex] |= byte 2;
            }
            if (!covered(area, x, y + 1)) {
                vertex := (y + 1) * stride + x + 1;
                if (edges[vertex] == byte 0) {
                    if (nseeds == len seeds) {
                        return nil;
                    }
                    seeds[nseeds++] = vertex;
                }
                edges[vertex] |= byte 4;
            }
            if (!covered(area, x - 1, y)) {
                vertex := (y + 1) * stride + x;
                if (edges[vertex] == byte 0) {
                    if (nseeds == len seeds) {
                        return nil;
                    }
                    seeds[nseeds++] = vertex;
                }
                edges[vertex] |= byte 8;
            }
        }
    }
    nodes := array[MaxNodes] of Node;
    used := 0;
    points := array[RawContour] of Point;
    for (seed := 0; seed < nseeds; seed++) {
        checkwork(work);
        vertex := seeds[seed];
        while (edges[vertex] != byte 0) {
            count := 1;
            points[0] = Point(vertex % stride, vertex / stride);
            at := vertex;
            direction := 0;
            while ((int edges[at] & (1 << direction)) == 0) {
                direction++;
            }
            for (;;) {
                checkwork(work);
                edges[at] &= byte (255 ^ (1 << direction));
                x := at % stride;
                y := at / stride;
                if (direction == 0) {
                    x++;
                }
                if (direction == 1) {
                    y++;
                }
                if (direction == 2) {
                    x--;
                }
                if (direction == 3) {
                    y--;
                }
                next := Point(x, y);
                if (count > 1 &&
                    (points[count - 1].x - points[count - 2].x) * (next.y - points[count - 1].y) ==
                    (points[count - 1].y - points[count - 2].y) * (next.x - points[count - 1].x)) {
                    points[count - 1] = next;
                } else {
                    if (count == RawContour) {
                        return nil;
                    }
                    points[count++] = next;
                }
                at = y * stride + x;
                if (at == vertex) {
                    break;
                }
                found := 0;
                for (choice := 0; choice < 4; choice++) {
                    turn := 1;
                    if (choice == 1) {
                        turn = 0;
                    }
                    if (choice == 2) {
                        turn = 3;
                    }
                    if (choice == 3) {
                        turn = 2;
                    }
                    selected := (direction + turn) % 4;
                    if ((int edges[at] & (1 << selected)) != 0) {
                        direction = selected;
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    return nil;
                }
            }
            path := points[0:count];
            if (len path < 4) {
                return nil;
            }
            fitted := brushfitwork(path,figureright-figureleft,figurebottom-figuretop,work);
            if (len fitted < 4) {
                return nil;
            }
            if (used + len fitted > MaxNodes) {
                return nil;
            }
            nodes[used:] = fitted;
            used += len fitted;
        }
    }
    return nodes[0:used];
}


# Refine only a private worker snapshot. The owner publishes the returned shapes
# only for a matching revision. History is untouched; all old shapes remain immutable.
# Return Limit on contour budget failure, preserving the raw committed preview.
refineone(doc: ref Document): int
{
    checkwork(doc.work);
    count := len doc.shapes;
    if (count == 0) {
        return Ok;
    }
    last := doc.shapes[count - 1];
    if (last.author == Pen) {
        if (last.width == 0) {
            replacement := array[count] of ref Shape;
            replacement[0:] = doc.shapes;
            replacement[count - 1] = ref Shape(last.color, 0, last.fill, last.nodes, last.area, 0, nil, last.objectid, last.paint, nil);
            doc.shapes = replacement;
            return Ok;
        }
        if (len last.nodes == MaxNodes) {
            return Limit;
        }
        nodes := array[len last.nodes + 1] of Node;
        nodes[0] = last.nodes[0];
        for (index := 1; index < len last.nodes; index++) {
            a := last.nodes[index - 1];
            b := last.nodes[index];
            nodes[index] = Node(Quadratic, (a.x + b.x) / 2, (a.y + b.y) / 2, a.x, a.y, 0, 0);
        }
        nodes[len last.nodes] = last.nodes[len last.nodes - 1];
        replacement := array[count] of ref Shape;
        replacement[0:] = doc.shapes;
        replacement[count - 1] = ref Shape(last.color, last.width, 0, nodes, nil, 0, nil, last.objectid, last.paint, nil);
        doc.shapes = replacement;
        return Ok;
    }
    if (last.author != Brush && last.author != BrushCurves) {
        return Ok;
    }
    return mergebrush(doc, last);
}


# Refine every unprocessed raw gesture in creation order on a private snapshot.
# Latest-wins workers may supersede older jobs; no earlier stroke is then skipped.
# Failed bounded refinements leave their original visible ink and report Limit.
refinework(doc: ref Document): int
{
    index := 0;
    status := Ok;
    while (index < len doc.shapes) {
        checkwork(doc.work);
        if (doc.shapes[index].author == 0) {
            index++;
            continue;
        }
        work := create();
        work.shapes = doc.shapes[0:index + 1];
        work.work = doc.work;
        result := refineone(work);
        if (result != Ok) {
            status = result;
            index++;
            continue;
        }
        tail := len doc.shapes - index - 1;
        joined := array[len work.shapes + tail] of ref Shape;
        joined[0:] = work.shapes;
        if (tail != 0) {
            joined[len work.shapes:] = doc.shapes[index + 1:];
        }
        doc.shapes = joined;
        index = len work.shapes;
    }
    return status;
}
