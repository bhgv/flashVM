# Copyright (c) 2026 bhgv
# EN: Guard each detached library draft at the revision of its parent owner.
# RU: Проверять каждый отдельный черновик библиотеки по ревизии его владельца.


# EN: Capture the picked placement and its exterior at the confirmed exposure.
# RU: Зафиксировать выбранный экземпляр и его окружение на подтверждённой экспозиции.
readplacedclip(request: Request, cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    mode: int, codec: Uibridge, sys: Sys): Reply
{
    event := request.event;
    reply: Reply;
    reply.id = request.id;
    reply.kind = Vector;
    reply.revision = doc.revision;
    reply.saved = doc.saved;
    reply.status = Idecore->Conflict;
    if (mode <= 1 && event.kind == Uibridge->Request && cursor.document == doc &&
        event.flags == doc.revision && event.id == cursor.frame && event.text == "") {
        (slot, frame, age, affine, paths) := vector->scopeprojection(doc, cursor.frame, cursor.frame-1+cursor.clock,
            event.first, event.second, request.text == "paired-as3");
        reply.rangefirst = slot;
        reply.rangelast = frame;
        reply.first = age;
        if (len affine == 6) {
            reply.transfer = sys->sprint("%.12g %.12g %.12g %.12g %.12g %.12g",
                affine[0], affine[1], affine[2], affine[3], affine[4], affine[5]);
            if (len paths != 0) {
                reply.parts = styledexposure(vector, codec, paths);
            }
        }
        reply.status = Idecore->Ok;
    }
    return reply;
}


librarycontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    request: Request, sys: Sys): (int, string)
{
    event := request.event;
    if (event.kind != Uibridge->Request || cursor.document != doc ||
        event.flags != doc.revision || doc.revision == Sys->Maxint) {
        return (Idecore->Conflict, "");
    }
    if (event.code == ApplyLibraryUpdate) {
        return libraryupdatecontrol(cursor, vector, doc, event, sys);
    }
    if (event.code == ReadLibraryRemoval || event.code == ApplyLibraryRemoval) {
        return libraryremovalcontrol(cursor, vector, doc, event);
    }
    if (event.code == ReadImageImport || event.code == ApplyImageImport) {
        return libraryimagecontrol(cursor, vector, doc, request, sys);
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

# EN: Read a field from a validated row. End stops at the delimiter or LF.
# RU: Прочитать поле проверенной строки до разделителя или перевода строки.
libraryfield(rows: string, first: int): (string, int)
{
    end := first;
    while (end < len rows && rows[end] != '|' && rows[end] != '\n') {
        end++;
    }
    return (rows[first:end], end + 1);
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
    revised := placedkey(cursor.frame, rows, placement, body, tail, exact);
    return editscenerows(cursor, vector, doc, revised);
}

# EN: Append to the exact key, or retain its held artwork in a new exposure.
# RU: Добавить к точному ключу или перенести его рисунок в новую экспозицию.
placedkey(frame: int, rows, placement: string, body, tail, exact: int): string
{
    head := rows[:tail];
    if (head[len head-1] != '\n') {
        head += "\n";
    }
    if (!exact) {
        head += "K|" + string frame + "\n" + head[body:];
    }
    return head + placement + rows[tail:];
}

# EN: Use a free slot and an unused label from the root asset table.
# RU: Выбрать свободный слот и уникальное имя в корневой таблице ресурсов.
imageslot(sys: Sys, prefix: string): (int, string)
{
    used := array[Idevector->SceneSlots+1] of {* => 0};
    names: list of string;
    for (at := 0; at < len prefix; at = libraryrowend(prefix, at)) {
        code := prefix[at];
        if (code != 'B' && code != 'V' && code != 'G' && code != 'T') {
            continue;
        }
        start := at + 2;
        end := start;
        while (prefix[end] != '|') {
            end++;
        }
        used[int prefix[start:end]] = 1;
        start = ++end;
        while (prefix[end] != '|') {
            end++;
        }
        names = prefix[start:end] :: names;
    }
    slot := 1;
    while (slot < len used && used[slot]) {
        slot++;
    }
    if (slot == len used) {
        return (0, "");
    }
    for (suffix := slot;; suffix++) {
        name := sys->sprint("Bitmap_%d", suffix);
        pending := names;
        while (pending != nil && hd pending != name) {
            pending = tl pending;
        }
        if (pending == nil) {
            return (slot, name);
        }
    }
}

# EN: Check the target twice and commit the decoded bitmap plus its instance in one edit.
# RU: Дважды сверить адрес и одной правкой записать проверенный растр с экземпляром.
libraryimagecontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    request: Request, sys: Sys): (int, string)
{
    event := request.event;
    layers := cursor.layers;
    if (!cursor.mixed || cursor.mode != 0 || layers == nil || cursor.tick != nil ||
        event.id || event.first || !(layers.mask & (1 << layers.selected))) {
        return (Idecore->Conflict, "");
    }
    rows := doc.scene[layers.offset:];
    (first, body, tail, exact) := keyrange(rows, layers.selected, cursor.frame);
    if (first < 0) {
        return (Idecore->Conflict, "");
    }
    name := layers.names[layers.selected];
    prefix := doc.scene[:layers.offset];
    (slot, label) := imageslot(sys, prefix);
    if (!slot) {
        return (Idecore->TooLarge, "");
    }
    if (event.code == ReadImageImport) {
        return (Idecore->Ok, string cursor.frame + "|" + name);
    }
    if (event.second != cursor.frame || event.text != name || request.text == "") {
        return (Idecore->Conflict, "");
    }
    (n, fields) := sys->tokenize(request.text, "|");
    if (n != 4 || hd fields != "png" && hd fields != "jpeg" && hd fields != "gif") {
        return (Idecore->Invalid, "");
    }
    w := hd tl fields;
    h := hd tl tl fields;
    data := hd tl tl tl fields;
    if (len w > 4 || len h > 4 || int w < 1 || int w > 2880 || int h < 1 || int h > 2880 ||
        string int w != w || string int h != h || int w > 1048576 / int h ||
        len data > 262144 || request.text != hd fields + "|" + w + "|" + h + "|" + data) {
        return (Idecore->Invalid, "");
    }
    prefix += "B|" + string slot + "|" + label + "|" + request.text + "\n";
    placement := assetplacement(prefix, slot, sys);
    if (placement == "" || !applysceneprefix(cursor, vector, doc, prefix,
        placedkey(cursor.frame, rows, placement, body, tail, exact))) {
        return (Idecore->Invalid, "");
    }
    return (Idecore->Ok, label);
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
        if (layers != nil && cursor.mixed) {
            indextracks(cursor);
            catalog += layers.catalog;
        } else if (layers != nil && len layers.names > 1) {
            sys := load Sys Sys->PATH;
            (nil, rows) := sys->tokenize(doc.scene[layers.offset:], "\n");
            for (; rows != nil; rows = tl rows) {
                row := hd rows;
                if (row[0] == 'L') {
                    catalog += row + "\n";
                }
            }
        }
        tag := "b";
        if (cursor.mixed) {
            tag = "q";
        }
        prefix = tag + codec->hexword(len catalog) + catalog;
    }
    return prefix + scenedeclaration(codec, cursor) + paint;
}
