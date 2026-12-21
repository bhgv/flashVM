# Copyright (c) 2026 bhgv
# EN: Prepare selectable pieces without modifying the saved SVG or its history.
# RU: Готовить выделяемые части без изменения SVG и истории.


# EN: Return only a partition still representing the exact committed array.
# RU: Вернуть разбиение только для текущего неизменяемого массива контуров.
selectionof(doc: ref Document): ref Selection
{
    if (doc == nil) {
        return nil;
    }
    part := doc.selection;
    if (doc.tool == Select && part != nil && part.source == doc.shapes) {
        return part;
    }
    return nil;
}


# EN: Keep the chosen or unchosen pieces in their original painter order.
# RU: Оставить выделенные либо остальные части в исходном порядке рисования.
selectionfilter(part: ref Selection, chosen: int): array of ref Shape
{
    paths := array[len part.pieces] of ref Shape;
    count := 0;
    for (i := 0; i < len part.pieces; i++) {
        if (part.chosen[i] == chosen) {
            paths[count++] = part.pieces[i];
        }
    }
    return paths[:count];
}


# EN: Adopt a complete bounded partition as transient owner-local selection.
# RU: Принять полное допустимое разбиение как временное выделение владельца.
adoptselection(doc: ref Document, paths: array of ref Shape, chosen: array of int): int
{
    if (len paths != len chosen || len paths > MaxShapes) {
        return Limit;
    }
    total := 0;
    selected := 0;
    for (i := 0; i < len paths; i++) {
        total += len paths[i].nodes;
        if (chosen[i]) {
            selected += len paths[i].nodes;
        }
    }
    if (total > MaxTotal || selected > MaxNodes) {
        return Limit;
    }
    doc.selection = nil;
    if (selected) {
        doc.selection = ref Selection(doc.shapes, paths, chosen);
    }
    if (doc.edit != nil) {
        doc.edit.selected = -1;
        doc.edit.mask = nil;
    }
    if (doc.presentation != nil) {
        doc.presentation.dirty = 1;
    }
    return Ok;
}


# EN: Translate a prepared selection from its immutable source in one Undo unit.
# RU: Сдвинуть подготовленное выделение одной операцией Undo.
moveselection(doc: ref Document, part: ref Selection, dx, dy: int): int
{
    if (!dx && !dy) {
        return Ok;
    }
    updated := array[len part.pieces] of ref Shape;
    updated[0:] = part.pieces;
    for (i := 0; i < len updated; i++) {
        if (!part.chosen[i]) {
            continue;
        }
        shape := *updated[i];
        if (shape.raster != nil) {
            return Conflict;
        }
        nodes := array[len shape.nodes] of Node;
        for (j := 0; j < len nodes; j++) {
            n := shape.nodes[j];
            if (n.verb != Close) {
                (n.x, n.y) = (n.x+dx, n.y+dy);
                if (!workspacepoint(n.x, n.y)) {
                    return Limit;
                }
            }
            if (n.verb == Cubic || n.verb == Quadratic) {
                (n.cx, n.cy) = (n.cx+dx, n.cy+dy);
                if (!workspacepoint(n.cx, n.cy)) {
                    return Limit;
                }
            }
            if (n.verb == Cubic) {
                (n.c2x, n.c2y) = (n.c2x+dx, n.c2y+dy);
                if (!workspacepoint(n.c2x, n.c2y)) {
                    return Limit;
                }
            }
            nodes[j] = n;
        }
        shape.nodes = nodes;
        shape.area = nil;
        updated[i] = ref shape;
    }
    status := vectorreplace(doc, updated, -1);
    if (status == Ok) {
        doc.selection = ref Selection(updated, updated, part.chosen);
    }
    return status;
}


# EN: Hit the uppermost painted region, preferring its actual ink edge to its fill.
# RU: Найти верхнюю видимую фигуру. Штрих её края имеет приоритет над заливкой.
selecthit(paths: array of ref Shape, chosen: array of int, p: Point): (int, int)
{
    for (i := len paths-1; i >= 0; i--) {
        if (chosen != nil && !chosen[i]) {
            continue;
        }
        shape := paths[i];
        radius := 0.0;
        if (shape.width > 0) {
            radius = real shape.width*0.5+3.0;
        }
        (distance, inside, edge, unused) := editprobe(nil, shape, p.x, p.y, radius);
        if (shape.width > 0 && distance <= radius*radius) {
            return (i, edge);
        }
        if (inside) {
            return (i, -1);
        }
    }
    return (-1, -1);
}


# EN: Separate an opaque fill without creating a second copy of its SVG ID.
# RU: Отделить непрозрачную заливку без дублирования её SVG ID.
fillpiece(shape: ref Shape, nodes: array of Node, joins: array of int): ref Shape
{
    return ref Shape(shape.color, 0, 1, nodes, nil, 0, joins, "", nil, nil);
}


# EN: Transfer the original ID to its first surviving piece if needed.
# RU: При необходимости передать исходный ID первой сохранившейся части.
keepselectionid(shape, source: ref Shape): ref Shape
{
    if (source.objectid == "") {
        return shape;
    }
    copy := *shape;
    copy.objectid = source.objectid;
    return ref copy;
}


# EN: Replace one source with private fill/stroke pieces and a checked selection flag.
# RU: Подготовить замену одного контура частями заливки или штриха и отметками выделения.
selectclick(doc: ref Document, ordinal, edge, whole: int): int
{
    source := doc.shapes[ordinal];
    if (!splittable(source) || source.width == 0) {
        return Conflict;
    }
    pieces := array[3] of ref Shape;
    flags := array[3] of {* => 0};
    count := 0;
    if (source.fill) {
        flags[count] = edge < 0;
        pieces[count++] = fillpiece(source, source.nodes, source.joins);
    }
    if (edge < 0) {
        pieces[count++] = strokepiece(source, source.nodes);
    } else {
        outside, inside: array of Node;
        if (whole) {
            (outside, inside) = strokecontour(source, edge);
        } else {
            (outside, inside) = strokesegment(source, edge);
        }
        if (len inside == 0) {
            return Conflict;
        }
        if (len outside != 0) {
            pieces[count++] = strokepiece(source, outside);
        }
        flags[count] = 1;
        pieces[count++] = strokepiece(source, inside);
    }
    owner := 0;
    for (i := 0; i < count; i++) {
        if (!flags[i]) {
            owner = i;
            break;
        }
    }
    pieces[owner] = keepselectionid(pieces[owner], source);
    paths := array[len doc.shapes+count-1] of ref Shape;
    chosen := array[len paths] of {* => 0};
    paths[0:] = doc.shapes[:ordinal];
    paths[ordinal:] = pieces[:count];
    paths[ordinal+count:] = doc.shapes[ordinal+1:];
    chosen[ordinal:] = flags[:count];
    return adoptselection(doc, paths, chosen);
}


# EN: Partition one open or filled path into drawable parts and their selection flags.
# RU: Разделить открытый контур или заливку на части с отметками выделения.
selectionboxpieces(shape: ref Shape, bounds: array of int, math: Math, work: ref Work): (array of ref Shape, array of int)
{
    l := bounds[0];
    t := bounds[1];
    r := bounds[2];
    b := bounds[3];
    (x0, y0, x1, y1) := editbounds(shape);
    plain := array[] of {shape};
    kept := array[] of {0};
    padding := (shape.width+1)/2;
    if (x1+padding < l || y1+padding < t || x0-padding > r || y0-padding > b) {
        return (plain, kept);
    }
    if (x0-padding >= l && y0-padding >= t && x1+padding <= r && y1+padding <= b) {
        return (plain, array[] of {shape.raster == nil});
    }
    if (!splittable(shape)) {
        return (plain, kept);
    }
    pieces := array[4] of ref Shape;
    chosen := array[4] of {* => 0};
    count := 0;
    if (shape.fill) {
        rect := figure(Rectangle, Point(l, t), Point(r, b));
        inputs := array[] of {CutResult(shape.nodes, shape.joins), CutResult(rect, nil)};
        inside := cutpaths(inputs, CutIntersect, work);
        if (inside == nil) {
            return (nil, nil);
        }
        if (len inside.nodes != 0) {
            outside := cutpaths(inputs, CutSubtract, work);
            if (outside == nil) {
                return (nil, nil);
            }
            if (len outside.nodes != 0) {
                pieces[count++] = fillpiece(shape, outside.nodes, outside.modes);
            }
            chosen[count] = 1;
            pieces[count++] = fillpiece(shape, inside.nodes, inside.modes);
        } else if (shape.width) {
            pieces[count++] = fillpiece(shape, shape.nodes, shape.joins);
        }
    }
    if (shape.width) {
        (ok, rest, grabbed) := clipstroke(shape, l, t, r, b, math);
        if (!ok) {
            return (nil, nil);
        }
        if (len rest) {
            pieces[count++] = strokepiece(shape, rest);
        }
        if (len grabbed) {
            chosen[count] = 1;
            pieces[count++] = strokepiece(shape, grabbed);
        }
    }
    owner := -1;
    selected := 0;
    for (i := 0; i < count; i++) {
        selected |= chosen[i];
        if (owner < 0 && !chosen[i]) {
            owner = i;
        }
    }
    if (!selected) {
        return (plain, kept);
    }
    if (owner < 0) {
        owner = 0;
    }
    pieces[owner] = keepselectionid(pieces[owner], shape);
    return (pieces[:count], chosen[:count]);
}


# EN: Select all vector pieces inside a nonempty marquee, atomically refusing unclear cuts.
# RU: Выделить части внутри непустой рамки, атомарно отклоняя неоднозначные разрезы.
selectbox(doc: ref Document, first, last: Point): int
{
    l := first.x;
    t := first.y;
    r := last.x;
    b := last.y;
    if (l > r) {
        (l, r) = (r, l);
    }
    if (t > b) {
        (t, b) = (b, t);
    }
    if (l == r || t == b) {
        return Conflict;
    }
    math := load Math Math->PATH;
    if (math == nil) {
        return Invalid;
    }
    bounds := array[] of {l, t, r, b};
    paths := array[MaxShapes] of ref Shape;
    chosen := array[MaxShapes] of int;
    count := 0;
    for (i := 0; i < len doc.shapes; i++) {
        (pieces, flags) := selectionboxpieces(doc.shapes[i], bounds, math, doc.work);
        if (pieces == nil || count+len pieces > MaxShapes) {
            return Limit;
        }
        paths[count:] = pieces;
        chosen[count:] = flags;
        count += len pieces;
    }
    return adoptselection(doc, paths[:count], chosen[:count]);
}


# EN: Apply a released AS3 arrow gesture to the current document generation.
# RU: Применить завершённый жест стрелки AS3 к текущему поколению документа.
selectgesture(doc: ref Document, first, last: Point, whole: int): int
{
    if (doc == nil || doc.tool != Select || len doc.points || doc.revision == Sys->Maxint ||
        !pointok(first.x, first.y) || !pointok(last.x, last.y)) {
        return Conflict;
    }
    dx := last.x-first.x;
    dy := last.y-first.y;
    moving := dx != 0 || dy != 0;
    if (doc.project != "") {
        if (moving) {
            return Conflict;
        }
        # A scene preview can select projected artwork without editing its definitions.
        # На просмотре сцены можно выделить видимую фигуру без правки её определения.
        (hit, nil) := selecthit(doc.shapes, nil, first);
        chosen := array[len doc.shapes] of {* => 0};
        if (hit >= 0) {
            chosen[hit] = 1;
        }
        return adoptselection(doc, doc.shapes, chosen);
    }
    part := selectionof(doc);
    if (part != nil && !whole) {
        (hit, unused) := selecthit(part.pieces, part.chosen, first);
        if (hit >= 0) {
            return moveselection(doc, part, dx, dy);
        }
    }
    doc.selection = nil;
    (ordinal, edge) := selecthit(doc.shapes, nil, first);
    if (whole && ordinal < 0 && doc.edit != nil) {
        ordinal = editpick(doc, first.x, first.y);
    }
    if (moving && ordinal < 0 && editpick(doc, first.x, first.y) < 0) {
        return selectbox(doc, first, last);
    }
    if (ordinal >= 0 && (!whole || edge >= 0) && (!moving || doc.edit == nil || doc.edit.selected != ordinal)) {
        shape := doc.shapes[ordinal];
        if (!moving || (edge < 0 && shape.fill && shape.width != 0)) {
            status := selectclick(doc, ordinal, edge, whole);
            if (status != Conflict) {
                if (status == Ok && moving) {
                    return moveselection(doc, selectionof(doc), dx, dy);
                }
                return status;
            }
        }
    }
    status := editpointer(doc, 1, first.x, first.y);
    if (status != Ok) {
        return status;
    }
    if (whole && ordinal >= 0 && !moving) {
        doc.edit.selected = ordinal;
        doc.edit.mode = 0;
    }
    return editpointer(doc, 3, last.x, last.y);
}


# EN: Copy selected outlines for the temporary blue overlay without changing the source.
# RU: Скопировать выделенные границы для временной подсветки без правки источника.
selectionoverlay(part: ref Selection): ref Shape
{
    nodes := array[MaxNodes] of Node;
    used := 0;
    for (i := 0; i < len part.pieces; i++) {
        if (part.chosen[i]) {
            path := part.pieces[i].nodes;
            nodes[used:] = path;
            used += len path;
        }
    }
    return ref Shape(16r1687df, 2, 0, nodes[:used], nil, 0, nil, "", nil, nil);
}
