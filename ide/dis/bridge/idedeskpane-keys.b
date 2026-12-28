# Copyright (c) 2026 bhgv
# EN: Edit held, blank and explicit keys in the checked timeline.
# RU: Редактировать удерживаемые, пустые и явные ключи проверенного таймлайна.


# EN: Find the held key's row and body limits in one selected layer.
# Return an absent range for a locked or missing layer.
# RU: Найти границы строки удерживаемого ключа и его тела в выбранном слое.
# Для заблокированного или отсутствующего слоя вернуть пустой диапазон.
keyrange(rows: string, selected, frame: int): (int, int, int, int)
{
    layer := -1;
    first := -1;
    body := -1;
    exact := 0;
    for (at := 0; at < len rows;) {
        end := at;
        while (end < len rows && rows[end] != '\n') {
            end++;
        }
        next := end;
        if (end < len rows) {
            next++;
        }
        if (end > at && rows[at] == 'L') {
            if (++layer > selected) {
                return (first, body, at, exact);
            }
            if (layer == selected) {
                i := at + 2;
                while (rows[i] != '|') {
                    i++;
                }
                if (end > i + 3 && rows[i+3] == '1') {
                    return (-1, -1, -1, 0);
                }
            }
        } else if (end > at && rows[at] == 'K' && layer == selected) {
            number := int rows[at+2:keynumberend(rows, at+2)];
            if (number > frame) {
                return (first, body, at, exact);
            }
            first = at;
            body = next;
            exact = number == frame;
        }
        at = next;
    }
    return (first, body, len rows, exact);
}


# EN: Find the end of the validated frame number, before optional flags or LF.
# RU: Найти конец проверенного номера кадра перед флагами или LF.
keynumberend(rows: string, start: int): int
{
    while (start < len rows && rows[start] >= '0' && rows[start] <= '9') {
        start++;
    }
    return start;
}


# EN: Apply a flag as one scene edit. Enabling either tween requires another key.
# RU: Сменить флаг одной правкой. Для включения интерполяции нужен следующий ключ.
togglekeyflag(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, bit: int): int
{
    layers := cursor.layers;
    if (layers == nil || cursor.mode > 1) {
        return Idecore->Conflict;
    }
    rows := doc.scene[layers.offset:];
    (first, body, tail, exact) := keyrange(rows, layers.selected, cursor.frame);
    if (first < 0 || !exact) {
        return Idecore->Conflict;
    }
    at := keynumberend(rows, first+2);
    flags := 0;
    if (at < len rows && rows[at] == '|') {
        flags = rows[at+1] - '0';
    }
    if (bit != 2 && !(flags & bit) && (tail == len rows || rows[tail] != 'K')) {
        return Idecore->Conflict;
    }
    flags ^= bit;
    row := rows[:at];
    if (flags != 0) {
        row += "|" + string flags;
    }
    return editscenerows(cursor, vector, doc, row + "\n" + rows[body:]);
}


# EN: Publish which operations the selected frame can perform.
# RU: Опубликовать доступные операции выбранного кадра.
keymarker(cursor: ref SceneCursor): string
{
    (first, nil, nil, exact) := keyrange(cursor.document.scene[cursor.layers.offset:], cursor.layers.selected, cursor.frame);
    if (first < 0) {
        return "l";
    }
    if (!exact) {
        return "h";
    }
    if (cursor.frame == 1) {
        return "f";
    }
    return "k";
}


# EN: Insert a held copy or blank key, or remove an explicit key after frame one.
# RU: Вставить копию удерживаемого или пустой ключ либо удалить явный ключ после первого.
editkey(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, operation: int): int
{
    if (cursor.layers == nil) {
        return Idecore->Conflict;
    }
    rows := doc.scene[cursor.layers.offset:];
    (first, body, tail, exact) := keyrange(rows, cursor.layers.selected, cursor.frame);
    if (first < 0 || (operation == SceneKeyHold && exact) ||
        (operation == SceneKeyRemove && (!exact || cursor.frame == 1))) {
        return Idecore->Conflict;
    }
    if (operation == SceneKeyRemove) {
        return editscenerows(cursor, vector, doc, rows[:first] + rows[tail:]);
    }
    if (operation == SceneKeyBlank && exact) {
        return editscenerows(cursor, vector, doc, rows[:body] + rows[tail:]);
    }
    inserted := "K|" + string cursor.frame + "\n";
    if (rows[tail-1] != '\n') {
        inserted = "\n" + inserted;
    }
    if (operation == SceneKeyHold) {
        inserted += rows[body:tail];
    }
    return editscenerows(cursor, vector, doc, rows[:tail] + inserted + rows[tail:]);
}



# EN: Copy explicit keys for local paging, distinguishing confirmed Stop flags for AS3.
# RU: Передать ключи для местного перелистывания и отметить подтверждённые флаги остановки для AS3.
keypage(cursor: ref SceneCursor): string
{
    indextracks(cursor);
    limit := ((cursor.extent + 11) / 12) * 12;
    return cursor.layers.tracks[cursor.layers.selected][:limit];
}


# EN: Index all explicit keys once per authored timeline. A playhead move reuses this index.
# RU: Индексировать ключи всех дорожек при правке таймлайна. При смене кадра брать готовый индекс.
indextracks(cursor: ref SceneCursor)
{
    layers := cursor.layers;
    source := cursor.document.scene;
    if (layers.tracksource == source && layers.tracks != nil) {
        return;
    }
    page := "............";
    while (len page < Idevector->MaxSceneFrames) {
        page += "............";
    }
    sys := load Sys Sys->PATH;
    (nil, lines) := sys->tokenize(source[layers.offset:], "\n");
    tracks := array[len layers.names] of string;
    declarations := array[len tracks] of string;
    masks := array[len tracks] of string;
    layer := -1;
    for (; lines != nil; lines = tl lines) {
        row := hd lines;
        if (row[0] == 'L') {
            layer++;
            (count, fields) := sys->tokenize(row, "|");
            declarations[layer] = row;
            if (count == 5) {
                masks[layer] = hd tl tl tl tl fields;
                declarations[layer] = row[:len row - len masks[layer] - 1];
            } else if (count == 3) {
                declarations[layer] += "|0";
            }
            tracks[layer] = page;
        } else if (row[0] == 'K' && layer >= 0) {
            end := keynumberend(row, 2);
            cell := int row[2:end] - 1;
            if (cell >= 0 && cell < len page) {
                track := tracks[layer];
                track[cell] = 'k';
                if (cursor.mixed && end < len row && ((row[end+1] - '0') & 2)) {
                    track[cell] = 's';
                }
                tracks[layer] = track;
            }
        }
    }
    catalog := "";
    for (layer = 0; layer < len tracks; layer++) {
        catalog += declarations[layer] + "|" + tracks[layer];
        if (masks[layer] != "") {
            for (masklayer := 0; masklayer < len layers.names; masklayer++) {
                if (layers.names[masklayer] == masks[layer]) {
                    catalog += "|" + string (masklayer+1);
                    break;
                }
            }
        }
        catalog += "\n";
    }
    layers.tracksource = source;
    layers.tracks = tracks;
    layers.catalog = catalog;
}


# EN: Move or duplicate the selected key by one frame, preserving labels and other tracks.
# RU: Сдвинуть или скопировать выбранный ключ на кадр, сохраняя метки и другие дорожки.
retimekey(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, operation: int): int
{
    target := cursor.frame - 1;
    if (operation == SceneKeyLater || operation == SceneKeyCopyLater) {
        target = cursor.frame + 1;
    }
    return movescenekey(cursor, vector, doc, cursor.frame, target, operation >= SceneKeyCopyEarlier);
}


# EN: Move or copy the exact key from source to a free target on the selected track.
# A mixed-scene move commits frame scripts and checked source bindings with the key.
# RU: Перенести или скопировать точный ключ с source на свободный кадр target.
# При переносе смешанная сцена записывает вместе с ключом код кадра и привязки.
movescenekey(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, source, target, duplicate: int): int
{
    if (cursor.layers == nil || source < 1 || (source == 1 && !duplicate) || source > cursor.extent ||
        target <= 1 || target > cursor.extent || source == target) {
        return Idecore->Conflict;
    }
    rows := doc.scene[cursor.layers.offset:];
    selected := cursor.layers.selected;
    (first, body, tail, exact) := keyrange(rows, selected, source);
    (nil, nil, dest, occupied) := keyrange(rows, selected, target);
    if (first < 0 || !exact || occupied) {
        return Idecore->Conflict;
    }
    flag := keynumberend(rows, first+2);
    created := "K|" + string target + rows[flag:body] + rows[body:tail];
    if (created[len created-1] != '\n') {
        created += "\n";
    }
    if (!duplicate) {
        rows = rows[:first] + rows[tail:];
        if (dest > first) {
            dest -= tail - first;
        }
    }
    separator := "";
    if (rows[dest-1] != '\n') {
        separator = "\n";
    }
    rows = rows[:dest] + separator + created + rows[dest:];
    status := Idecore->Ok;
    if (!duplicate && cursor.mixed && cursor.mode <= 1) {
        (mask, prefix) := vector->movekeysource(doc.scene[:cursor.layers.offset], source, target);
        if (mask < 0 || cursor.nextsource == Sys->Maxint) {
            return Idecore->Conflict;
        }
        layer := cursor.layers.names[selected];
        if (!applysceneprefix(cursor, vector, doc, prefix, rows)) {
            return Idecore->Invalid;
        }
        cursor.nextsource++;
        movesourcekey(cursor, "|" + layer, source, target);
        for (profile := 1; profile <= 3; profile++) {
            if (mask & (1 << (profile-1))) {
                movesourcekey(cursor, string profile, source, target);
            }
        }
    } else {
        status = editscenerows(cursor, vector, doc, rows);
    }
    if (status == Idecore->Ok) {
        showexposure(cursor, vector, doc, target);
    }
    return status;
}
