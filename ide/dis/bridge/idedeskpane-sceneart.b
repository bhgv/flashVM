# Copyright (c) 2026 bhgv
# EN: Commit AS-authored figures to one checked timeline exposure.
# RU: Применять построенные в AS фигуры к одной проверенной экспозиции таймлайна.


# EN: Distinguish tool and paint settings from commands that mutate the projected artwork.
# RU: Отличать настройки рисования от команд, меняющих состав изображения предпросмотра.
sceneartrequest(cursor: ref SceneCursor, request: Request): int
{
    event := request.event;
    if (!cursor.mixed || cursor.mode > 1 || cursor.layers == nil ||
        event == nil || event.kind != Uibridge->Request) {
        return 0;
    }
    if (request.operation == DrawStroke) {
        return event.first == StrokeFigure || event.first == StrokePath ||
            event.first == StrokePencil || event.first == StrokeSceneBrush;
    }
    return request.operation == VectorControl &&
        (event.code == 1 || event.code == 2 || event.code == 3 || event.code == 7 || event.code == 8 ||
        event.code == 15 || event.code == 16 || event.code == 17 || (event.code >= DrawFillColor &&
        event.code <= DrawBrushTip));
}


# EN: Apply a tool setting to the drawing owner without editing any of its projected shapes.
# RU: Применить настройки инструмента у владельца рисунка без изменения фигур предпросмотра.
sceneartstyle(vector: Idevector, doc: ref Idevector->Document, event: ref Uibridge->Message): int
{
    if (event.flags != doc.revision || len doc.points || event.text != "") {
        return Idecore->Conflict;
    }
    if (event.code == DrawBrushMode && (event.first < 0 || event.first > 2)) {
        return Idecore->Invalid;
    }
    if (event.code >= DrawFillColor) {
        selected := doc.edit;
        parts := doc.selection;
        doc.edit = nil;
        doc.selection = nil;
        status := vectorauthorpaint(vector, doc, event);
        doc.edit = selected;
        doc.selection = parts;
        return status;
    }
    if (event.first || event.second) {
        return Idecore->Invalid;
    }
    case event.code {
    1 =>
        vectorstyle(vector, doc, 'B');
    2 =>
        vectorstyle(vector, doc, 'R');
    3 =>
        vectorstyle(vector, doc, 'E');
    7 =>
        vectorstyle(vector, doc, 189);
    8 =>
        vectorstyle(vector, doc, 187);
    15 =>
        vectorstyle(vector, doc, 'F');
    16 =>
        vectorstyle(vector, doc, 'P');
    17 =>
        vector->finish(doc);
    }
    return Idecore->Ok;
}


# EN: Append a checked path without flattening placements or changing older key flags.
# A held frame writes its source key. Between tween endpoints, insert a sampled key.
# RU: Добавить проверенный контур, сохранив экземпляры и флаги старых ключей.
# Удерживаемый кадр меняет исходный ключ. Между ключами интерполяции создаётся выборка.
sceneartstroke(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, request: Request, codec: Uibridge, sys: Sys): (int, string)
{
    event := request.event;
    layers := cursor.layers;
    selected := layers.selected;
    wire := request.text;
    color := doc.color;
    path := "";
    frame := 0;
    brush := event.first == StrokeSceneBrush;
    if (event.flags != doc.revision || cursor.document != doc || cursor.tick != nil) {
        return (Idecore->Conflict, "");
    }
    if (brush) {
        (selected, frame, color, path) = scenebrushscope(codec, layers, wire);
    } else {
        name := layers.names[selected];
        start := 9 + len name;
        if (len wire <= start + 1 || wire[0] != '@' || wire[9:start] != name || wire[start] != ':') {
            return (Idecore->Conflict, "");
        }
        (validframe, displayed) := codec->parseword(array of byte wire[1:9], 0);
        if (!validframe || displayed != cursor.frame) {
            return (Idecore->Conflict, "");
        }
        frame = displayed;
        path = wire[start+1:];
    }
    if (selected < 0 || !(layers.mask & (1 << selected)) || frame < 1 || frame > cursor.extent) {
        return (Idecore->Conflict, "");
    }
    rows := doc.scene[layers.offset:];
    (first, body, tail, exact) := keyrange(rows, selected, frame);
    if (first < 0) {
        return (Idecore->Conflict, "");
    }
    draft := vector->create();
    draft.color = color;
    draft.strokeColor = doc.strokeColor;
    draft.fill = doc.fill;
    width := doc.width;
    if (event.first == StrokeFigure) {
        if (doc.tool != vector->Rectangle && doc.tool != vector->Ellipse) {
            return (Idecore->Conflict, "");
        }
        width = 1;
    } else if (event.first == StrokePencil) {
        if (doc.tool != vector->Pen) {
            return (Idecore->Conflict, "");
        }
        if (len path < 2 || (path[0] != 'l' && path[0] != 'd')) {
            return (Idecore->Invalid, "");
        }
        draft.fill = path[0] == 'd';
        if (draft.fill) {
            if (doc.strokeColor >= 0) {
                draft.color = doc.strokeColor;
            }
            width = 0;
        }
        path = path[1:];
    }
    status := vector->Ok;
    if (brush) {
        # EN/RU: Adopt a closed AS outline, without a second fit / принять готовый замкнутый контур AS.
        draft.tool = vector->Brush;
        status = vector->brushoutline(draft, path, 0, 1, 1);
    } else {
        status = vector->penpath(draft, path, width);
    }
    if (status != vector->Ok) {
        return (vectorstatus(status), "");
    }
    added := "";
    artrow := "";
    if (brush) {
        # EN/RU: Reuse checked key rows directly / использовать готовые проверенные строки ключа.
        art := vector->flatrows(draft);
        if (len art > 4) {
            artrow = added = art[4:];
        }
    } else {
        (valid, rowsadded) := vector->keyartcommit("", vector->svg(draft));
        if (valid) {
            added = rowsadded;
        }
    }
    if (added == "") {
        return (Idecore->Invalid, "");
    }
    at := keynumberend(rows, first + 2);
    flags := 0;
    if (at < len rows && rows[at] == '|') {
        flags = (rows[at+1] - '0') & 5;
    }
    if (!exact && flags != 0 && tail < len rows && rows[tail] == 'K') {
        added = "K|" + string frame + "|" + string flags + "\n" +
            vector->samplelibrarykey(rows, first, body, tail, frame) + added;
    }
    if (rows[tail-1] != '\n') {
        added = "\n" + added;
    }
    candidate := rows[:tail] + added + rows[tail:];
    if (brush && event.second > 0) {
        prefix := doc.scene[:layers.offset];
        row := len prefix + tail + len added - len artrow;
        (converted, slot, location) := vector->scenebrushclip(doc, prefix + candidate, row, draft.shapes[0]);
        if (!slot) {
            return (Idecore->Invalid, "");
        }
        # Convert replaces the path row, so use the established root-offset parser.
        # Преобразование меняет длину строки. Границу слоёв определяет штатный разбор.
        split := vector->rootlayerstart(converted);
        if (split < 0 || !applysceneprefix(cursor, vector, doc, converted[:split], converted[split:])) {
            return (Idecore->Invalid, "");
        }
        return (Idecore->Ok, objectdescriptor(cursor, vector, doc, sys, slot, 2, frame, location));
    }
    return (editscenerows(cursor, vector, doc, candidate), "");
}


# EN: Decode the captured scope as UTF-8 bytes from ASCII fragments.
# The scene revision fences the captured layer name and frame from structural edits.
# RU: Восстановить экспозицию UTF-8 из фрагментов ASCII.
# Ревизия защищает зафиксированные слой и кадр от структурных правок.
scenebrushscope(codec: Uibridge, layers: ref SceneLayerState, wire: string): (int, int, int, string)
{
    bytes := array of byte wire;
    (valid, size) := codec->parseword(bytes, 0);
    if (!valid || size < 11 || size > 4*Idevector->MaxObjectId+10 || len bytes <= 16 + 2*size) {
        return (-1, 0, 0, "");
    }
    scope := array[size] of byte;
    for (i := 0; i < size; i++) {
        value := inkhex(bytes, 8 + 2*i, 2);
        if (value < 0) {
            return (-1, 0, 0, "");
        }
        scope[i] = byte value;
    }
    (frameok, frame) := codec->parseword(scope, 1);
    (colorok, color) := codec->parseword(bytes, 8 + 2*size);
    if (!frameok || !colorok || color < 0 || color > 16rffffff || scope[0] != byte '@' || scope[size-1] != byte ':') {
        return (-1, 0, 0, "");
    }
    name := string scope[9:size-1];
    for (layer := 0; layer < len layers.names; layer++) {
        if (name == layers.names[layer]) {
            return (layer, frame, color, wire[16+2*size:]);
        }
    }
    return (-1, 0, 0, "");
}
