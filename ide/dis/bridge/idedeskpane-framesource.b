# Copyright (c) 2026 bhgv
# EN: Bind a dialect editor to one script on a root or clip timeline.
# RU: Привязать редактор диалекта к скрипту одного кадра сцены или клипа.


# EN: Read the visible frame at a checked revision. A tab submits its token
# and a file import submits a frame number. Both check epoch and previous bytes.
# Return status, draft descriptor or path, and the bound frame. Only the pane
# owner writes the validated project and records a single history entry.
# RU: Читать видимый кадр проверенной ревизии. Вкладка передаёт привязку,
# импорт файла — номер кадра. Обе записи сверяют поколение и прежние байты.
# Вернуть статус, описание
# черновика или путь и номер кадра. Только владелец окна публикует
# проверенный проект с одной записью в истории.
framesourcecontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message, sys: Sys): (int, string, int)
{
    if (!cursor.mixed || cursor.mode > 1 || !cursor.extent || cursor.document != doc ||
        event.kind != Uibridge->Request || event.id < 0 || event.id > 1 || event.first < 0 || event.first > 3 ||
        doc.revision == Sys->Maxint) {
        return (Idecore->Conflict, "", 0);
    }
    profile := event.first;
    if (!profile) {
        profile = 2;
    }
    frame := cursor.frame;
    applying := event.code == ApplyFrameSource;
    if (applying) {
        frame = event.second;
        if (event.id) {
            frame = sourceposition(cursor, string profile, frame);
        }
        if (event.flags != cursor.epoch || frame < 1 || frame > cursor.extent) {
            return (Idecore->Conflict, "", 0);
        }
    } else if (event.id == 1 && event.code == ReadFrameSource && event.flags == doc.revision &&
        event.second >= 1 && event.second <= cursor.extent && event.text == "") {
        frame = event.second;
    } else if (event.id || event.flags != doc.revision || event.second || event.text != "") {
        return (Idecore->Conflict, "", 0);
    }
    field := vector->FrameScript;
    if (profile == 1) {
        field = vector->FrameScriptAS1;
    } else if (profile == 3) {
        field = vector->FrameScriptAS3;
    }
    (saved, nil, nil) := vector->moviefield(doc, frame, field, 0, "");
    if (saved == "") {
        saved = "~";
    }
    if (event.id == 0 || applying) {
        stopscene(cursor);
    }
    if (event.code == ReadFrameSource) {
        token := sourcetoken(cursor, string profile, frame);
        return (Idecore->Ok, sys->sprint("%d|0|%d|Frame %d|", cursor.epoch, token, frame) + saved, frame);
    }
    if (event.code == ImportFrameSource || event.code == ExportFrameSource) {
        if (event.code == ExportFrameSource && saved == "~") {
            return (Idecore->Invalid, "", frame);
        }
        return (Idecore->Ok, "/frame-" + string frame + ".as" + string profile, frame);
    }
    text := "";
    if (applying) {
        (count, parts) := sys->tokenize(event.text, "|");
        if (count != 3 || hd parts != string profile || hd tl parts != saved) {
            return (Idecore->Conflict, "", frame);
        }
        text = hd tl tl parts;
        if (text == "~") {
            text = "";
        }
    }
    (nil, project, rows) := vector->moviefield(doc, frame, field, 1, text);
    if (project == "") {
        return (Idecore->Invalid, "", frame);
    }
    if (rows != doc.scene) {
        recordobject(cursor, doc);
        doc.project = project;
        doc.scene = rows;
        doc.revision++;
        refreshobjectscene(cursor, vector, doc, doc.shapes);
    }
    return (Idecore->Ok, "", frame);
}
