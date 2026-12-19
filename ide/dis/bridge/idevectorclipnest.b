# Copyright (c) 2026 bhgv
# EN: Wrap a held direct path inside a placed clip without changing its registration.
# RU: Обернуть удерживаемый контур внутри размещённого клипа с сохранением привязки.

scenenestclip(doc: ref Document, frame, x, y: int): (string, string)
{
    sys := load Sys Sys->PATH;
    (parent, assets) := scenehitat(sys, doc, frame, x, y);
    hit := childcliphit(sys, assets, parent);
    for (depth := 1; hit != nil && hit.slot != 0 && depth < SceneSlots; depth++) {
        parent = hit;
        hit = childcliphit(sys, assets, parent);
    }
    if (hit == nil || hit.slot != 0 || (hit.flags & 13) != 0) {
        return ("", "");
    }
    (serial, nil, nil) := sceneclipscript(doc, parent.slot, 2);
    if (serial == 0) {
        return ("", "");
    }
    free := 0;
    for (i := 0; i < len assets; i++) {
        if (assets[i] == nil) {
            free = i+1;
            break;
        }
    }
    if (free == 0) {
        return ("", "");
    }

    (unused, fields) := sys->tokenize(hit.placement, "|");
    art := scrubshape(sys, hd fields, tl tl fields);
    if (art == nil) {
        return ("", "");
    }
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
    (nil, rows) := sys->tokenize(doc.scene, "\n");
    (id, name) := nestedclipname(sys, rows);
    if (id == 0) {
        return ("", "");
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
    modified := nestcliprows(sys, rows, parent.slot, hit, declaration, body);
    if (modified == "") {
        return ("", "");
    }
    return (withclipmetadata(doc, modified), modified);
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
        (unused, fields) := sys->tokenize(row[2:], "|");
        case row[0] {
        'G' or 'V' or 'B' or 'T' =>
            used[count++] = hd tl fields;
            if (row[0] == 'T') {
                numbers[nserial++] = int hd tl tl fields;
                used[count++] = hd tl tl tl fields;
            }
        'C' =>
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
                    (unused, fields) := sys->tokenize(hit.placement, "|");
                    row = "P|" + hd fields + "|" + body;
                    for (i := 0; i < 7; i++) {
                        fields = tl fields;
                    }
                    for (; fields != nil; fields = tl fields) {
                        row += "|" + hd fields;
                    }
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
