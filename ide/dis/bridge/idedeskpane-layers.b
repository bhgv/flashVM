# Copyright (c) 2026 bhgv
# EN: Own layer selection and structural editing for the displayed SVG scene.
# RU: Хранить выбор слоя и применять структурные правки отображаемой SVG-сцены.


RootSceneLayers: con 8; # Checked layer limit / предел числа слоёв.


# EN: Store the layer selection and the bounded history of scene edits.
# RU: Хранить выбор слоя и ограниченную историю правок сцены.
SceneLayerState: adt {
    names: array of string; # Root layer names in paint order / имена слоёв по порядку отрисовки.
    selected: int;          # Zero-based selected layer / индекс выделенного слоя.
    mask: int;              # Visible layer bits / биты видимости слоёв.
    offset: int;             # Start of local layer rows / начало строк локальных слоёв.
    original: string;       # Complete scene at open time / полная сцена при открытии.
    source: string;         # Original bytes used when the first scene is restored / исходные байты.
    undo: array of string;  # Prior scene rows / предыдущие строки сцены.
    redo: array of string;  # Redo scene rows / строки сцены для повтора.
    nundo: int;             # Undo length / длина истории отмены.
    nredo: int;             # Redo length / длина истории повтора.
    tracksource: string;    # Immutable rows used for the cell index / строки индекса кадров.
    tracks: array of string; # Explicit keys per layer / явные ключи каждого слоя.
    catalog: string;        # Layer roles and tracks sent to AS3 / слои с ключами для AS3.
};


# EN: Keep the verified definitions and frame metadata before editable projected layers.
# RU: Сохранить проверенные определения и метаданные кадров перед редактируемыми слоями.
scenelayers(doc: ref Idevector->Document, vector: Idevector, projected: int): ref SceneLayerState
{
    offset := 0;
    if (projected) {
        offset = vector->rootlayerstart(doc.scene);
    }
    if (offset < 0) {
        return nil;
    }
    rows := doc.scene[offset:];
    (names, mask) := layerinfo(rows, projected);
    if (len names == 0) {
        return nil;
    }
    return ref SceneLayerState(names, 0, mask, offset, doc.scene, doc.project,
        array[16] of string, array[16] of string, 0, 0, "", nil, "");
}


# EN: Read validated layer names and visibility without allocating editor history.
# RU: Прочитать проверенные имена и видимость слоёв без выделения истории редактора.
layerinfo(scene: string, bound: int): (array of string, int)
{
    sys := load Sys Sys->PATH;
    names := array[RootSceneLayers] of string;
    count := 0;
    mask := 0;
    (unused, rows) := sys->tokenize(scene, "\n");
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'T' || row[0] == 'V' || row[0] == 'G' || row[0] == 'B') {
            return (nil, 0);
        }
        if (row[0] == 'K' && !bound) {
            (fields, nil) := sys->tokenize(row[2:], "|");
            if (fields != 1) {
                return (nil, 0);
            }
        }
        if (row[0] == 'L') {
            (unused, fields) := sys->tokenize(row[2:], "|");
            names[count] = hd fields;
            if (hd tl fields == "1") {
                mask |= 1 << count;
            }
            count++;
        }
    }
    return (names[:count], mask);
}


# EN: Send the name and current visibility of the selected layer to its view.
# RU: Передать имя и видимость выбранного слоя его представлению.
layerdeclaration(codec: Uibridge, cursor: ref SceneCursor): string
{
    layers := cursor.layers;
    if (layers == nil) {
        return "";
    }
    marker := "h";
    if (layers.mask & (1 << layers.selected)) {
        marker = "v";
    }
    flags := (layers.selected > 0) | ((layers.selected + 1 < len layers.names) << 1) |
        ((len layers.names < RootSceneLayers) << 2);
    selected := marker + keymarker(cursor) + string flags + keypage(cursor) + layers.names[layers.selected];
    # EN: L carries all twelve-cell pages. Keep the one-page l layout unchanged.
    # RU: L содержит все страницы по 12 ячеек. Формат l одной страницы сохранён.
    tag := "l";
    if (cursor.extent > 12) {
        tag = "L";
    }
    return tag + codec->hexword(len selected) + selected;
}


# EN: Copy verified rows, rewriting only the layer visibility character.
# RU: Скопировать проверенные строки, меняя лишь символ видимости слоя.
visibilityrows(rows: string, names: array of string, mask: int): string
{
    layer := 0;
    for (at := 0; at < len rows && layer < len names; at++) {
        if (rows[at] == 'L' && (at == 0 || rows[at-1] == '\n')) {
            rows[at + len names[layer] + 3] = '0' + ((mask >> layer) & 1);
            layer++;
        }
    }
    return rows;
}


# EN: Build a replacement scene and cover before publishing a new revision.
# RU: Собрать замену сцены и обложки до публикации новой ревизии.
applyscenerows(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    rows: string): int
{
    return applysceneprefix(cursor, vector, doc, doc.scene[:cursor.layers.offset], rows);
}

# EN: Validate the cover and active exposure before publishing one history entry.
# RU: Проверить обложку и активный кадр перед публикацией одной записи истории.
applysceneprefix(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    prefix, rows: string): int
{
    layers := cursor.layers;
    if (doc.revision == Sys->Maxint) {
        return 0;
    }
    candidate := *doc;
    candidate.scene = prefix + rows;
    (extent, label, paths) := paneexposure(cursor, vector, ref candidate, 1);
    if (extent == 0) {
        return 0;
    }
    result := layers.source;
    if (candidate.scene != layers.original) {
        candidate.project = "";
        candidate.shapes = paths;
        result = vector->scenewithcover(candidate.scene, vector->svg(ref candidate));
        if (result == "") {
            return 0;
        }
    }
    activeframe := cursor.frame;
    if (activeframe > extent) {
        activeframe = extent;
    }
    if (activeframe != 1) {
        (shown, currentlabel, currentpaths) := paneexposure(cursor, vector, ref candidate, activeframe);
        if (shown == 0) {
            return 0;
        }
        label = currentlabel;
        paths = currentpaths;
    }
    stopscene(cursor);
    if (cursor.mixed && cursor.mode <= 1) {
        recordobject(cursor, doc);
    }
    doc.project = result;
    doc.scene = candidate.scene;
    doc.revision++;
    active := layers.names[layers.selected];
    layers.offset = len prefix;
    (layers.names, layers.mask) = layerinfo(rows, cursor.mixed || cursor.mode == 1);
    if (layers.selected >= len layers.names) {
        layers.selected = len layers.names - 1;
    }
    selectscenelayer(layers, active);
    cursor.extent = extent;
    cursor.frame = activeframe;
    cursor.label = label;
    doc.shapes = paths;
    doc.presentation = nil;
    return 1;
}


# EN: Save prior scene rows, discarding the oldest entry when history is full.
# RU: Записать прежние строки сцены, удаляя самую старую запись при заполнении истории.
pushscene(stack: array of string, used: int, rows: string): int
{
    if (used == len stack) {
        for (index := 1; index < used; index++) {
            stack[index-1] = stack[index];
        }
        used--;
    }
    stack[used++] = rows;
    return used;
}


# EN: Select the next root layer or toggle the current one as a single edit.
# RU: Выбрать следующий корневой слой или переключить видимость текущего одной правкой.
layercommand(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    operation: int): int
{
    layers := cursor.layers;
    if (layers == nil) {
        return Idecore->Conflict;
    }
    if (operation == SceneLayerNext) {
        layers.selected = (layers.selected + 1) % len layers.names;
        return Idecore->Ok;
    }
    if (operation == SceneLayerVisibility) {
        rows := visibilityrows(doc.scene[layers.offset:], layers.names, layers.mask ^ (1 << layers.selected));
        return editscenerows(cursor, vector, doc, rows);
    }
    return layerstructure(cursor, vector, doc, operation);
}


# EN: Route Undo and Redo to the current document's ordinary or scene history.
# RU: Передать Undo и Redo обычной истории либо истории сцены текущего документа.
vectorhistory(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, redo: int)
{
    layers := cursor.layers;
    if (cursor.mixed && cursor.mode <= 1) {
        stopscene(cursor);
        if (!objecthistory(cursor, vector, doc, redo)) {
            vector->history(doc, redo);
        }
        return;
    }
    if (layers == nil) {
        if (objecthistory(cursor, vector, doc, redo)) {
            if (doc.scene != "" && cursor.extent) {
                cursor.layers = scenelayers(doc, vector, cursor.mixed || cursor.mode == 1);
            }
        } else {
            vector->history(doc, redo);
        }
        return;
    }
    if (!redo && !layers.nundo && cursor.scripts != nil && cursor.scripts.nundo > 0) {
        stopscene(cursor);
        cursor.frame = 1;
        if (objecthistory(cursor, vector, doc, 0)) {
            cursor.layers = nil;
            return;
        }
    }
    old := doc.scene[layers.offset:];
    if (redo) {
        if (layers.nredo > 0 && applyscenerows(cursor, vector, doc, layers.redo[layers.nredo - 1])) {
            layers.nredo--;
            layers.nundo = pushscene(layers.undo, layers.nundo, old);
        }
    } else if (layers.nundo > 0 && applyscenerows(cursor, vector, doc, layers.undo[layers.nundo - 1])) {
        layers.nundo--;
        layers.nredo = pushscene(layers.redo, layers.nredo, old);
    }
}


# EN: Commit checked scene rows as one edit. An identical draft keeps Redo available.
# RU: Применить проверенные строки одной правкой. Совпадающий снимок сохраняет Redo.
editscenerows(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, rows: string): int
{
    prior := doc.scene[cursor.layers.offset:];
    if (rows == prior) {
        return Idecore->Ok;
    }
    if (!applyscenerows(cursor, vector, doc, rows)) {
        return Idecore->Invalid;
    }
    if (cursor.mixed && cursor.mode <= 1) {
        return Idecore->Ok;
    }
    layers := cursor.layers;
    layers.nundo = pushscene(layers.undo, layers.nundo, prior);
    layers.nredo = 0;
    return Idecore->Ok;
}
