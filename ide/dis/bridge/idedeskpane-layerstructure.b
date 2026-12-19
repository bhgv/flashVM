# Copyright (c) 2026 bhgv
# EN: Change the structure of checked flat root layers while retaining entire key blocks.
# RU: Менять структуру проверенных корневых слоёв с сохранением полных блоков ключей.


# EN: Select an existing layer by name, keeping the previous index if it no longer exists.
# RU: Выбрать существующий слой по имени или сохранить индекс, если имя исчезло.
selectscenelayer(layers: ref SceneLayerState, name: string)
{
    for (i := 0; i < len layers.names; i++) {
        if (layers.names[i] == name) {
            layers.selected = i;
            return;
        }
    }
}


# EN: Copy line offsets of layer headers in their current paint order and append EOF.
# RU: Скопировать позиции заголовков слоёв по порядку отрисовки и добавить конец файла.
layerstarts(rows: string, count: int): array of int
{
    positions := array[count+1] of int;
    layer := 0;
    for (at := 0; at < len rows && layer < count; at++) {
        if (rows[at] == 'L' && (at == 0 || rows[at-1] == '\n')) {
            positions[layer++] = at;
        }
    }
    positions[count] = len rows;
    return positions;
}


# EN: Allocate the first available automatic layer name below the layer limit.
# RU: Выбрать первое свободное автоматическое имя в пределах лимита слоёв.
newlayername(names: array of string): string
{
    for (suffix := 1; suffix <= RootSceneLayers; suffix++) {
        name := "Layer_" + string suffix;
        present := 0;
        for (index := 0; index < len names; index++) {
            if (names[index] == name) {
                present = 1;
                break;
            }
        }
        if (!present) {
            return name;
        }
    }
    return "";
}


# EN: Swap neighboring complete layer blocks and preserve a separator at the old EOF.
# RU: Поменять соседние блоки слоёв целиком, сохранив разделитель у прежнего конца файла.
swaplayerblocks(rows: string, left, middle, right: int): string
{
    moved := rows[middle:right];
    if (moved[len moved-1] != '\n') {
        moved += "\n";
    }
    return rows[:left] + moved + rows[left:middle] + rows[right:];
}


# EN: Commit one layer insertion, lock toggle or adjacent reorder through scene history.
# RU: Применить вставку, блокировку или перестановку соседних слоёв через историю сцены.
layerstructure(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, operation: int): int
{
    layers := cursor.layers;
    rows := doc.scene;
    selected := layers.selected;
    count := len layers.names;
    starts := layerstarts(rows, count);
    name := layers.names[selected];
    case operation {
    SceneLayerAdd =>
        if (count == RootSceneLayers) {
            return Idecore->Conflict;
        }
        name = newlayername(layers.names);
        at := starts[selected+1];
        prefix := rows[:at];
        if (prefix[len prefix-1] != '\n') {
            prefix += "\n";
        }
        rows = prefix + "L|" + name + "|1\nK|1\n" + rows[at:];
    SceneLayerLock =>
        at := starts[selected] + len name + 4;
        if (rows[at] == '|') {
            rows = rows[:at] + rows[at+2:];
        } else {
            rows = rows[:at] + "|1" + rows[at:];
        }
    SceneLayerUp =>
        if (selected == count - 1) {
            return Idecore->Conflict;
        }
        rows = swaplayerblocks(rows, starts[selected], starts[selected+1], starts[selected+2]);
    SceneLayerDown =>
        if (selected == 0) {
            return Idecore->Conflict;
        }
        rows = swaplayerblocks(rows, starts[selected-1], starts[selected], starts[selected+1]);
    * =>
        return Idecore->Conflict;
    }
    status := editscenerows(cursor, vector, doc, rows);
    if (status == Idecore->Ok) {
        selectscenelayer(layers, name);
    }
    return status;
}
