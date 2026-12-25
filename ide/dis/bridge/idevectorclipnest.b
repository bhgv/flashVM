# Copyright (c) 2026 bhgv
# EN: Wrap a held direct path on the root or a nested timeline and report its clip slot.
# RU: Обернуть удерживаемый контур на главной или вложенной шкале и вернуть слот клипа.

scenenestclip(doc: ref Document, frame, x, y, nested, open: int): (string, string, int)
{
    (project, rows, slot, nil) := openclipplacement(doc, frame, x, y, nested, open);
    return (project, rows, slot);
}


# EN: Return the authored placement chain with the checked definition or promotion.
# RU: Вернуть цепочку размещений вместе с проверенным определением или преобразованием.
openclipplacement(doc: ref Document, frame, x, y, nested, open: int): (string, string, int, string)
{
    sys := load Sys Sys->PATH;
    (hit, assets, rows) := scenehitat(sys, doc, frame, x, y);
    if (open) {
        (slot, location) := sceneclipselected(sys, doc, hit, assets, nested);
        if (slot != 0) {
            return ("", "", slot, location);
        }
    }
    parent := 0;
    chain := "";
    if (nested) {
        for (depth := 0; hit != nil && hit.slot != 0 && depth < SceneSlots; depth++) {
            (serial, nil, nil) := sceneclipscript(doc, hit.slot, 2);
            if (!serial || (hit.flags & 8) != 0) {
                return ("", "", 0, "");
            }
            parent = hit.slot;
            chain += placementcode(hit.layername, hit.key, hit.ordinal, hit.fields) + "\n";
            hit = childcliphit(sys, assets, hit, doc.scenePaths);
        }
    }
    if ((nested && parent == 0) || hit == nil || hit.slot != 0 || (hit.flags & 13) != 0) {
        return ("", "", 0, "");
    }
    (modified, slot, location) := promotecliprows(sys, rows, assets, hit, parent, chain);
    if (modified == "") {
        return ("", "", 0, "");
    }
    project := withclipmetadata(doc, modified);
    if (project == "") {
        return ("", "", 0, "");
    }
    return (project, modified, slot, location);
}


# EN: Wrap the supplied placement exactly, including callers that already own its path.
# RU: Обернуть точное размещение, в том числе когда вызывающий уже владеет его контуром.
promotecliprows(sys: Sys, rows: list of string, assets: array of ref ScrubAsset, hit: ref ClipHit,
    parent: int, chain: string): (string, int, string)
{
    free := 0;
    for (i := 0; i < len assets; i++) {
        if (assets[i] == nil) {
            free = i+1;
            break;
        }
    }
    if (free == 0) {
        return ("", 0, "");
    }

    # Shape tweens were refused above, so the picked contour is the held artwork.
    # Интерполяция формы отклонена выше, поэтому выбранный контур совпадает с удерживаемым.
    fields := hit.fields;
    art := hit.art;
    (left, top, right, bottom) := editbounds(art);
    if (left == right) {
        right++;
    }
    if (top == bottom) {
        bottom++;
    }
    local := scrubtransform(art, SvgMatrix(1.0, 0.0, 0.0, 1.0, real -left, real -top), "");
    quad := sys->sprint("M %d %d L %d %d L %d %d L %d %d Z",
        left, top, right, top, right, bottom, left, bottom);
    (id, name) := nestedclipname(sys, rows);
    if (id == 0) {
        return ("", 0, "");
    }
    rgb := hd tl tl fields;
    width := hd tl tl tl fields;
    fill := hd tl tl tl tl fields;
    appearance := hd tl tl tl tl tl fields;
    pivot := "";
    for (field := 0; field < len appearance; field++) {
        if (appearance[field] == ';') {
            pivot = appearance[field:];
            appearance = appearance[:field];
            break;
        }
    }
    geometry := svggeometry(local);
    style := rgb + "|" + width + "|" + fill + "|" + appearance + "|" + geometry[:len geometry-1];
    declaration := sys->sprint("G|%d|%s|1\nA|0|%s\nC|%d|%d|%s|%d|%d|~\n",
        free, name, style, free, id, name, right-left, bottom-top);
    body := sys->sprint("%d|0|0|1|~%s|%s", free, pivot, quad);
    modified := nestcliprows(sys, rows, parent, hit, declaration, body);
    if (modified == "") {
        return ("", 0, "");
    }
    (nil, placed) := sys->tokenize(hd hit.fields + "|" + body, "|");
    chain += placementcode(hit.layername, hit.key, hit.ordinal, placed) + "\n";
    return (modified, free, chain);
}

# EN: Promote the brush row just constructed by the pane. offset names its exact row in
# the candidate scene, and art supplies its validated nodes. No pointer hit is replayed.
# RU: Преобразовать строку кисти, только что созданную панелью. offset задаёт точную
# строку будущей сцены, art хранит проверенные узлы. Повторного попадания мышью нет.
scenebrushclip(doc: ref Document, candidate: string, offset: int, art: ref Shape): (string, int, string)
{
    sys := load Sys Sys->PATH;
    (nil, rows) := sys->tokenize(candidate, "\n");
    (valid, nil, assets) := scrubassets(sys, rows, scenepaths(doc));
    if (!valid) {
        return ("", 0, "");
    }
    hit := ref ClipHit;
    hit.layer = 0;
    at := 0;
    root := 1;
    for (rest := rows; rest != nil; rest = tl rest) {
        row := hd rest;
        if (row[0] == 'T') {
            root = 0;
        } else if (row[0] == 'E') {
            root = 1;
        } else if (root) {
            (nil, fields) := sys->tokenize(row[2:], "|");
            case row[0] {
            'L' =>
                hit.layer++;
                hit.layername = hd fields;
            'K' =>
                hit.key = int hd fields;
                hit.ordinal = 0;
            'P' =>
                if (at == offset && int hd tl fields == 0) {
                    hit.fields = fields;
                    hit.art = art;
                    return promotecliprows(sys, rows, assets, hit, 0, "");
                }
                hit.ordinal++;
            }
        }
        at += len row + 1;
    }
    return ("", 0, "");
}


# EN: Reserve identifiers across library definitions and exports before serializing.
# RU: Зарезервировать идентификаторы библиотеки и экспорта до записи.
nestedclipname(sys: Sys, rows: list of string): (int, string)
{
    used := array[SceneSlots*3] of string;
    numbers := array[SceneSlots] of int;
    count := 0;
    nserial := 0;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        case row[0] {
        'G' or 'V' or 'B' or 'T' =>
            (nil, fields) := sys->tokenize(row[2:], "|");
            used[count++] = hd tl fields;
            if (row[0] == 'T') {
                numbers[nserial++] = int hd tl tl fields;
                used[count++] = hd tl tl tl fields;
            }
        'C' =>
            (nil, fields) := sys->tokenize(row[2:], "|");
            numbers[nserial++] = int hd tl fields;
            used[count++] = hd tl tl fields;
        }
    }
    for (next := 1; next <= len used+1; next++) {
        name := "Clip_" + string next;
        reserved := 0;
        for (i := 0; i < count; i++) {
            reserved |= used[i] == name;
        }
        for (i = 0; i < nserial; i++) {
            reserved |= numbers[i] == next;
        }
        if (!reserved) {
            return (next, name);
        }
    }
    return (0, "");
}

# EN: Insert the child before its user and replace one exact source placement.
# RU: Вставить определение перед использованием и заменить одно точное размещение.
nestcliprows(sys: Sys, rows: list of string, parent: int, hit: ref ClipHit, declaration, body: string): string
{
    if (parent == 0) {
        return rootcliprows(sys, rows, hit, declaration, body);
    }
    result := "";
    enclosing := 0;
    layer := 0;
    key := 0;
    ordinal := 0;
    replaced := 0;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if ((row[0] == 'T' || row[0] == 'G') && !replaced) {
            (unused, fields) := sys->tokenize(row[2:], "|");
            if (int hd fields == parent) {
                enclosing = row[0];
                result += declaration;
            }
        } else if (enclosing == 'G' && row[0] == 'A') {
            if (ordinal++ == hit.ordinal) {
                fields := sceneitems(sys, row, "|", 8);
                row = "A|" + body;
                if (fields != nil) {
                    row += "|" + fields[7];
                }
                enclosing = 0;
                replaced = 1;
            }
        } else if (enclosing == 'T') {
            case row[0] {
            'L' =>
                layer++;
            'K' =>
                (unused, fields) := sys->tokenize(row[2:], "|");
                key = int hd fields;
                ordinal = 0;
            'P' =>
                if (layer == hit.layer && key == hit.key && ordinal++ == hit.ordinal) {
                    row = replaceclipplacement(sys, hit, body);
                    enclosing = 0;
                    replaced = 1;
                }
            'E' =>
                enclosing = 0;
            }
        }
        result += row + "\n";
    }
    if (!replaced) {
        return "";
    }
    return result;
}


# EN: Convert one held placement on the main timeline and preserve the other exposures.
# RU: Преобразовать один удерживаемый экземпляр главной шкалы и сохранить остальные кадры.
rootcliprows(sys: Sys, rows: list of string, hit: ref ClipHit, declaration, body: string): string
{
    result := "";
    asset := 0;
    layer := 0;
    key := 0;
    ordinal := 0;
    replaced := 0;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'T') {
            asset = 1;
        } else if (row[0] == 'E') {
            asset = 0;
        } else if (!asset && !replaced) {
            case row[0] {
            'L' =>
                if (layer == 0) {
                    result += declaration;
                }
                layer++;
            'K' =>
                (unused, fields) := sys->tokenize(row[2:], "|");
                key = int hd fields;
                ordinal = 0;
            'P' =>
                if (layer == hit.layer && key == hit.key && ordinal++ == hit.ordinal) {
                    row = replaceclipplacement(sys, hit, body);
                    replaced = 1;
                }
            }
        }
        result += row + "\n";
    }
    if (!replaced) {
        return "";
    }
    return result;
}


# EN: Preserve the placement identity and optional trailing metadata.
# RU: Сохранить идентичность размещения и необязательные поля в конце.
replaceclipplacement(sys: Sys, hit: ref ClipHit, body: string): string
{
    fields := hit.fields;
    row := "P|" + hd fields + "|" + body;
    for (i := 0; i < 7; i++) {
        fields = tl fields;
    }
    for (; fields != nil; fields = tl fields) {
        row += "|" + hd fields;
    }
    return row;
}
