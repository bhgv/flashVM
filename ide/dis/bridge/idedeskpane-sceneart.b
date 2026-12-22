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
        return event.first == StrokeFigure || event.first == StrokePath || event.first == StrokePencil;
    }
    return request.operation == VectorControl &&
        (event.code == 2 || event.code == 3 || event.code == 7 || event.code == 8 ||
        event.code == 15 || event.code == 16 || event.code == 17 || (event.code >= DrawFillColor &&
        event.code <= DrawDefaultColors && event.code != DrawBrushMode));
}


# EN: Apply a tool setting to the drawing owner without editing any of its projected shapes.
# RU: Применить настройки инструмента у владельца рисунка без изменения фигур предпросмотра.
sceneartstyle(vector: Idevector, doc: ref Idevector->Document, event: ref Uibridge->Message): int
{
    if (event.flags != doc.revision || len doc.points || event.text != "") {
        return Idecore->Conflict;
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
sceneartstroke(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, request: Request, codec: Uibridge): int
{
    event := request.event;
    layers := cursor.layers;
    selected := layers.selected;
    name := layers.names[selected];
    wire := request.text;
    start := 9 + len name;
    if (event.flags != doc.revision || cursor.document != doc || cursor.tick != nil ||
        !(layers.mask & (1 << selected)) || len wire <= start + 1 ||
        wire[0] != '@' || wire[9:start] != name || wire[start] != ':') {
        return Idecore->Conflict;
    }
    (validframe, frame) := codec->parseword(array of byte wire[1:9], 0);
    if (!validframe || frame != cursor.frame) {
        return Idecore->Conflict;
    }
    rows := doc.scene[layers.offset:];
    (first, body, tail, exact) := keyrange(rows, selected, frame);
    if (first < 0) {
        return Idecore->Conflict;
    }
    draft := vector->create();
    draft.color = doc.color;
    draft.strokeColor = doc.strokeColor;
    draft.fill = doc.fill;
    width := doc.width;
    path := wire[start+1:];
    if (event.first == StrokeFigure) {
        if (doc.tool != vector->Rectangle && doc.tool != vector->Ellipse) {
            return Idecore->Conflict;
        }
        width = 1;
    } else if (event.first == StrokePencil) {
        if (doc.tool != vector->Pen) {
            return Idecore->Conflict;
        }
        if (len path < 2 || (path[0] != 'l' && path[0] != 'd')) {
            return Idecore->Invalid;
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
    status := vector->penpath(draft, path, width);
    if (status != vector->Ok) {
        return vectorstatus(status);
    }
    (valid, added) := vector->keyartcommit("", vector->svg(draft));
    if (!valid || added == "") {
        return Idecore->Invalid;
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
    return editscenerows(cursor, vector, doc, rows[:tail] + added + rows[tail:]);
}
