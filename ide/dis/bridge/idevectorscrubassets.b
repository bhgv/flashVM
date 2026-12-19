# Copyright (c) 2026 bhgv
# EN: Resolve shared vector symbols and local MovieClip timelines for scene preview.
# RU: Разрешать общие векторные символы и локальные таймлайны MovieClip при просмотре.


# EN: Borrow one checked asset's definition and registration for independent placements.
# RU: Хранить проверенное определение и рамку одного ресурса для его экземпляров.
ScrubAsset: adt {
    art: ref Shape;          # Vector definition or nil / векторное определение или nil.
    rows: list of string;    # Ordered child timeline / строки вложенного таймлайна.
    extent: int;             # Child timeline frame count / число кадров дочернего таймлайна.
    left: int;               # Registration left / левая граница размещения.
    top: int;                # Registration top / верхняя граница размещения.
    width: int;              # Positive extent on X / длина по X.
    height: int;             # Positive extent on Y / длина по Y.
};


# EN: Split a checked sequence into its root rows and supported ordered assets.
# RU: Разделить проверенную последовательность на корневые строки и поддерживаемые ресурсы.
scrubassets(sys: Sys, rows: list of string): (int, list of string, array of ref ScrubAsset)
{
    assets := array[SceneSlots] of ref ScrubAsset;
    root: list of string;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        case row[0] {
        'B' or 'G' or 'A' or 'C' =>
            return (0, nil, nil);
        'V' =>
            (unused, fields) := sys->tokenize(row[2:], "|");
            slot := int hd fields - 1;
            art := scrubshape(sys, "", tl tl fields);
            if (art == nil) {
                return (0, nil, nil);
            }
            (left, top, right, bottom) := editbounds(art);
            width := right - left;
            height := bottom - top;
            if (width < 1) {
                width = 1;
            }
            if (height < 1) {
                height = 1;
            }
            assets[slot] = ref ScrubAsset(art, nil, 1, left, top, width, height);
        'T' =>
            header := sceneitems(sys, row, "|", 7);
            slot := int header[1] - 1;
            (ending, body, extent) := scrubclip(sys, tl rows);
            if (extent == 0) {
                return (0, nil, nil);
            }
            assets[slot] = ref ScrubAsset(nil, body, extent, 0, 0, int header[5], int header[6]);
            rows = ending;
        * =>
            root = row :: root;
        }
    }
    return (1, scrubrows(root), assets);
}


# EN: Reverse the accumulated rows without changing any record text.
# RU: Развернуть собранные строки без изменения текста записей.
scrubrows(rows: list of string): list of string
{
    ordered: list of string;
    for (; rows != nil; rows = tl rows) {
        ordered = hd rows :: ordered;
    }
    return ordered;
}


# EN: Capture one checked child timeline and its extent up to the matching E row.
# RU: Снять проверенный вложенный таймлайн и его длину до соответствующей строки E.
scrubclip(sys: Sys, rows: list of string): (list of string, list of string, int)
{
    reversed: list of string;
    extent := 1;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'E') {
            return (rows, scrubrows(reversed), extent);
        }
        if (row[0] == 'K' || row[0] == 'M' || row[0] == 'N' || row[0] == 'S') {
            (unused, fields) := sys->tokenize(row[2:], "|");
            frame := int hd fields;
            if (row[0] == 'M') {
                frame = int hd tl fields;
            }
            if (frame > extent) {
                extent = frame;
            }
        }
        reversed = row :: reversed;
    }
    return (nil, nil, 0);
}


# EN: Map a symbol's registration rectangle onto the retained placement quad.
# RU: Отобразить прямоугольник привязки символа на сохранённую рамку экземпляра.
scrubmatrix(asset: ref ScrubAsset, quad: array of Node): SvgMatrix
{
    a := real (quad[1].x - quad[0].x) / real asset.width;
    b := real (quad[1].y - quad[0].y) / real asset.width;
    c := real (quad[3].x - quad[0].x) / real asset.height;
    d := real (quad[3].y - quad[0].y) / real asset.height;
    return SvgMatrix(a, b, c, d, real quad[0].x - a*real asset.left - c*real asset.top,
        real quad[0].y - b*real asset.left - d*real asset.top);
}


# EN: Resolve one placement with its registered matrix and independent clip age.
# RU: Разрешить размещение с матрицей привязки и собственным временем клипа.
scrubplacement(sys: Sys, fields, match: list of string, assets: array of ref ScrubAsset, age: int,
    parent: SvgMatrix, depth, flags: int, phase: real): (int, array of ref Shape)
{
    name := hd fields;
    slot := int hd tl fields;
    body := tl tl fields;
    if (slot == 0) {
        art := scrubshape(sys, name, body);
        if (art == nil) {
            return (0, nil);
        }
        if (match != nil && (flags & 4) != 0) {
            other := scrubshape(sys, name, tl tl match);
            if (other != nil) {
                art = tweenshape(art, other, phase);
            }
        }
        if (depth > 0) {
            art = scrubtransform(art, parent, "");
        }
        return (1, array[] of {art});
    }
    asset := assets[slot-1];
    if (asset == nil) {
        return (0, nil);
    }
    reader := ref Reader("", 0, 0);
    geometry := hd tl tl tl tl body;
    quad := pathdata(geometry, reader);
    if (reader.bad || !scenequad(quad)) {
        return (0, nil);
    }
    if (match != nil && (flags & 1) != 0) {
        other := pathdata(hd tl tl tl tl tl tl match, reader);
        if (!reader.bad && scenequad(other)) {
            quad = tweenplacement(quad, other, phase);
        }
    }
    matrix := svgcompose(parent, scrubmatrix(asset, quad));
    if (asset.art != nil) {
        if (depth > 0 || name == "~") {
            name = "";
        }
        return (1, array[] of {scrubtransform(asset.art, matrix, name)});
    }
    (extent, nil, paths) := scrubtimeline(sys, asset.rows, assets, 1 + age % asset.extent, age, matrix, depth+1);
    return (extent > 0, paths);
}


# EN: Compose one point and clamp it to the native vector viewport coordinates.
# RU: Преобразовать точку и ограничить её координатами векторного просмотра.
scrubpoint(x, y: int, matrix: SvgMatrix): (int, int)
{
    px := matrix.a*real x + matrix.c*real y + matrix.x;
    py := matrix.b*real x + matrix.d*real y + matrix.y;
    if (px < -4000.0) {
        px = -4000.0;
    } else if (px > 5000.0) {
        px = 5000.0;
    }
    if (py < -2400.0) {
        py = -2400.0;
    } else if (py > 3000.0) {
        py = 3000.0;
    }
    return (int px, int py);
}


# EN: Create an immutable vector leaf after applying the full nested matrix once.
# RU: Создать неизменяемый контур, применив полную вложенную матрицу один раз.
scrubtransform(art: ref Shape, matrix: SvgMatrix, name: string): ref Shape
{
    nodes := array[len art.nodes] of Node;
    for (i := 0; i < len nodes; i++) {
        node := art.nodes[i];
        if (node.verb != Close) {
            (node.x, node.y) = scrubpoint(node.x, node.y, matrix);
        }
        if (node.verb == Quadratic || node.verb == Cubic) {
            (node.cx, node.cy) = scrubpoint(node.cx, node.cy, matrix);
        }
        if (node.verb == Cubic) {
            (node.c2x, node.c2y) = scrubpoint(node.c2x, node.c2y, matrix);
        }
        nodes[i] = node;
    }
    leaf := ref *art;
    leaf.nodes = nodes;
    leaf.objectid = name;
    return leaf;
}
