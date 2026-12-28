# Copyright (c) 2026 bhgv
# EN: Retain the displayed exposure independently of the scene's saved bytes.
# RU: Удерживать показанную экспозицию независимо от сохранённых байтов сцены.


# EN: Track a pane owner's checked scene and its private preview cursor.
# RU: Хранить проверенную сцену окна и его собственный курсор предпросмотра.
SceneCursor: adt {
    document: ref Idevector->Document; # Published pane document / опубликованный документ окна.
    frame: int;     # One-based exposure / номер экспозиции.
    extent: int;    # Zero while using the cover / ноль при показе обложки.
    label: string;  # Label of the current frame / метка текущего кадра.
    tick: chan of int; # Ticks owned by this playback session / такты текущего просмотра.
    stop: chan of int; # Buffered cancellation / буфер отмены.
    onion: int;        # Adjacent frame overlays / просвет соседних кадров.
    epoch: int;      # Changes on reopen / меняется при повторном открытии.
    scripts: ref ObjectHistory; # Script changes for complex scenes / правки кода сложных сцен.
    layers: ref SceneLayerState; # Layer selection and history / выбор слоёв и история.
    mode: int;         # Bound timeline, artwork or preview when nonzero / привязанный таймлайн, графика или просмотр.
    adjacent: ref OnionSample; # Cached read-only projection / кэш кальки.
    sourcekeys: list of ref SourceKeys; # Stable positions / устойчивые привязки.
    nextsource: int;  # Highest issued replacement token / последний выданный идентификатор.
    mixed: int;       # The installed viewer accepts raster placements / представление поддерживает размещение растров.
    clock: int;       # Elapsed parent age beyond the local frame / прошедшее время сверх местного кадра.
};


# EN: Rebind a changed source, or begin a placed draft at the sampled exposure.
# RU: Привязать изменённый исходник или открыть экземпляр на выбранной экспозиции.
updatescene(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, frame, age: int)
{
    if (doc != cursor.document) {
        stopscene(cursor);
        cursor.document = doc;
        cursor.epoch++;
        cursor.scripts = nil;
        cursor.sourcekeys = nil;
        cursor.nextsource = Idevector->MaxSceneFrames;
        cursor.frame = frame;
        cursor.clock = age - frame + 1;
        cursor.onion = 0;
        cursor.adjacent = nil;
        paths: array of ref Idevector->Shape;
        (cursor.extent, cursor.label, paths) = paneexposure(cursor, vector, doc, frame);
        if (frame > 1 && frame > cursor.extent) {
            cursor.frame = 1;
            cursor.clock = 0;
            (cursor.extent, cursor.label, paths) = paneexposure(cursor, vector, doc, 1);
        }
        cursor.layers = nil;
        if (cursor.extent != 0) {
            if (cursor.mode <= 1) {
                cursor.layers = scenelayers(doc, vector, cursor.mixed || cursor.mode == 1);
            }
            doc.shapes = paths;
            doc.presentation = nil;
        }
    }
}


# EN: Reset the first projection once the AS3 viewer's format has been selected.
# RU: Обновить первый снимок после выбора формата AS3.
sceneviewmode(cursor: ref SceneCursor, format: string): int
{
    if (format == "paired-as3" && !cursor.mixed) {
        cursor.mixed = 1;
        cursor.document = nil;
    }
    return format == "paired" || format == "paired-as3";
}


# EN: Read or change one scene layer name, or dispatch a parameterless timeline command.
# RU: Прочитать или изменить имя слоя, либо вызвать команду таймлайна без параметров.
scenerequest(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message, sys: Sys): (int, string, int)
{
    if (event.code >= ReadFrameSource && event.code <= ApplyFrameSource) {
        return framesourcecontrol(cursor, vector, doc, event, sys);
    }
    if (event.code >= ReadFrameLabel && event.code <= ApplyFrameMinimum) {
        return framecontrol(cursor, vector, doc, event);
    }
    if (event.code == SceneLayerMask) {
        return (scenelayermask(cursor, vector, doc, event), "", 0);
    }
    if (doc.scene == "") {
        return flatcommand(cursor, vector, doc, event);
    }
    if (event.code == ReadSceneDestination || event.code == ReadScenePlan) {
        if (event.kind != Uibridge->Request || event.flags != doc.revision || event.text != "" ||
            cursor.document != doc || event.second != 0 ||
            (event.code == ReadSceneDestination && (event.first != 0 || event.id != 0)) ||
            (event.code == ReadScenePlan && (event.first != 0 && event.first != 3 || event.id < 0 || event.id > 1))) {
            return (Idecore->Conflict, "The scene changed. Reopen the SWF export dialog.", 0);
        }
        if (event.code == ReadSceneDestination) {
            return (Idecore->Ok, "/scene.swf", 0);
        }
        if (event.id == 1) {
            return (Idecore->Ok, doc.scene, 0);
        }
        (plan, problem) := vector->sceneplan(doc.scene, event.first == 3);
        if (problem != "") {
            return (Idecore->Invalid, problem, 0);
        }
        return (Idecore->Ok, plan, 0);
    }
    if (event.code == ReadLayerName || event.code == ApplyLayerName) {
        return layernamecontrol(cursor, vector, doc, event);
    }
    if (event.code >= SceneKeyMove && event.code <= SceneSeek) {
        if (event.kind != Uibridge->Request || event.flags != doc.revision ||
            event.text != "" || cursor.document != doc || event.second < 1 || event.second > cursor.extent) {
            return (Idecore->Conflict, "", 0);
        }
        if (event.code == SceneSeek) {
            layers := cursor.layers;
            if (event.first < 0 || (event.first > 0 && (layers == nil || event.first > len layers.names))) {
                return (Idecore->Invalid, "", 0);
            }
            stopscene(cursor);
            if (cursor.frame == event.second || showexposure(cursor, vector, doc, event.second)) {
                if (event.first > 0) {
                    layers.selected = event.first - 1;
                }
                return (Idecore->Ok, "", 0);
            }
            return (Idecore->Invalid, "", 0);
        }
        return (movescenekey(cursor, vector, doc, event.first, event.second, event.code == SceneKeyCopy), "", 0);
    }
    return (scrubscene(cursor, vector, doc, event, sys), "", 0);
}


# EN: Move one exposure at the committed revision without changing scene history or SVG.
# RU: Сменить экспозицию на подтверждённой ревизии без правки истории или байтов SVG.
scrubscene(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message, sys: Sys): int
{
    if (event.kind != Uibridge->Request || event.flags != doc.revision ||
        event.first != 0 || event.second != 0 || event.text != "" ||
        cursor.extent < 1 || cursor.document != doc) {
        return Idecore->Conflict;
    }
    if (event.code >= SceneKeyEarlier && event.code <= SceneKeyCopyLater) {
        return retimekey(cursor, vector, doc, event.code);
    }
    if (event.code >= SceneKeyHold && event.code <= SceneKeyRemove) {
        return editkey(cursor, vector, doc, event.code);
    }
    if (event.code >= SceneKeyMotion && event.code <= SceneKeyShape) {
        return togglekeyflag(cursor, vector, doc, 1 << (event.code - SceneKeyMotion));
    }
    if (event.code == SceneLayerNext || event.code == SceneLayerVisibility || event.code == SceneLayerDelete ||
        (event.code >= SceneLayerLock && event.code <= SceneLayerDown)) {
        if (event.id > 0) {
            if (cursor.layers == nil || event.id > len cursor.layers.names) {
                return Idecore->Conflict;
            }
            cursor.layers.selected = event.id - 1;
            if (event.code == SceneLayerNext) {
                return Idecore->Ok;
            }
        }
        return layercommand(cursor, vector, doc, event.code);
    }
    if (event.code == SceneOnion && cursor.extent > 1) {
        stopscene(cursor);
        cursor.onion = !cursor.onion;
        if (!cursor.onion) {
            cursor.adjacent = nil;
        }
        return Idecore->Ok;
    }
    if (event.code == ScenePlay) {
        if (cursor.tick != nil) {
            stopscene(cursor);
        } else if (cursor.extent > 1) {
            target := cursor.frame;
            if (target == cursor.extent) {
                target = 1;
            }
            if (!showexposure(cursor, vector, doc, target)) {
                return Idecore->Invalid;
            }
            cursor.tick = chan of int;
            if (!cursor.mixed) {
                startscenetimer(cursor, sys);
            }
        }
        return Idecore->Ok;
    }
    target := cursor.frame - 1;
    if (event.code == SceneNext) {
        target = cursor.frame + 1;
    } else if (event.code == SceneFirst) {
        target = 1;
    } else if (event.code == SceneLast) {
        target = cursor.extent;
    }
    if (target < 1 || target > cursor.extent) {
        return Idecore->Conflict;
    }
    stopscene(cursor);
    if (!showexposure(cursor, vector, doc, target)) {
        return Idecore->Invalid;
    }
    return Idecore->Ok;
}


# EN: Project bitmap leaves for the mixed viewer or an existing bound timeline.
# RU: Отобразить растры для смешанного вида или привязанного таймлайна.
paneexposure(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    frame: int): (int, string, array of ref Idevector->Shape)
{
    if (cursor.mixed || cursor.mode == 1 || cursor.mode == 3) {
        return vector->mixedexposureat(doc, frame, frame-1+cursor.clock);
    }
    return vector->sceneexposure(doc, frame);
}


# EN: Install checked drawing snapshots without changing source or undo.
# RU: Установить проверенный снимок рисунка без изменения исходника и истории.
showexposure(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, target: int): int
{
    (extent, label, paths) := paneexposure(cursor, vector, doc, target);
    if (extent == 0) {
        return 0;
    }
    cursor.frame = target;
    cursor.label = label;
    doc.shapes = paths;
    doc.presentation = nil;
    return 1;
}


# EN: Advance the current held exposure and stop on the final frame.
# RU: Перейти к следующей экспозиции и остановиться на последнем кадре.
advanceexposure(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document)
{
    if (!showexposure(cursor, vector, doc, cursor.frame + 1) || cursor.frame == cursor.extent) {
        stopscene(cursor);
    }
}


# EN: The AS3 owner arms playback once it has handed off the first snapshot.
# Until then the chosen exposure remains stable, even if rendering is slow.
# Legacy owners do not request that snapshot and start directly on Play.
# RU: Владелец AS3 запускает таймер после передачи первого снимка. До этого
# выбранный кадр сохраняется даже при медленной отрисовке. Старые клиенты
# не запрашивают такой снимок и запускают таймер сразу по команде Play.
startscenetimer(cursor: ref SceneCursor, sys: Sys)
{
    if (cursor.tick != nil && cursor.stop == nil) {
        cursor.stop = chan[1] of int;
        spawn scenetimer(sys, cursor.tick, cursor.stop, scenefps(sys, cursor.document.scene));
    }
}


# EN: Retire the borrowed ticker without waiting for its current delay.
# RU: Остановить заимствованный источник тактов, не ожидая окончания задержки.
stopscene(cursor: ref SceneCursor)
{
    if (cursor.stop != nil) {
        cursor.stop <-= 1;
        cursor.stop = nil;
    }
    cursor.tick = nil;
}


# EN: Read FPS from the verified root timing row, defaulting to 12.
# RU: Прочитать частоту кадров из проверенной строки корня, по умолчанию 12.
scenefps(sys: Sys, rows: string): int
{
    (unused, lines) := sys->tokenize(rows, "\n");
    for (; lines != nil; lines = tl lines) {
        line := hd lines;
        if (line[0] == 'T') {
            break;
        }
        if (line[0] == 'M') {
            (unused, timing) := sys->tokenize(line, "|");
            return int hd tl timing;
        }
    }
    return 12;
}


# EN: Emit one tick per frame. Carry fractional milliseconds across delays.
# RU: Посылать один такт на кадр и переносить дробные миллисекунды между задержками.
scenetimer(sys: Sys, tick, stop: chan of int, fps: int)
{
    carry := 0;
    for (;;) {
        carry += 1000;
        sys->sleep(carry / fps);
        carry %= fps;
        alt {
        <-stop =>
            return;
        tick <-= 1 =>
            continue;
        }
    }
}


# EN: Encode the live cursor or a static cover whose scene remains exportable.
# RU: Закодировать курсор либо статическую обложку сцены с доступным экспортом.
scenedeclaration(codec: Uibridge, cursor: ref SceneCursor): string
{
    if (cursor.extent == 0) {
        if (cursor.document != nil && cursor.document.scene != "") {
            return "z000000010000000100000000";
        }
        return "";
    }
    marker := "t";
    if (cursor.tick != nil) {
        marker = "T";
    } else if (cursor.onion) {
        marker = "u";
    }
    return marker + codec->hexword(cursor.frame) + codec->hexword(cursor.extent) +
        codec->hexword(len cursor.label) + cursor.label + layerdeclaration(codec, cursor);
}


# EN: Promote on the first committed edit only. Validate the whole replacement before recording Undo.
# RU: Создать сцену при первой правке. Проверить всю замену до записи истории.
flatcommand(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message): (int, string, int)
{
    if (cursor.mode || doc.project != "" || event.flags != doc.revision || event.kind != Uibridge->Request ||
        cursor.document != doc || event.first || event.second || doc.revision == Sys->Maxint || event.id > 1) {
        return (Idecore->Conflict, "", 0);
    }
    name := "Layer_1";
    flags := "1";
    tail := "";
    case event.code {
    ReadLayerName =>
        return (Idecore->Ok, name, 0);
    ApplyLayerName =>
        if (!validlayername(event.text)) {
            return (Idecore->Invalid, "", 0);
        }
        if (event.text == name) {
            return (Idecore->Ok, "", 0);
        }
        name = event.text;
    SceneLayerVisibility =>
        flags = "0";
    SceneLayerLock =>
        flags = "1|1";
    SceneLayerAdd =>
        tail = "L|Layer_2|1\nK|1\n";
    CreateTimeline =>
        tail = "";
    * =>
        return (Idecore->Conflict, "", 0);
    }
    paths := vector->flatrows(doc);
    if (paths == "") {
        return (Idecore->Conflict, "", 0);
    }
    rows := "M|12|12\nL|" + name + "|" + flags + "\n" + paths + tail;
    page := *doc;
    page.scene = rows;
    (extent, label, art) := vector->sceneexposure(ref page, 1);
    layers := scenelayers(ref page, vector, cursor.mixed);
    if (!extent || layers == nil) {
        return (Idecore->Invalid, "", 0);
    }
    page.shapes = art;
    page.presentation = nil;
    project := vector->scenewithcover(rows, vector->svg(ref page));
    if (project == "") {
        return (Idecore->Invalid, "", 0);
    }
    recordobject(cursor, doc);
    doc.project = layers.source = project;
    doc.scene = rows;
    doc.shapes = art;
    doc.presentation = nil;
    doc.revision++;
    cursor.layers = layers;
    layers.selected = len layers.names - 1;
    cursor.frame = 1;
    cursor.extent = extent;
    cursor.label = label;
    return (Idecore->Ok, "", 0);
}


# EN: Stop at the visible frame on read. Bind submission to that frame and revision.
# Only the AS3 owner records a changed, validated SVG in its shared undo stack.
# RU: Остановиться на видимом кадре при чтении. Привязать ответ к кадру и ревизии.
# В общую историю владельца AS3 попадает только изменённый и проверенный SVG.
framecontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message): (int, string, int)
{
    write := event.code >= ApplyFrameLabel;
    field := event.code - ReadFrameLabel;
    if (write) {
        field = event.code - ApplyFrameLabel;
    }
    if (!cursor.mixed || cursor.mode > 1 || !cursor.extent || cursor.document != doc ||
        (cursor.mode && field == vector->FrameRate) || event.kind != Uibridge->Request ||
        event.flags != doc.revision || event.second || event.id || doc.revision == Sys->Maxint ||
        (write && event.first != cursor.frame) || (!write && (event.first || event.text != ""))) {
        return (Idecore->Conflict, "", 0);
    }
    stopscene(cursor);
    if (!write && field == vector->FrameLabel) {
        return (Idecore->Ok, cursor.label, cursor.frame);
    }
    (value, project, rows) := vector->moviefield(doc, cursor.frame, field, write, event.text);
    if (project == "") {
        return (Idecore->Invalid, "", 0);
    }
    if (write && rows != doc.scene) {
        recordobject(cursor, doc);
        doc.project = project;
        doc.scene = rows;
        doc.revision++;
        refreshobjectscene(cursor, vector, doc, doc.shapes);
    }
    return (Idecore->Ok, value, cursor.frame);
}
