# Copyright (c) 2026 bhgv
# EN: Apply an opacity change to the selected document path.
# RU: Применить изменение прозрачности к выделенному контуру документа.


# EN: Copy the selected paint and record exactly one Undo unit for a change.
# RU: Скопировать оформление и записать ровно одну операцию Undo при изменении.
opacity(doc: ref Document, stroke, delta: int): int
{
    if (doc == nil || doc.tool != Select || len doc.points || doc.edit == nil ||
        doc.edit.mode || doc.edit.selected < 0 || doc.edit.selected >= len doc.shapes ||
        doc.revision == Sys->Maxint || (stroke != 0 && stroke != 1) || (delta != -10 && delta != 10)) {
        return Conflict;
    }
    selected := doc.edit.selected;
    shape := doc.shapes[selected];
    if ((stroke && !shape.width) || (!stroke && !shape.fill)) {
        return Invalid;
    }
    paint := array[] of {shape.color, 100, 100, -1};
    if (len shape.paint == 4) {
        paint[0:] = shape.paint;
    }
    index := 1 + stroke;
    next := paint[index] + delta;
    if (next < 0) {
        next = 0;
    } else if (next > 100) {
        next = 100;
    }
    if (next == paint[index]) {
        return Ok;
    }
    paint[index] = next;
    updated := array[len doc.shapes] of ref Shape;
    updated[0:] = doc.shapes;
    updated[selected] = ref Shape(shape.color, shape.width, shape.fill, shape.nodes, shape.area,
        shape.author, shape.joins, shape.objectid, paint);
    doc.nundo = push(doc.undo, doc.nundo, doc.shapes);
    doc.nredo = 0;
    doc.shapes = updated;
    doc.revision++;
    doc.edit.boundshape = nil;
    if (doc.presentation != nil) {
        doc.presentation.dirty = 1;
    }
    return Ok;
}
