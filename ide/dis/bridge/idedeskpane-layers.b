# Copyright (c) 2026 bhgv
# EN: Own visibility edits and history of the flat SVG scene displayed by a vector pane.
# RU: Владеть правками видимости и историей плоской сцены SVG в векторном окне.


# EN: Store layer names and bounded history as masks over the same checked tracks.
# RU: Хранить имена и ограниченную историю в виде масок одних и тех же проверенных слоёв.
SceneLayerState: adt {
    names: array of string; # Root layer names in paint order / имена слоёв по порядку отрисовки.
    selected: int;          # Zero-based selected layer / индекс выделенного слоя.
    mask: int;              # Visible layer bits / биты видимости слоёв.
    original: int;          # Mask at open time / маска при открытии.
    source: string;         # Original bytes used when the mask is restored / исходные байты.
    undo: array of int;     # Prior masks / предыдущие маски.
    redo: array of int;     # Redo masks / маски для повтора.
    nundo: int;             # Undo length / длина истории отмены.
    nredo: int;             # Redo length / длина истории повтора.
};


# EN: Read names and flags from the verified flat scene. No source bytes change.
# RU: Прочитать имена и флаги из проверенной плоской сцены без изменения байтов.
scenelayers(doc: ref Idevector->Document): ref SceneLayerState
{
    sys := load Sys Sys->PATH;
    names := array[8] of string;
    count := 0;
    mask := 0;
    (unused, rows) := sys->tokenize(doc.scene, "\n");
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'L') {
            (unused, fields) := sys->tokenize(row[2:], "|");
            names[count] = hd fields;
            if (hd tl fields == "1") {
                mask |= 1 << count;
            }
            count++;
        }
    }
    if (count == 0) {
        return nil;
    }
    return ref SceneLayerState(names[:count], 0, mask, mask, doc.project, array[16] of int, array[16] of int, 0, 0);
}


# EN: Send the name and current visibility of the selected layer to its view.
# RU: Передать имя и видимость выбранного слоя его представлению.
layerdeclaration(codec: Uibridge, layers: ref SceneLayerState): string
{
    if (layers == nil) {
        return "";
    }
    marker := "h";
    if (layers.mask & (1 << layers.selected)) {
        marker = "v";
    }
    selected := marker + layers.names[layers.selected];
    return "l" + codec->hexword(len selected) + selected;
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
applylayerstate(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    mask: int): int
{
    layers := cursor.layers;
    if (doc.revision == Sys->Maxint) {
        return 0;
    }
    candidate := *doc;
    candidate.scene = visibilityrows(doc.scene, layers.names, mask);
    (extent, nil, paths) := vector->sceneexposure(ref candidate, 1);
    if (extent == 0) {
        return 0;
    }
    result := layers.source;
    if (mask != layers.original) {
        candidate.project = "";
        candidate.shapes = paths;
        cover := vector->svg(ref candidate);
        line := 0;
        while (line < len cover && cover[line] != '\n') {
            line++;
        }
        if (line == len cover) {
            return 0;
        }
        result = cover[:line+1] + "  <metadata id=\"flashvm-scene-v1\">\n" +
            candidate.scene + "</metadata>\n" + cover[line+1:];
        if (len array of byte result > Idevector->MaxSVG) {
            return 0;
        }
    }
    stopscene(cursor);
    doc.project = result;
    doc.scene = candidate.scene;
    doc.revision++;
    layers.mask = mask;
    showexposure(cursor, vector, doc, cursor.frame);
    return 1;
}


# EN: Save a prior mask, discarding the oldest mask when the history is full.
# RU: Записать прежнюю маску, удаляя самую старую при заполнении истории.
pushlayer(stack: array of int, used, mask: int): int
{
    if (used == len stack) {
        for (index := 1; index < used; index++) {
            stack[index-1] = stack[index];
        }
        used--;
    }
    stack[used++] = mask;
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
    old := layers.mask;
    if (!applylayerstate(cursor, vector, doc, old ^ (1 << layers.selected))) {
        return Idecore->Invalid;
    }
    layers.nundo = pushlayer(layers.undo, layers.nundo, old);
    layers.nredo = 0;
    return Idecore->Ok;
}


# EN: Route Undo and Redo to the current document's ordinary or scene history.
# RU: Передать Undo и Redo обычной истории либо истории сцены текущего документа.
vectorhistory(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, redo: int)
{
    layers := cursor.layers;
    if (layers == nil) {
        vector->history(doc, redo);
        return;
    }
    old := layers.mask;
    if (redo) {
        if (layers.nredo > 0 && applylayerstate(cursor, vector, doc, layers.redo[layers.nredo - 1])) {
            layers.nredo--;
            layers.nundo = pushlayer(layers.undo, layers.nundo, old);
        }
    } else if (layers.nundo > 0 && applylayerstate(cursor, vector, doc, layers.undo[layers.nundo - 1])) {
        layers.nundo--;
        layers.nredo = pushlayer(layers.redo, layers.nredo, old);
    }
}
