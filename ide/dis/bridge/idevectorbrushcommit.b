# Copyright (c) 2026 bhgv
# EN: Admit copied brush points and combine opaque SVG fills using vector geometry.
# RU: Принимать копии точек кисти и обрабатывать непрозрачные заливки векторно.


# EN: Admit a complete gesture in one transaction. Duplicate final samples do
# not turn a dot into a line. No coverage grid is created in the pane owner.
# RU: Принять полный мазок одной транзакцией. Повторы не превращают точку
# в отрезок. Владелец окна не строит маску покрытия.
brushpoints(doc: ref Document, packed: array of int, deferred: int): int
{
    if (doc == nil || doc.project != "" || doc.tool != Brush || len doc.points ||
        len doc.shapes == MaxShapes || doc.revision == 2147483647 ||
        len packed < 2 || len packed > MaxNodes) {
        return Invalid;
    }
    positions := array[len packed] of Point;
    count := 0;
    previous := -1;
    for (i := 0; i < len packed; i++) {
        point := packed[i];
        if (point < 0 || point > 601600) {
            return Invalid;
        }
        if (point != previous) {
            positions[count++] = Point(point%1001, point/1001);
            previous = point;
        }
    }
    shape := draftgeometry(doc, positions[:count], 0);
    shape.author = BrushCurves;
    if (count == 1 && doc.brushTip) {
        shape.nodes = brushsquare(positions[0], positions[0], doc.width);
    }
    if (doc.brushMode || doc.brushTip) {
        shape.paint = array[] of {doc.brushMode, packed[0], doc.brushTip};
    }
    total := len shape.nodes;
    for (i = 0; i < len doc.shapes; i++) {
        total += len doc.shapes[i].nodes;
    }
    if (total > MaxTotal) {
        return Limit;
    }
    replacement := array[len doc.shapes+1] of ref Shape;
    replacement[0:] = doc.shapes;
    replacement[len doc.shapes] = shape;
    for (i = 0; i < len doc.redo; i++) {
        doc.redo[i] = nil;
    }
    status := vectorreplace(doc, replacement, -1);
    if (status == Ok && !deferred) {
        return refine(doc);
    }
    return status;
}


# EN: Commit the new brush shape as fill-only. If the Boolean operation
# refuses a merge, keep the same opaque vector footprint on this exposure.
# If an exact sweep exceeds its budget, use bounded round vector pieces.
# RU: Записать мазок как заливку без обводки. При отказе объединения
# сохранить тот же векторный отпечаток в текущем кадре. При отказе
# точного построения использовать ограниченные круглые части мазка.
brushvectorfill(doc: ref Document, raw: ref Shape, exact: array of Node): int
{
    budget := MaxTotal;
    for (i := 0; i < len doc.shapes-1; i++) {
        budget -= len doc.shapes[i].nodes;
    }
    if (budget > MaxNodes) {
        budget = MaxNodes;
    }
    square := raw.width > 0 && len raw.paint == 3 && raw.paint[2];
    if (square || exact == nil || len exact > budget) {
        exact = brushpieces(raw, budget, doc.work);
    }
    if (exact == nil) {
        return Limit;
    }
    if (len raw.paint == 3 && raw.paint[0]) {
        return brushlimitedfill(doc, raw, exact);
    }
    outlined := ref Shape(raw.color, 0, 1, exact, nil, 0, nil, "", nil, nil);
    status := brushjoincurves(doc, outlined);
    if (status != Ok) {
        status = brushcarve(doc, outlined);
    }
    if (status != Ok) {
        status = brushseparate(doc, outlined);
    }
    return status;
}


# EN: Paint on the current exposure using the captured brush mode. Each
# protected SVG region is clipped geometrically on the private worker.
# RU: Рисовать на текущем кадре с зафиксированным режимом кисти. Защищённые
# области SVG отсекаются геометрически в отдельном воркере.
brushlimitedfill(doc: ref Document, raw: ref Shape, nodes: array of Node): int
{
    mode := raw.paint[0];
    count := len doc.shapes-1;
    if (mode == 3) {
        doc.shapes = doc.shapes[:count];
        return Ok;
    }
    origin := Point(raw.paint[1]%1001, raw.paint[1]/1001);
    selected := -1;
    if (mode == 4) {
        for (i := count-1; i >= 0; i--) {
            shape := doc.shapes[i];
            if (shape.fill) {
                (area, winding) := paintmeasure(shape.nodes, origin, doc.work);
                if (winding) {
                    selected = i;
                    break;
                }
            }
        }
    }
    current := ref Shape(raw.color, 0, 1, nodes, nil, 0, raw.joins, "", nil, nil);
    for (i := 0; i < count && len current.nodes; i++) {
        shape := doc.shapes[i];
        if (!brushoverlaps(current, array[] of {shape})) {
            continue;
        }
        operation := CutSubtract;
        boundary: array of Node;
        if (selected == i) {
            operation = CutIntersect;
            boundary = shape.nodes;
        } else if (shape.fill && (mode == 2 || (mode == 4 && (selected < 0 || i > selected)))) {
            boundary = shape.nodes;
        }
        if (boundary != nil) {
            result := cutpaths(array[] of {CutResult(current.nodes, current.joins), CutResult(boundary, shape.joins)}, operation, doc.work);
            if (result == nil) {
                return Limit;
            }
            current.nodes = result.nodes;
            if (current.joins != nil) {
                current.joins = result.modes;
            }
        }
    }
    for (i = 0; i < count && len current.nodes; i++) {
        shape := doc.shapes[i];
        if (!shape.width || (mode == 4 && selected >= 0 && i < selected) ||
            !brushoverlaps(current, array[] of {shape})) {
            continue;
        }
        outline := brushlinecover(shape, doc.work);
        if (outline == nil) {
            return Limit;
        }
        result := cutboolean(array[] of {CutResult(current.nodes, current.joins), CutResult(outline, nil)}, 0, doc.work);
        if (result == nil) {
            return Limit;
        }
        current.nodes = result.nodes;
        if (current.joins != nil) {
            current.joins = result.modes;
        }
    }
    if (!len current.nodes) {
        doc.shapes = doc.shapes[:count];
        return Ok;
    }
    return brushseparate(doc, current);
}


# EN: Approximate protected stroke coverage with compact vector nib sweeps.
# The standard page limit bounds both coordinates and the number of segments.
# RU: Аппроксимировать защищённую обводку векторными отпечатками кисти.
# Лимит страницы ограничивает координаты и количество сегментов.
brushlinecover(shape: ref Shape, work: ref Work): array of Node
{
    nodes := shape.nodes;
    result := array[MaxNodes] of Node;
    used := 0;
    start := Point(0, 0);
    previous := start;
    for (i := 0; i < len nodes; i++) {
        checkwork(work);
        node := nodes[i];
        endpoint := Point(node.x, node.y);
        if (node.verb == Move) {
            start = previous = endpoint;
            continue;
        }
        steps := 1;
        if (node.verb == Close) {
            endpoint = start;
        } else if (node.verb == Cubic || node.verb == Quadratic) {
            steps = 8;
        }
        origin := previous;
        for (step := 1; step <= steps; step++) {
            next := endpoint;
            if (step < steps) {
                next = curvepoint(origin, node, step, steps);
            }
            if (len result-used < 8) {
                return nil;
            }
            if (!brushequal(previous, next)) {
                capsule := brushroundclip(previous, next, shape.width, 1);
                if (shape.width == 1) {
                    capsule = brushthin(previous, next);
                }
                if (capsule == nil) {
                    return nil;
                }
                result[used:] = capsule;
                used += len capsule;
            }
            previous = next;
        }
    }
    if (used == 0) {
        return nil;
    }
    return result[:used];
}


# EN: Cut the fresh outline out of neighboring opaque fills of another color.
# Preserve their order and original curves outside the intersections. If a
# candidate needs a combined color merge or another paint model, keep the old
# scene intact so the caller may append the new vector stroke independently.
# RU: Вычесть новый контур из соседних непрозрачных заливок другого цвета.
# Сохранить их порядок и кривые вне пересечений. При сложном оформлении
# либо смешанном объединении оставить сцену для добавления отдельного мазка.
brushcarve(doc: ref Document, stroke: ref Shape): int
{
    count := len doc.shapes-1;
    (left, top, right, bottom) := editbounds(stroke);
    replacement := array[MaxShapes] of ref Shape;
    retained := 0;
    total := len stroke.nodes;
    for (i := 0; i < count; i++) {
        if (retained >= MaxShapes-1) {
            return Conflict;
        }
        before := doc.shapes[i];
        (a, b, c, d) := editbounds(before);
        padding := (before.width+1)/2;
        if (c+padding < left || a-padding > right || d+padding < top || b-padding > bottom) {
            replacement[retained++] = before;
            total += len before.nodes;
            continue;
        }
        if (before.author != 0 || !before.fill || before.width != 0 || before.color == stroke.color ||
            before.objectid != "" || before.paint != nil || before.raster != nil) {
            return Conflict;
        }
        inputs := array[] of {CutResult(before.nodes, before.joins), CutResult(stroke.nodes, stroke.joins)};
        cut := cutboolean(inputs, 0, doc.work);
        if (cut == nil) {
            return Conflict;
        }
        if (len cut.nodes == 0) {
            continue;
        }
        pieces := paintregions(before.color, nil, cut.nodes, cut.modes, doc.work);
        if (pieces == nil || retained+len pieces >= MaxShapes) {
            return Conflict;
        }
        for (piece := 0; piece < len pieces; piece++) {
            replacement[retained++] = pieces[piece];
            total += len pieces[piece].nodes;
        }
    }
    if (retained >= MaxShapes || total > MaxTotal) {
        return Conflict;
    }
    replacement[retained++] = stroke;
    doc.shapes = replacement[:retained];
    return Ok;
}
