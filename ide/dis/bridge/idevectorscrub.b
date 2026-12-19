# Copyright (c) 2026 bhgv
# EN: Project held vector keys from the root of a validated SVG scene.
# RU: Показывать удерживаемые векторные ключи корня проверенной сцены SVG.


# EN: Extract a checked direct path and its optional paint without owning the source document.
# RU: Извлечь проверенный прямой контур и оформление без владения исходным документом.
scrubshape(sys: Sys, fields: list of string): ref Shape
{
    name := hd fields;
    fields = tl fields;
    if (hd fields != "0") {
        return nil;
    }
    fields = tl fields;
    rgb := int hd fields;
    fields = tl fields;
    width := int hd fields;
    fields = tl fields;
    fill := int hd fields;
    fields = tl fields;
    appearance := hd fields;
    geometry := hd tl fields;
    reader := ref Reader("", 0, 0);
    nodes := pathdata(geometry, reader);
    if (reader.bad || len nodes == 0) {
        return nil;
    }
    paint: array of int;
    for (at := 0; at < len appearance && appearance[at] != ';'; at++) {
        if (appearance[at] == ':') {
            end := at+1;
            while (end < len appearance && appearance[end] != ';') {
                end++;
            }
            values := sceneitems(sys, appearance[at+1:end], ",", 4);
            if (values == nil) {
                return nil;
            }
            paint = array[] of {int values[0], int values[1], int values[2], int values[3]};
            break;
        }
    }
    if (name == "~") {
        name = "";
    }
    return ref Shape(rgb, width, fill, nodes, nil, 0, nil, name, paint);
}


# EN: Return frame extent, label and held exposures for a flat vector scene.
# Zero extent leaves the embedded cover in use when a library or tween is present.
# RU: Вернуть длину, метку и удерживаемые ключи плоской векторной сцены.
# Нулевая длина оставляет встроенную обложку у сцены с библиотекой или интерполяцией.
sceneexposure(doc: ref Document, frame: int): (int, string, array of ref Shape)
{
    if (doc == nil || doc.scene == "" || frame < 1 || frame > SceneFrames) {
        return (0, "", nil);
    }
    sys := load Sys Sys->PATH;
    if (sys == nil) {
        return (0, "", nil);
    }
    (unused, rows) := sys->tokenize(doc.scene, "\n");
    shapes := array[MaxShapes] of ref Shape;
    label := "";
    visible := 0;
    accepting := 0;
    extent := 0;
    layer := 0;
    used := 0;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        (count, words) := sys->tokenize(row[2:], "|");
        case row[0] {
        'M' or 'N' =>
            if (row[0] == 'M') {
                frames := int hd tl words;
                if (frames > extent) {
                    extent = frames;
                }
            } else {
                number := int hd words;
                if (number > extent) {
                    extent = number;
                }
                if (number == frame) {
                    label = hd tl words;
                }
            }
        'S' =>
            continue;
        'L' =>
            layer = used;
            visible = hd tl words == "1";
            accepting = 0;
        'K' =>
            if (count != 1) {
                return (0, "", nil);
            }
            number := int hd words;
            if (number > extent) {
                extent = number;
            }
            accepting = visible && number <= frame;
            if (accepting) {
                used = layer;
            }
        'P' =>
            if (count < 7 || hd tl words != "0") {
                return (0, "", nil);
            }
            if (accepting) {
                if (used == len shapes) {
                    return (0, "", nil);
                }
                shape := scrubshape(sys, words);
                if (shape == nil) {
                    return (0, "", nil);
                }
                shapes[used++] = shape;
            }
        * =>
            return (0, "", nil);
        }
    }
    if (extent == 0 || frame > extent) {
        return (0, "", nil);
    }
    return (extent, label, shapes[:used]);
}
