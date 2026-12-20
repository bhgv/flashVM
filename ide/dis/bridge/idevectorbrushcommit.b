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
    if (exact == nil || len exact > budget) {
        exact = brushpieces(raw, budget, doc.work);
    }
    if (exact == nil) {
        return Limit;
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
