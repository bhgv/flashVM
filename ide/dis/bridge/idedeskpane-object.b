# Copyright (c) 2026 bhgv
# EN: Read object scripts and keep complete scene edits in their pane's history.
# RU: Читать скрипты объектов и хранить полные правки сцены в истории окна.

ObjectHistory: adt {
    undo, redo: array of (string, string, array of ref Idevector->Shape); # Exact SVG and rows / точные SVG и строки.
    redoFrom: int; # Last revision admitted to redo / последняя ревизия для повтора.
    nundo, nredo: int; # Entries in each direction / число записей в каждом направлении.
};

objectscriptcontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message, sys: Sys): (int, string)
{
    if (event.kind != Uibridge->Request || cursor.document != doc) {
        return (Idecore->Conflict, "");
    }
    if (event.code == MakeObjectClip) {
        if (event.flags != doc.revision || doc.revision == Sys->Maxint || event.text != "") {
            return (Idecore->Conflict, "");
        }
        (slot, nil) := wrapobject(cursor, vector, doc, event.first, event.second, 0, 0);
        if (!slot) {
            (slot, nil) = wrapobject(cursor, vector, doc, event.first, event.second, 1, 0);
        }
        if (!slot) {
            return (Idecore->Invalid, "");
        }
        return (Idecore->Ok, "");
    }
    if (event.code == ReadObjectScript) {
        profile := int event.text;
        if (event.flags != doc.revision || profile < 1 || profile > 3 || string profile != event.text) {
            return (Idecore->Conflict, "");
        }
        (slot, location) := wrapobject(cursor, vector, doc, event.first, event.second, event.id == 1, 1);
        (serial, name, source) := vector->sceneclipscript(doc, slot, profile);
        if (!serial) {
            return (Idecore->Invalid, "");
        }
        descriptor := sys->sprint("%d|%d|%d|%s|%s", cursor.epoch, slot, serial, name, source);
        return (Idecore->Ok, descriptor + "\n" + string cursor.frame + "\n" + location);
    }
    if (event.flags != cursor.epoch || doc.revision == Sys->Maxint) {
        return (Idecore->Conflict, "");
    }
    (count, parts) := sys->tokenize(event.text, "|");
    if (count != 3) {
        return (Idecore->Invalid, "");
    }
    (project, rows) := vector->sceneclipreplace(doc, event.first, event.second, int hd parts,
        hd tl parts, hd tl tl parts);
    if (project == "") {
        return (Idecore->Conflict, "");
    }
    if (project != doc.project) {
        recordobject(cursor, doc);
        doc.project = project;
        doc.scene = rows;
        doc.revision++;
    }
    return (Idecore->Ok, "");
}

# EN: Promote editable artwork to a clip as one undoable scene change.
# RU: Преобразовать редактируемый контур в клип одной операцией отмены.
wrapobject(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, x, y, nested, open: int): (int, string)
{
    project, rows, location: string;
    slot := 0;
    flat := doc.scene == "";
    if (!flat) {
        (project, rows, slot, location) = vector->openclipplacement(doc, cursor.frame, x, y, nested, open);
    } else if (!nested && doc.revision < Sys->Maxint) {
        (project, rows, slot) = vector->sceneclipmake(doc, x, y);
    }
    if (project == "") {
        return (slot, location);
    }
    if (doc.revision == Sys->Maxint) {
        return (0, "");
    }
    recordobject(cursor, doc);
    doc.project = project;
    doc.scene = rows;
    doc.revision++;
    refreshobjectscene(cursor, vector, doc, doc.shapes);
    if (flat && open) {
        (nil, nil, nil, location) = vector->openclipplacement(doc, cursor.frame, x, y, 0, 1);
    }
    return (slot, location);
}


# EN: Follow a source tab's checked frame or instance without modifying the SVG.
# RU: Показать проверенный кадр или экземпляр вкладки исходника без правки SVG.
revealboundsource(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message): int
{
    frame := event.first;
    if (event.kind != Uibridge->Request || cursor.document != doc || event.flags != cursor.epoch ||
        frame < 1 || frame > cursor.extent || len event.text > 65536) {
        return Idecore->Conflict;
    }
    stopscene(cursor);
    if (!event.second) {
        if (cursor.frame == frame || showexposure(cursor, vector, doc, frame)) {
            return Idecore->Ok;
        }
        return Idecore->Invalid;
    }
    (serial, nil, nil) := vector->sceneclipscript(doc, event.second, 2);
    if (!serial || serial != event.id || event.text == "") {
        return Idecore->Conflict;
    }
    (extent, label, layer) := vector->showboundplacement(doc, frame, cursor.mixed, event.text);
    if (!extent) {
        return Idecore->Invalid;
    }
    cursor.frame = frame;
    cursor.label = label;
    if (layer > 0 && cursor.layers != nil && layer <= len cursor.layers.names) {
        cursor.layers.selected = layer-1;
    }
    return Idecore->Ok;
}


# EN: Bound history while preserving both the preview cover and checked rows.
# RU: Ограничить историю, сохранив обложку просмотра и проверенные строки.
pushobject(stack: array of (string, string, array of ref Idevector->Shape), count: int, doc: ref Idevector->Document): int
{
    if (count == len stack) {
        for (i := 1; i < count; i++) {
            stack[i-1] = stack[i];
        }
        count--;
    }
    stack[count] = (doc.project, doc.scene, doc.shapes);
    return count+1;
}

# EN: Record the full document before publishing one mutation.
# RU: Записать полный документ перед публикацией одной правки.
recordobject(cursor: ref SceneCursor, doc: ref Idevector->Document)
{
    if (cursor.scripts == nil) {
        cursor.scripts = ref ObjectHistory(array[16] of (string, string, array of ref Idevector->Shape),
            array[16] of (string, string, array of ref Idevector->Shape), 0, 0, 0);
    }
    history := cursor.scripts;
    history.nundo = pushobject(history.undo, history.nundo, doc);
    history.nredo = 0;
}

# EN: Keep the current exposure and return the retained path identities on SVG Undo.
# RU: Сохранять текущую экспозицию и возвращать идентичности контуров при отмене SVG.
refreshobjectscene(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    paths: array of ref Idevector->Shape)
{
    projected: array of ref Idevector->Shape;
    (cursor.extent, cursor.label, projected) = paneexposure(cursor, vector, doc, cursor.frame);
    if (cursor.extent == 0 && cursor.frame > 1 && doc.scene != "") {
        (cursor.extent, cursor.label, projected) = paneexposure(cursor, vector, doc, 1);
        if (cursor.extent > 0) {
            cursor.frame = cursor.extent;
            (cursor.extent, cursor.label, projected) = paneexposure(cursor, vector, doc, cursor.frame);
        }
    }
    if (cursor.extent > 0) {
        paths = projected;
    }
    if (cursor.mixed && cursor.mode <= 1) {
        name := "";
        if (cursor.layers != nil) {
            name = cursor.layers.names[cursor.layers.selected];
        }
        cursor.layers = nil;
        if (cursor.extent > 0) {
            cursor.layers = scenelayers(doc, vector, 1);
            if (cursor.layers != nil) {
                selectscenelayer(cursor.layers, name);
            }
        } else {
            cursor.frame = 1;
            cursor.onion = 0;
            cursor.adjacent = nil;
        }
    }
    doc.shapes = paths;
    doc.presentation = nil;
}

objecthistory(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, redo: int): int
{
    history := cursor.scripts;
    if (history == nil) {
        return 0;
    }
    if (doc.revision == Sys->Maxint) {
        return 1;
    }
    if (doc.scene == "" && doc.revision != history.redoFrom) {
        history.nredo = 0;
    }
    flat := doc.scene == "";
    marks := objectgroups(doc.scene);
    paths: array of ref Idevector->Shape;
    if (redo && history.nredo > 0) {
        history.nundo = pushobject(history.undo, history.nundo, doc);
        (doc.project, doc.scene, paths) = history.redo[--history.nredo];
    } else if (!redo && history.nundo > 0) {
        history.nredo = pushobject(history.redo, history.nredo, doc);
        (doc.project, doc.scene, paths) = history.undo[--history.nundo];
    } else {
        return doc.scene != "";
    }
    doc.revision++;
    history.redoFrom = doc.revision;
    if (flat != (doc.scene == "") || marks != objectgroups(doc.scene)) {
        cursor.epoch++;
    }
    refreshobjectscene(cursor, vector, doc, paths);
    return 1;
}

# EN: A structural edit adds or removes a group; an applied source leaves these IDs intact.
# RU: Структурная правка меняет группы; применение скрипта сохраняет их идентификаторы.
objectgroups(rows: string): int
{
    groups := 0;
    for (i := 0; i+1 < len rows; i++) {
        if ((i == 0 || rows[i-1] == '\n') && rows[i] == 'G' && rows[i+1] == '|') {
            groups++;
        }
    }
    return groups;
}
