# Copyright (c) 2026 bhgv
# EN: Own portable vector documents, gestures and immutable history.
# RU: Владеть векторными документами, жестами и неизменяемой историей.
implement Idevector;
include "sys.m";
include "idevector.m";
include "uibridge.m";
include "math.m";
include "fircompiler.m";


# Allocate every scalar explicitly; arrays hold immutable path references only.
create(): ref Document
{
    return ref Document(nil, "", 0, 0, Brush, 16r245ac4, 8, 0, nil, 0,
                        array[16] of array of ref Shape, 0,
                        array[16] of array of ref Shape, 0, nil, "", 0, nil, 100, Point(500, 300), Brush, nil, nil, 0, 0, 20.0, 0, nil, "", nil, -1, 0, 0, nil);
}


# Bound both coordinates before storing any sample or imported command.
pointok(x, y: int): int
{
    return x >= 0 && x <= 1000 && y >= 0 && y <= 600;
}


# EN: Check persisted SVG geometry across the paired desk, including its pasteboard.
# RU: Проверить геометрию SVG на рабочем поле парного редактора, включая монтажный стол.
workspacepoint(x, y: int): int
{
    return x >= -4000 && x <= 5000 && y >= -2400 && y <= 3000;
}


# Form a closed rectangle or four-cubic ellipse from two bounded corners.
# Returned nodes are private immutable values. Ellipse approximation uses tangent
# controls at kappa=0.55228475 and integer half-extents. Odd extents may
# shrink by one logical unit; all control points stay inside the requested box.
figure(tool: int, a, b: Point): array of Node
{
    if (tool == Line) {
        return array[] of {Node(Move, a.x, a.y, 0, 0, 0, 0), Node(Segment, b.x, b.y, 0, 0, 0, 0)};
    }
    left := a.x;
    right := b.x;
    top := a.y;
    bottom := b.y;
    if (left > right) {
        (left, right) = (right, left);
    }
    if (top > bottom) {
        (top, bottom) = (bottom, top);
    }
    if (tool == Rectangle) {
        return array[] of {Node(Move, left, top, 0, 0, 0, 0), Node(Segment, right, top, 0, 0, 0, 0),
            Node(Segment, right, bottom, 0, 0, 0, 0), Node(Segment, left, bottom, 0, 0, 0, 0), Node(Close, 0, 0, 0, 0, 0, 0)};
    }
    x := (left + right) / 2;
    y := (top + bottom) / 2;
    rx := (right - left) / 2;
    ry := (bottom - top) / 2;
    cx := (rx * 552285 + 500000) / 1000000;
    cy := (ry * 552285 + 500000) / 1000000;
    return array[] of {Node(Move, x+rx, y, 0, 0, 0, 0),
        Node(Cubic, x, y+ry, x+rx, y+cy, x+cx, y+ry),
        Node(Cubic, x-rx, y, x-cx, y+ry, x-rx, y+cy),
        Node(Cubic, x, y-ry, x-rx, y-cy, x-cx, y-ry),
        Node(Cubic, x+rx, y, x+cx, y-ry, x+rx, y-cy),
        Node(Close, 0, 0, 0, 0, 0, 0)};
}


# Convert active samples to an immutable raw polyline or primitive preview.
# No fitting or decimation occurs here; release refinement belongs to a worker.
draft(doc: ref Document): ref Shape
{
    return draftgeometry(doc, doc.points[0:doc.used], doc.tool == Brush);
}


# EN: Build a raw vector snapshot. Only the legacy dot uses a coverage cache.
# RU: Построить сырую векторную копию. Маска нужна только старому режиму точки.
draftgeometry(doc: ref Document, points: array of Point, coverage: int): ref Shape
{
    if (doc.tool != Brush && doc.tool != Pen) {
        fill := doc.fill;
        if (doc.tool == Line) {
            fill = 0; # An open line is always a stroke, regardless of the closed-shape preference.
        }
        return authorpath(doc, 1, fill, figure(doc.tool, points[0], points[len points - 1]));
    }
    if (len points == 1) {
        p := points[0];
        left := p.x - doc.width / 2;
        top := p.y - doc.width / 2;
        right := left + doc.width;
        bottom := top + doc.width;
        if (left < 0) {
            left = 0;
        }
        if (top < 0) {
            top = 0;
        }
        if (right > 1000) {
            right = 1000;
        }
        if (bottom > 600) {
            bottom = 600;
        }
        area: array of byte;
        if (coverage) {
            area = zerobytes(GridBytes);
            nib(area, p, doc.width);
        }
        tool := Ellipse;
        if (doc.width == 1) {
            tool = Rectangle;
            if (left == 1000) {
                left--;
            }
            if (top == 600) {
                top--;
            }
            right = left + 1;
            bottom = top + 1;
        }
        color := doc.color;
        if (doc.tool == Pen && doc.strokeColor >= 0) {
            color = doc.strokeColor;
        }
        return ref Shape(color, 0, 1,
            figure(tool, Point(left, top), Point(right, bottom)), area, doc.tool, nil, "", nil, nil);
    }
    nodes := array[len points] of Node;
    nodes[0] = Node(Move, points[0].x, points[0].y, 0, 0, 0, 0);
    for (i := 1; i < len points; i++) {
        nodes[i] = Node(Segment, points[i].x, points[i].y, 0, 0, 0, 0);
    }
    color := doc.color;
    if (doc.tool == Pen && doc.strokeColor >= 0) {
        color = doc.strokeColor;
    }
    return ref Shape(color, doc.width, 0, nodes, nil, doc.tool, nil, "", nil, nil);
}


# Return a private array of immutable path references, optionally with live preview.
# No path/node array escapes into mutable editor control.
visible(doc: ref Document): array of ref Shape
{
    count := len doc.shapes;
    extra := len doc.points != 0;
    shapes := array[count + extra] of ref Shape;
    if (count != 0) {
        shapes[0:] = doc.shapes;
    }
    if (extra) {
        shapes[count] = draft(doc);
    }
    return shapes;
}


# Keep the16 newest immutable history entries. Caller owns stack and depth.
push(stack: array of array of ref Shape, depth: int, shapes: array of ref Shape): int
{
    if (depth == len stack) {
        stack[0:] = stack[1:];
        depth--;
    }
    stack[depth] = shapes;
    return depth + 1;
}


# Drop the gesture without changing committed state or its revision.
cancel(doc: ref Document)
{
    if (doc.presentation != nil && len doc.points != 0) {
        doc.presentation.dirty = 1;
    }
    if (doc.edit != nil && doc.edit.mode != 0) {
        if (doc.edit.base != nil) {
            doc.shapes = doc.edit.base;
        }
        doc.edit.mode = 0;
        doc.edit.base = nil;
    }
    doc.points = nil;
    doc.used = 0;
    doc.nativecapture = 0;
}


# Admit bounded samples and commit one complete gesture as one Undo unit.
# At sample capacity commit the retained raw trace rather than cancel visible ink.
advance(doc: ref Document, phase, x, y, smooth: int): int
{
    capacity := 0;
    if (doc == nil || phase < 1 || phase > 3 || !pointok(x, y)) {
        return Invalid;
    }
    if (doc.project != "") {
        return Conflict;
    }
    if (doc.tool == Zoom) {
        return zoompointer(doc, phase, x, y);
    }
    if (doc.tool >= Select && doc.tool <= Nodes) {
        return editpointer(doc, phase, x, y);
    }
    if (doc.tool < Brush || doc.tool > Pen || doc.color < 0 || doc.color > 16rffffff ||
        doc.width < 1 || doc.width > 32 || (doc.fill != 0 && doc.fill != 1)) {
        return Invalid;
    }
    if (doc.tool == Line) {
        return lineadvance(doc, phase, x, y);
    }
    if (phase == 1) {
        if (len doc.points != 0 || len doc.shapes == MaxShapes || doc.revision == 2147483647) {
            return Conflict;
        }
        total := 0;
        for (i := 0; i < len doc.shapes; i++) {
            total += len doc.shapes[i].nodes;
        }
        # Reserve the maximum raw gesture budget before starting a new stroke.
        if (total > MaxTotal - MaxNodes) {
            return Limit;
        }
        doc.points = array[64] of Point;
        doc.points[0] = Point(x, y);
        doc.used = 1;
    } else {
        if (len doc.points == 0) {
            return Conflict;
        }
        previous := doc.points[doc.used - 1];
        if (previous.x != x || previous.y != y) {
            if (doc.tool != Brush && doc.tool != Pen) {
                doc.points[1] = Point(x, y);
                doc.used = 2;
            } else {
                if (doc.used == MaxNodes) {
                    capacity = 1;
                    phase = 3;
                } else {
                    if (doc.used == len doc.points) {
                        points := array[len doc.points * 2] of Point;
                        points[0:] = doc.points;
                        doc.points = points;
                    }
                    doc.points[doc.used++] = Point(x, y);
                }
            }
        }
    }
    if (phase == 3) {
        doc.nundo = push(doc.undo, doc.nundo, doc.shapes);
        doc.shapes = visible(doc);
        doc.nredo = 0;
        for (i := 0; i < len doc.redo; i++) {
            doc.redo[i] = nil;
        }
        doc.revision++;
        cancel(doc);
        if (smooth) {
            result := refine(doc);
            if (result != Ok) {
                return result;
            }
        }
    }
    if (capacity) {
        return Limit;
    }
    return Ok;
}


# Pure model entry: collect raw points, then refine once after release.
# Borrow the sole owner's document; return explicit admission/geometry status.
pointer(doc: ref Document, phase, x, y: int): int
{
    return advance(doc, phase, x, y, 1);
}


# Live pane entry: commit raw ink as one history unit without contour processing.
# Caller sends a separate immutable snapshot to its scheduled Limbo worker.
defer(doc: ref Document, phase, x, y: int): int
{
    return advance(doc, phase, x, y, 0);
}


# Move immutable snapshots between bounded stacks. Each admitted transition is
# a new document revision; saved revision is untouched, conservatively dirty.
history(doc: ref Document, redo: int): int
{
    if (doc == nil || doc.project != "" || len doc.points != 0 ||
        doc.revision == 2147483647 || (redo != 0 && redo != 1)) {
        return 0;
    }
    finish(doc);
    if (redo) {
        if (doc.nredo == 0) {
            return 0;
        }
        doc.nundo = push(doc.undo, doc.nundo, doc.shapes);
        doc.shapes = doc.redo[--doc.nredo];
        doc.redo[doc.nredo] = nil;
    } else {
        if (doc.nundo == 0) {
            return 0;
        }
        doc.nredo = push(doc.redo, doc.nredo, doc.shapes);
        doc.shapes = doc.undo[--doc.nundo];
        doc.undo[doc.nundo] = nil;
    }
    doc.selection = nil;
    doc.revision++;
    return 1;
}


# Implementation fragment owns the one serialization/cache algorithm; it shares
# only this module's types/functions, never mutable module-global cache state.
include "idevectorwire.b";


include "idevectorxml.b";
include "idevectorids.b";
include "idevectorscenepaths.b";
include "idevectorscene.b";
include "idevectorscrub.b";
include "idevectorscenemasks.b";
include "idevectorscrubassets.b";
include "idevectorbound.b";
include "idevectorraster.b";
include "idevectorclipscript.b";
include "idevectorclipnest.b";
include "idevectorlibrary.b";
include "idevectorlibrarysample.b";
include "idevectortiming.b";
include "idevectortweenpreview.b";
include "idevectortweenresample.b";
include "idevectorswlexport.b";
include "idevectorswlshape.b";
include "idevectorfile.b";
include "idevectorstyles.b";
include "idevectorappearance.b";
include "idevectorgeometry.b";
include "idevectorimportmath.b";
include "idevectorimportpath.b";
include "idevectorimportarc.b";
include "idevectorimportfigures.b";
include "idevectorimport.b";
include "idevectorcoverage.b";

include "idevectorchain.b";

include "idevectoredit.b";
include "idevectorselection.b";
include "idevectorselectionclip.b";

include "idevectorviewport.b";
include "idevectorbrushfit.b";

include "idevectorcancel.b";

include "idevectorbrushgeometry.b";
include "idevectormergedrawing.b";
include "idevectorsavedbrush.b";
include "idevectorbrushcommit.b";
include "idevectorpainttopology.b";
include "idevectorcutcurve.b";
include "idevectorcutintersections.b";
include "idevectorcutcontacts.b";
include "idevectorcutcoincidence.b";
include "idevectorcutsupport.b";
include "idevectorcutwinding.b";
include "idevectorcutspans.b";
include "idevectorcutboundary.b";
include "idevectorcutindex.b";
include "idevectorcutgraph.b";
include "idevectorcutoutline.b";
include "idevectorbrushsweep.b";
include "idevectorbrushunion.b";
