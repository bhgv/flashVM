# Copyright (c) 2026 bhgv
# EN: Bind the AS3 source editor to one AS2 script on a root or clip timeline.
# RU: Привязать редактор кода AS3 к скрипту AS2 одного кадра сцены или клипа.


# EN: Read the visible frame at a checked revision. A draft submission targets
# its original frame and checks both the document epoch and previous bytes.
# Return status, draft descriptor or path, and the bound frame. Only the pane
# owner writes the validated project and records a single history entry.
# RU: Читать видимый кадр проверенной ревизии. При записи в исходный кадр
# сверять поколение документа и прежние байты. Вернуть статус, описание
# черновика или путь и номер кадра. Только владелец окна публикует
# проверенный проект с одной записью в истории.
framesourcecontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message, sys: Sys): (int, string, int)
{
    if (!cursor.mixed || cursor.mode > 1 || !cursor.extent || cursor.document != doc ||
        event.kind != Uibridge->Request || event.id || event.first || doc.revision == Sys->Maxint) {
        return (Idecore->Conflict, "", 0);
    }
    frame := cursor.frame;
    applying := event.code == ApplyFrameSource;
    if (applying) {
        frame = event.second;
        if (event.flags != cursor.epoch || frame < 1 || frame > cursor.extent) {
            return (Idecore->Conflict, "", 0);
        }
    } else if (event.flags != doc.revision || event.second || event.text != "") {
        return (Idecore->Conflict, "", 0);
    }
    (saved, nil, nil) := vector->moviefield(doc, frame, vector->FrameScript, 0, "");
    if (saved == "") {
        saved = "~";
    }
    stopscene(cursor);
    if (event.code == ReadFrameSource) {
        return (Idecore->Ok, sys->sprint("%d|0|%d|Frame %d|", cursor.epoch, frame, frame) + saved, frame);
    }
    if (event.code == ImportFrameSource || event.code == ExportFrameSource) {
        if (event.code == ExportFrameSource && saved == "~") {
            return (Idecore->Invalid, "", frame);
        }
        return (Idecore->Ok, "/frame-" + string frame + ".as2", frame);
    }
    text := "";
    if (applying) {
        (count, parts) := sys->tokenize(event.text, "|");
        if (count != 3 || hd parts != "2" || hd tl parts != saved) {
            return (Idecore->Conflict, "", frame);
        }
        text = hd tl tl parts;
        if (text == "~") {
            text = "";
        }
    }
    (nil, project, rows) := vector->moviefield(doc, frame, vector->FrameScript, 1, text);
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
