# Copyright (c) 2026 bhgv
# EN: Edit the copied color and opacity of one selected document path.
# RU: Изменять цвет и прозрачность выделенного контура документа.


# EN: Return a selected immutable shape that is available for an appearance edit.
# RU: Вернуть неизменяемый выделенный контур, доступный для правки оформления.
appearanceowner(doc: ref Document): ref Shape
{
    if (doc == nil || doc.project != "" || doc.tool != Select || len doc.points || doc.edit == nil ||
        doc.edit.mode || doc.edit.selected < 0 || doc.edit.selected >= len doc.shapes ||
        doc.revision == Sys->Maxint) {
        return nil;
    }
    return doc.shapes[doc.edit.selected];
}


# EN: Return a private copy of the complete appearance, including defaults for legacy shapes.
# RU: Вернуть отдельную копию оформления со значениями по умолчанию для прежних контуров.
copyappearance(shape: ref Shape): array of int
{
    paint := array[] of {shape.color, 100, 100, -1};
    if (len shape.paint == 4) {
        paint[0:] = shape.paint;
    }
    return paint;
}


# EN: Replace one owned shape while retaining its index, geometry, and history ownership.
# RU: Заменить один контур с сохранением индекса, геометрии и истории документа.
commitappearance(doc: ref Document, shape: ref Shape): int
{
    selected := doc.edit.selected;
    updated := array[len doc.shapes] of ref Shape;
    updated[0:] = doc.shapes;
    updated[selected] = shape;
    return vectorreplace(doc, updated, selected);
}


# EN: Apply an RGB24 swatch to the selected fill, stroke or optional gradient end.
# Choosing the current gradient endpoint once more restores solid fill.
# RU: Применить цвет RGB24 к выделенной заливке, штриху или концу градиента.
# Повторный выбор текущего цвета конца возвращает сплошную заливку.
paintcolor(doc: ref Document, channel, rgb: int): int
{
    source := appearanceowner(doc);
    if (source == nil || channel < 0 || channel > 2 || rgb < 0 || rgb > 16rffffff) {
        return Conflict;
    }
    shape := *source;
    paint := copyappearance(source);
    if (channel == 0) {
        if (shape.fill && shape.color == rgb) {
            return Ok;
        }
        shape.color = rgb;
        shape.fill = 1;
    } else if (channel == 1) {
        if (shape.width && paint[0] == rgb) {
            return Ok;
        }
        paint[0] = rgb;
        if (!shape.width) {
            shape.width = doc.width;
        }
        if (!shape.fill) {
            shape.color = rgb;
        }
    } else {
        shape.fill = 1;
        if (paint[3] == rgb) {
            rgb = -1;
        }
        paint[3] = rgb;
    }
    shape.paint = paint;
    return commitappearance(doc, ref shape);
}


# EN: Copy the selected paint and record exactly one Undo unit for a change.
# RU: Скопировать оформление и записать ровно одну операцию Undo при изменении.
opacity(doc: ref Document, stroke, delta: int): int
{
    source := appearanceowner(doc);
    if (source == nil || (stroke != 0 && stroke != 1) || (delta != -10 && delta != 10)) {
        return Conflict;
    }
    if ((stroke && !source.width) || (!stroke && !source.fill)) {
        return Invalid;
    }
    paint := copyappearance(source);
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
    shape := *source;
    shape.paint = paint;
    return commitappearance(doc, ref shape);
}
