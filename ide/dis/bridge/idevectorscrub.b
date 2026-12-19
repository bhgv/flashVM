# Copyright (c) 2026 bhgv
# EN: Project held vector keys from checked root and symbol timelines.
# RU: Показывать удерживаемые векторные ключи корневого и вложенных таймлайнов.


# EN: Extract a checked direct path and its optional paint without owning the source document.
# RU: Извлечь проверенный прямой контур и оформление без владения исходным документом.
scrubshape(sys: Sys, name: string, fields: list of string): ref Shape
{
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


# EN: Read a checked project's supported asset definitions and project one frame.
# RU: Прочитать поддерживаемые определения проекта и показать нужный кадр.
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
    (valid, root, assets) := scrubassets(sys, rows);
    if (!valid) {
        return (0, "", nil);
    }
    identity := SvgMatrix(1.0, 0.0, 0.0, 1.0, 0.0, 0.0);
    return scrubtimeline(sys, root, assets, frame, frame - 1, identity, 0);
}


# EN: Resolve one root or child timeline, keeping the latest exposed key per visible layer.
# Return zero extent when this drawing needs its embedded cover instead.
# RU: Разрешить корневой или вложенный таймлайн по последним ключам видимых слоёв.
# Вернуть нулевую длину, если рисунку нужна встроенная обложка.
scrubtimeline(sys: Sys, rows: list of string, assets: array of ref ScrubAsset, frame, elapsed: int,
    parent: SvgMatrix, depth: int): (int, string, array of ref Shape)
{
    if (depth > SceneSlots) {
        return (0, "", nil);
    }
    shapes := array[MaxShapes] of ref Shape;
    label := "";
    visible := 0;
    accepting := 0;
    extent := 0;
    used := 0;
    key := 0;
    keys := 0;
    placements: list of string;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        (count, words) := sys->tokenize(row[2:], "|");
        case row[0] {
        'M' or 'N' or 'S' =>
            number := int hd words;
            if (row[0] == 'M') {
                number = int hd tl words;
            } else if (row[0] == 'N' && number == frame) {
                label = hd tl words;
            }
            if (number > extent) {
                extent = number;
            }
        'L' =>
            used = scrubtrack(sys, placements, assets, shapes, used, frame, elapsed, key, keys, parent, depth);
            if (used < 0) {
                return (0, "", nil);
            }
            visible = hd tl words == "1";
            accepting = keys = 0;
            placements = nil;
        'K' =>
            if (count != 1) {
                return (0, "", nil);
            }
            number := int hd words;
            if (number > extent) {
                extent = number;
            }
            keys++;
            accepting = visible && number <= frame;
            if (accepting) {
                key = number;
                placements = nil;
            }
        'P' =>
            if (accepting) {
                placements = row[2:] :: placements;
            }
        * =>
            return (0, "", nil);
        }
    }
    if (extent == 0 || frame > extent) {
        return (0, "", nil);
    }
    used = scrubtrack(sys, placements, assets, shapes, used, frame, elapsed, key, keys, parent, depth);
    if (used < 0) {
        return (0, "", nil);
    }
    return (extent, label, shapes[:used]);
}


# EN: Expand one exposed layer. A single held key keeps its child clocks across parent loops.
# RU: Развернуть экспозицию слоя. Одиночный удерживаемый ключ сохраняет ход дочерних клипов при повторе родителя.
scrubtrack(sys: Sys, rows: list of string, assets: array of ref ScrubAsset, shapes: array of ref Shape,
    used, frame, elapsed, key, keys: int, parent: SvgMatrix, depth: int): int
{
    age := frame - key;
    if (keys == 1) {
        age = elapsed;
    }
    for (rows = scrubrows(rows); rows != nil; rows = tl rows) {
        (unused, fields) := sys->tokenize(hd rows, "|");
        (valid, leaves) := scrubplacement(sys, fields, assets, age, parent, depth);
        if (!valid || used + len leaves > len shapes) {
            return -1;
        }
        for (i := 0; i < len leaves; i++) {
            shapes[used++] = leaves[i];
        }
    }
    return used;
}
