# Copyright (c) 2026 bhgv
# EN: Edit the copied color and opacity of one selected document path.
# RU: Изменять цвет и прозрачность выделенного контура документа.


# EN: Create one owned path using the pane's fill and line colors.
# RU: Создать контур с текущими цветами заливки и линии окна.
authorpath(doc: ref Document, width, fill: int, nodes: array of Node): ref Shape
{
    color := doc.color;
    paint: array of int;
    if (doc.strokeColor >= 0 && width > 0) {
        if (fill) {
            paint = array[] of {doc.strokeColor, 100, 100, -1};
        } else {
            color = doc.strokeColor;
        }
    }
    return ref Shape(color, width, fill, nodes, nil, 0, nil, "", paint, nil);
}


# EN: Preserve the legacy low bits and pack optional stroke RGB in bits 8–31.
# RU: Сохранить младшие флаги и упаковать цвет линии в биты 8–31.
authorflags(doc: ref Document): int
{
    flags := doc.fill | ((len doc.chain != 0) << 1) | (doc.brushMode << 2) | (doc.brushTip << 6);
    if (doc.strokeColor >= 0) {
        flags |= 32 | (doc.strokeColor << 8);
    }
    return flags;
}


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


# EN: Read the one selected piece available for the appearance editor.
# RU: Прочитать одну выделенную часть для редактора оформления.
selectedpaint(doc: ref Document): ref Shape
{
    part := selectionof(doc);
    if (part != nil && doc.revision < Sys->Maxint && !len doc.points) {
        i := singlepaintpart(part);
        if (i >= 0) {
            return part.pieces[i];
        }
        return nil;
    }
    return appearanceowner(doc);
}


# EN: Multi-piece selections retain separate paints without a shared style.
# RU: У выделения из нескольких частей нет одного общего оформления.
singlepaintpart(part: ref Selection): int
{
    chosen := -1;
    for (i := 0; i < len part.chosen; i++) {
        if (part.chosen[i]) {
            if (chosen >= 0) {
                return -1;
            }
            chosen = i;
        }
    }
    return chosen;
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
    part := selectionof(doc);
    if (part != nil) {
        index := singlepaintpart(part);
        if (index < 0) {
            return Conflict;
        }
        pieces := array[len part.pieces] of ref Shape;
        pieces[0:] = part.pieces;
        pieces[index] = shape;
        status := vectorreplace(doc, pieces, -1);
        if (status == Ok) {
            doc.selection = ref Selection(pieces, pieces, part.chosen);
        }
        return status;
    }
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
    source := selectedpaint(doc);
    if (source == nil || channel < 0 || channel > 2 || rgb < 0 || rgb > 16rffffff) {
        return Conflict;
    }
    if (channel == 0 && !source.fill && source.width && selectionof(doc) != nil) {
        channel = 1;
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
    source := selectedpaint(doc);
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


# EN: Format the exact current paint for the selected contour's editor.
# RU: Сформировать точное оформление выделенного контура для поля ввода.
appearance(doc: ref Document): string
{
    shape := selectedpaint(doc);
    if (shape == nil) {
        return "";
    }
    codec := load Uibridge Uibridge->PATH;
    if (codec == nil) {
        return "";
    }
    paint := copyappearance(shape);
    fill := "-";
    line := "-";
    gradient := "-";
    if (shape.fill) {
        fill = "#" + codec->hexword(shape.color)[2:];
    }
    if (shape.width) {
        line = "#" + codec->hexword(paint[0])[2:];
    }
    if (paint[3] >= 0) {
        gradient = "#" + codec->hexword(paint[3])[2:];
    }
    return fill + "," + line + "," + string shape.width + "," +
        string paint[1] + "," + string paint[2] + "," + gradient;
}


# EN: Parse a single paint token without applying it to the borrowed shape.
# RU: Прочитать одно поле цвета без изменения заимствованного контура.
appearancecolor(text: string, reader: ref Reader): int
{
    if (text == "-") {
        return -1;
    }
    return colour(text, reader);
}


# EN: Replace all six fields together after validating their values and relationships.
# RU: Заменить все шесть полей вместе после проверки значений и их согласованности.
applyappearance(doc: ref Document, text: string): int
{
    source := selectedpaint(doc);
    if (source == nil) {
        return Conflict;
    }
    sys := load Sys Sys->PATH;
    if (sys == nil || len text > 48) {
        return Invalid;
    }
    values := sceneitems(sys, text, ",", 6);
    if (values == nil) {
        return Invalid;
    }
    reader := ref Reader("", 0, 0);
    fill := appearancecolor(values[0], reader);
    stroke := appearancecolor(values[1], reader);
    width := integer(values[2], reader);
    fillalpha := integer(values[3], reader);
    strokealpha := integer(values[4], reader);
    gradient := appearancecolor(values[5], reader);
    if (reader.bad || width < 0 || width > 32 || fillalpha < 0 || fillalpha > 100 ||
        strokealpha < 0 || strokealpha > 100 || (width == 0) != (stroke < 0) ||
        (fill < 0 && (stroke < 0 || gradient >= 0))) {
        return Invalid;
    }
    shape := *source;
    shape.width = width;
    shape.fill = fill >= 0;
    shape.color = fill;
    if (fill < 0) {
        shape.color = stroke;
    }
    if (stroke < 0) {
        stroke = shape.color;
    }
    paint := copyappearance(source);
    if (shape.color == source.color && shape.fill == source.fill && width == source.width &&
        stroke == paint[0] && fillalpha == paint[1] && strokealpha == paint[2] && gradient == paint[3]) {
        return Ok;
    }
    shape.paint = array[] of {stroke, fillalpha, strokealpha, gradient};
    return commitappearance(doc, ref shape);
}
