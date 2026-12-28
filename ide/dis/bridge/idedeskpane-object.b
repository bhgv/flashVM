# Copyright (c) 2026 bhgv
# EN: Read object scripts and keep complete scene edits in their pane's history.
# RU: Читать скрипты объектов и хранить полные правки сцены в истории окна.


# EN: Keep the accepted SVG and its source coordinates together for undo.
# RU: Хранить принятый SVG вместе с привязками исходников для отмены.
SceneSnapshot: adt {
    project: string;                     # Saved SVG payload / содержимое SVG.
    rows: string;                        # Checked timeline rows / проверенные строки таймлайна.
    paths: array of ref Idevector->Shape; # Preview artwork / рисунок предпросмотра.
    keys: list of ref SourceKeys;        # Immutable source bindings / неизменяемые привязки исходников.
};


# EN: Bound the pane's history in both directions.
# RU: Ограничить историю окна в обоих направлениях.
ObjectHistory: adt {
    undo, redo: array of SceneSnapshot; # Accepted scene snapshots / подтверждённые состояния сцены.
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
        descriptor := objectdescriptor(cursor, vector, doc, sys, slot, profile, cursor.frame, location);
        if (descriptor == "") {
            return (Idecore->Invalid, "");
        }
        return (Idecore->Ok, descriptor);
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
        layers := cursor.layers;
        if (layers != nil && (cursor.mixed || cursor.mode == 1)) {
            # EN/RU: Clip scripts precede the root layers / скрипты клипов находятся перед корневыми слоями.
            offset := vector->rootlayerstart(rows);
            if (offset < 0) {
                return (Idecore->Invalid, "");
            }
            layers.offset = offset;
        }
        recordobject(cursor, doc);
        doc.project = project;
        doc.scene = rows;
        doc.revision++;
    }
    return (Idecore->Ok, "");
}

# EN: Build a checked source binding for a placed clip in its original exposure.
# RU: Собрать проверенную привязку к размещению клипа на исходной экспозиции.
objectdescriptor(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, sys: Sys,
    slot, profile, frame: int, location: string): string
{
    (serial, name, source) := vector->sceneclipscript(doc, slot, profile);
    if (!serial) {
        return "";
    }
    (scope, key, start, end) := sourceroute(location);
    offset := 0;
    if (scope != "") {
        offset = frame - key;
        location = location[:start] + string sourcetoken(cursor, scope, key) + location[end:];
    }
    return sys->sprint("%d|%d|%d|%s|%s\n%d\n%s", cursor.epoch, slot, serial, name, source, offset, location);
}


# EN: Create one clip from a finished standalone brush outline with no intermediate document revision.
# RU: Создать клип из готового плоского мазка без промежуточной ревизии документа.
flatbrushscript(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, sys: Sys,
    request: Request): (int, string)
{
    wire := request.text;
    event := request.event;
    if (event.flags != doc.revision || doc.revision == Sys->Maxint || len wire <= 14 ||
        pendingbrush(doc) || len doc.points || len doc.chain || len doc.shapes >= Idevector->MaxShapes) {
        return (Idecore->Conflict, "");
    }
    color := inkhex(array of byte wire, 5, 8);
    if (color < 0 || color > 16rffffff) {
        return (Idecore->Invalid, "");
    }
    art := vector->create();
    art.tool = Idevector->Brush;
    art.color = color;
    status := vector->brushoutline(art, wire[14:], 0, 1, 1);
    if (status != Idevector->Ok) {
        return (vectorstatus(status), "");
    }
    candidate := *doc;
    candidate.shapes = array[len doc.shapes + 1] of ref Idevector->Shape;
    candidate.shapes[0:] = doc.shapes;
    candidate.shapes[len doc.shapes] = art.shapes[0];
    (project, rows, slot, location) := vector->sceneclipindex(ref candidate, len doc.shapes);
    if (!slot) {
        return (Idecore->Invalid, "");
    }
    recordobject(cursor, doc);
    doc.project = project;
    doc.scene = rows;
    doc.revision++;
    refreshobjectscene(cursor, vector, doc, doc.shapes);
    return (Idecore->Ok, objectdescriptor(cursor, vector, doc, sys, slot, 2, 1, location));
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
    event: ref Uibridge->Message): (int, int)
{
    if (event.kind != Uibridge->Request || cursor.document != doc || event.flags != cursor.epoch ||
        event.first < 0 || !cursor.extent || len event.text > 65536) {
        return (Idecore->Conflict, 0);
    }
    if (!event.second) {
        frame := sourceposition(cursor, string event.id, event.first);
        if (!frame) {
            return (Idecore->Conflict, 0);
        }
        stopscene(cursor);
        if (cursor.frame == frame || showexposure(cursor, vector, doc, frame)) {
            return (Idecore->Ok, frame);
        }
        return (Idecore->Invalid, 0);
    }
    (serial, nil, nil) := vector->sceneclipscript(doc, event.second, 2);
    (scope, token, start, end) := sourceroute(event.text);
    if (!serial || serial != event.id || scope == "" || event.first > Idevector->MaxSceneFrames) {
        return (Idecore->Conflict, 0);
    }
    key := sourceposition(cursor, scope, token);
    if (!key) {
        return (Idecore->Conflict, 0);
    }
    stopscene(cursor);
    location := event.text[:start] + string key + event.text[end:];
    exposure := key + event.first;
    if (exposure > cursor.extent) {
        exposure = key;
    }
    (extent, label, layer) := vector->showboundplacement(doc, exposure, cursor.mixed, location);
    if (extent && !layer && exposure != key) {
        # EN/RU: A retimed hold may shorten / после переноса экспозиция может сократиться.
        exposure = key;
        (extent, label, layer) = vector->showboundplacement(doc, exposure, cursor.mixed, location);
    }
    if (!extent) {
        return (Idecore->Invalid, 0);
    }
    cursor.frame = exposure;
    cursor.label = label;
    if (layer > 0 && cursor.layers != nil && layer <= len cursor.layers.names) {
        cursor.layers.selected = layer-1;
    }
    return (Idecore->Ok, exposure);
}


# EN: Append the pane's accepted scene and source mappings to a bounded stack.
# RU: Добавить подтверждённую сцену и привязки в ограниченный стек истории.
pushobject(stack: array of SceneSnapshot, count: int, doc: ref Idevector->Document,
    keys: list of ref SourceKeys): int
{
    if (count == len stack) {
        for (i := 1; i < count; i++) {
            stack[i-1] = stack[i];
        }
        count--;
    }
    stack[count] = SceneSnapshot(doc.project, doc.scene, doc.shapes, keys);
    return count+1;
}

# EN: Record the full document before publishing one mutation.
# RU: Записать полный документ перед публикацией одной правки.
recordobject(cursor: ref SceneCursor, doc: ref Idevector->Document)
{
    if (cursor.scripts == nil) {
        cursor.scripts = ref ObjectHistory(array[16] of SceneSnapshot, array[16] of SceneSnapshot, 0, 0, 0);
    }
    history := cursor.scripts;
    history.nundo = pushobject(history.undo, history.nundo, doc, cursor.sourcekeys);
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

# EN: Restore picture and source coordinates from the same history entry.
# RU: Восстановить рисунок и привязки исходников из одной записи истории.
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
    snapshot: SceneSnapshot;
    if (redo && history.nredo > 0) {
        history.nundo = pushobject(history.undo, history.nundo, doc, cursor.sourcekeys);
        snapshot = history.redo[--history.nredo];
    } else if (!redo && history.nundo > 0) {
        history.nredo = pushobject(history.redo, history.nredo, doc, cursor.sourcekeys);
        snapshot = history.undo[--history.nundo];
    } else {
        return doc.scene != "";
    }
    doc.project = snapshot.project;
    doc.scene = snapshot.rows;
    cursor.sourcekeys = snapshot.keys;
    doc.revision++;
    history.redoFrom = doc.revision;
    if (flat != (doc.scene == "") || marks != objectgroups(doc.scene)) {
        cursor.epoch++;
    }
    refreshobjectscene(cursor, vector, doc, snapshot.paths);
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
