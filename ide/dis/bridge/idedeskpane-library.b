# Copyright (c) 2026 bhgv
# EN: Guard each detached library draft at the revision of its parent owner.
# RU: Проверять каждый отдельный черновик библиотеки по ревизии его владельца.

librarycontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    request: Request, sys: Sys): (int, string)
{
    event := request.event;
    if (event.kind != Uibridge->Request || cursor.document != doc ||
        event.flags != doc.revision || doc.revision == Sys->Maxint) {
        return (Idecore->Conflict, "");
    }
    if (event.code == PlaceLibraryAsset) {
        return (placelibraryasset(cursor, vector, doc, event, sys), "");
    }
    if (event.code == ReadLibraryClip && cursor.mode == 0) {
        (name, source, mode) := vector->librarydraft(doc, event.first);
        if (source != "") {
            return (Idecore->Ok, string mode + "|" + name + "\n" + source);
        }
        return (Idecore->Invalid, "");
    }
    if (event.code == ReadStaticArtwork && cursor.mode == 0) {
        (name, source) := vector->staticartdraft(doc, event.first);
        if (source != "") {
            return (Idecore->Ok, "4|" + name + "\n" + source);
        }
        return (Idecore->Invalid, "");
    }
    if ((event.code == ApplyLibraryClip || event.code == ApplyStaticArtwork) && cursor.mode == 0) {
        project, rows: string;
        if (event.code == ApplyLibraryClip) {
            (project, rows) = vector->librarycommit(doc, event.first, request.text);
        } else {
            (project, rows) = vector->staticartcommit(doc, event.first, request.text);
        }
        if (project == "") {
            return (Idecore->Invalid, "");
        }
        if (project != doc.project) {
            stopscene(cursor);
            recordobject(cursor, doc);
            doc.scene = rows;
            doc.project = project;
            doc.revision++;
            refreshobjectscene(cursor, vector, doc, doc.shapes);
        }
        return (Idecore->Ok, "");
    }
    layers := cursor.layers;
    if ((cursor.mode != 0 && cursor.mode != 1) || layers == nil) {
        return (Idecore->Conflict, "");
    }
    frame := event.first;
    layer := event.second;
    if (event.code == ReadKeyArt) {
        layer = layers.selected;
        if (frame != cursor.frame || event.text != layers.names[layer]) {
            return (Idecore->Conflict, "");
        }
    }
    if (layer < 0 || layer >= len layers.names || frame < 1 || frame > cursor.extent) {
        return (Idecore->Invalid, "");
    }
    rows := doc.scene[layers.offset:];
    (first, body, tail, exact) := keyrange(rows, layer, frame);
    if (first < 0 || !exact) {
        return (Idecore->Invalid, "");
    }
    if (event.code == ReadKeyArt) {
        source := vector->keyartdraft(rows[body:tail]);
        if (source != "") {
            stopscene(cursor);
            return (Idecore->Ok, sys->sprint("%d|%s\n", layer, layers.names[layer]) + source);
        }
    } else if (event.code == ApplyKeyArt) {
        (valid, revised) := vector->keyartcommit(rows[body:tail], request.text);
        if (valid) {
            return (editscenerows(cursor, vector, doc, rows[:body] + revised + rows[tail:]), "");
        }
    }
    return (Idecore->Invalid, "");
}

# EN: Build the AS2 default bitmap or registered clip placement from the indexed row.
# RU: Построить штатное размещение растра или клипа AS2 по строке определения.
assetplacement(rows: string, slot: int, sys: Sys): string
{
    for (at := 0; at < len rows; at = libraryrowend(rows, at)) {
        code := rows[at];
        if (code != 'B' && code != 'C' && code != 'T') {
            continue;
        }
        words := array[7] of string;
        end := at;
        for (i := 0; i < 6; i++) {
            start := end;
            while (rows[end] != '|') {
                end++;
            }
            words[i] = rows[start:end++];
        }
        if (int words[1] != slot) {
            continue;
        }
        x := 24;
        w := int words[4];
        h := int words[5];
        if (code == 'T') {
            w = h;
            h = int rows[end:libraryrowend(rows, at)];
        } else if (code == 'B') {
            x = 70;
            scale := 1.0;
            if (w > 420) {
                scale = 420.0 / real w;
            }
            if (real h * scale > 300.0) {
                scale = 300.0 / real h;
            }
            w = int (real w * scale);
            h = int (real h * scale);
            if (w < 1) {
                w = 1;
            }
            if (h < 1) {
                h = 1;
            }
        }
        return sys->sprint("P|~|%d|0|0|1|~|M %d %d L %d %d L %d %d L %d %d Z \n",
            slot, x, x, x+w, x, x+w, x+h, x, x+h);
    }
    return "";
}

# EN: Step over one validated source row without copying a bitmap payload.
# RU: Перейти через проверенную строку без копирования данных растра.
libraryrowend(rows: string, at: int): int
{
    while (at < len rows && rows[at++] != '\n') {
    }
    return at;
}

# EN: Place a definition on the exact active exposure. Copy its held key if needed.
# RU: Разместить определение в показанной экспозиции, при необходимости скопировав ключ.
placelibraryasset(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message, sys: Sys): int
{
    layers := cursor.layers;
    if (!cursor.mixed || cursor.mode > 1 || layers == nil || event.id ||
        event.first < 1 || event.first > Idevector->SceneSlots || event.second != cursor.frame ||
        cursor.tick != nil || event.text != layers.names[layers.selected] || !(layers.mask & (1 << layers.selected))) {
        return Idecore->Conflict;
    }
    rows := doc.scene[layers.offset:];
    (first, body, tail, exact) := keyrange(rows, layers.selected, cursor.frame);
    if (first < 0) {
        return Idecore->Conflict;
    }
    placement := assetplacement(doc.scene[:layers.offset], event.first, sys);
    if (placement == "") {
        return Idecore->Invalid;
    }
    head := rows[:tail];
    if (head[len head-1] != '\n') {
        head += "\n";
    }
    if (!exact) {
        head += "K|" + string cursor.frame + "\n" + head[body:];
    }
    return editscenerows(cursor, vector, doc, head + placement + rows[tail:]);
}


# EN: Frame metadata and the catalog precede selected paint in the paired record.
# RU: Метаданные кадра и каталог предшествуют стилю выделения в парной записи.
vectorpresentation(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    codec: Uibridge, paint: string): string
{
    selected := vector->selectedpaint(doc);
    if (selected != nil) {
        paint = selectedopacity(codec, selected) + paint;
    }
    prefix := "";
    if ((!cursor.mode || (cursor.mixed && cursor.mode == 1)) && doc.scene != "") {
        catalog := "";
        if (!cursor.mode || cursor.mixed && cursor.mode == 1) {
            catalog = vector->scenelibrary(doc);
        }
        layers := cursor.layers;
        if (layers != nil && len layers.names > 1) {
            starts := layerstarts(doc.scene[layers.offset:], len layers.names);
            for (i := 0; i < len layers.names; i++) {
                at := layers.offset + starts[i];
                end := at + 4 + len layers.names[i];
                if (doc.scene[end] == '|') {
                    end += 2;
                }
                catalog += doc.scene[at:end] + "\n";
            }
        }
        prefix = "b" + codec->hexword(len catalog) + catalog;
    }
    return prefix + scenedeclaration(codec, cursor) + paint;
}
