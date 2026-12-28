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
    rows := doc.scene[layers.offset:];
    selected := layers.selected;
    count := len layers.names;
    starts := layerstarts(rows, count);
    name := layers.names[selected];
    case operation {
    SceneLayerDelete =>
        if (count < 2 || lockedlayer(cursor)) {
            return Idecore->Conflict;
        }
        rows = changescenemaskrefs(rows, layers.names, starts, name, "");
        starts = layerstarts(rows, count);
        rows = rows[:starts[selected]] + rows[starts[selected+1]:];
    SceneLayerAdd =>
        if (count == RootSceneLayers) {
            return Idecore->Conflict;
        }
        name = newlayername(layers.names);
        at := starts[selected+1];
        prefix := rows[:at];
        if (len prefix && prefix[len prefix-1] != '\n') {
            prefix += "\n";
        }
        rows = prefix + "L|" + name + "|1\nK|1\n" + rows[at:];
    SceneLayerLock =>
        at := starts[selected] + len name + 4;
        if (rows[at] == '|' && rows[at+1] == '0') {
            rows[at+1] = '1';
        } else if (scenemaskname(rows, at) != "") {
            rows[at+1] = '0';
        } else if (rows[at] == '|') {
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



# EN: Check lock state on the same inspected layer header as key authoring.
# RU: Проверить блокировку по заголовку того же слоя, что и при правке ключей.
lockedlayer(cursor: ref SceneCursor): int
{
    return keymarker(cursor) == "l";
}


# EN: Admit only one portable ID before substituting a name into the scene rows.
# RU: Допустить один переносимый идентификатор перед подстановкой имени в строки сцены.
validlayername(name: string): int
{
    if (len name < 1 || len name > Idevector->MaxObjectId) {
        return 0;
    }
    for (i := 0; i < len name; i++) {
        c := name[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_') {
            continue;
        }
        if (i == 0 || !((c >= '0' && c <= '9') || c == '-' || c == '.')) {
            return 0;
        }
    }
    return 1;
}


# EN: Bind the prompt to an exact checked layer and document revision.
# Keep the entire scene and history when the name is invalid or already used.
# RU: Привязать запрос к конкретному слою и ревизии документа.
# Сохранить сцену и историю при недопустимом или занятом имени.
layernamecontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message): (int, string, int)
{
    layers := cursor.layers;
    if (layers == nil || cursor.document != doc || event.kind != Uibridge->Request ||
        event.flags != doc.revision || event.second != 0 || lockedlayer(cursor)) {
        return (Idecore->Conflict, "", 0);
    }
    selected := layers.selected;
    current := layers.names[selected];
    if (event.code == ReadLayerName && event.first == 0 && event.text == "") {
        return (Idecore->Ok, current, selected);
    }
    if (event.code != ApplyLayerName || event.first != selected) {
        return (Idecore->Conflict, "", 0);
    }
    name := event.text;
    if (name == current) {
        return (Idecore->Ok, "", 0);
    }
    if (!validlayername(name)) {
        return (Idecore->Invalid, "", 0);
    }
    for (i := 0; i < len layers.names; i++) {
        if (layers.names[i] == name) {
            return (Idecore->Invalid, "", 0);
        }
    }
    local := doc.scene[layers.offset:];
    starts := layerstarts(local, len layers.names);
    local = changescenemaskrefs(local, layers.names, starts, current, name);
    starts = layerstarts(local, len layers.names);
    first := starts[selected] + 2;
    rows := local[:first] + name + local[first+len current:];
    return (editscenerows(cursor, vector, doc, rows), "", 0);
}


# EN: Read the mask name following the visibility flag and the explicit lock.
# RU: Прочитать имя маски после флага видимости и явной блокировки.
scenemaskname(rows: string, aftervisibility: int): string
{
    start := aftervisibility + 3;
    if (start >= len rows || rows[aftervisibility] != '|' || rows[start-1] != '|') {
        return "";
    }
    end := start;
    while (end < len rows && rows[end] != '\n') {
        end++;
    }
    return rows[start:end];
}


# EN: Replace only the named mask suffix; the optional lock survives unlinking.
# RU: Заменить только имя маски. При удалении связи блокировка сохраняется.
setscenemask(rows: string, aftervisibility: int, mask: string): string
{
    end := aftervisibility;
    while (end < len rows && rows[end] != '\n') {
        end++;
    }
    locked := end > aftervisibility + 1 && rows[aftervisibility+1] == '1';
    suffix := "";
    if (mask != "") {
        suffix = "|" + string locked + "|" + mask;
    } else if (locked) {
        suffix = "|1";
    }
    return rows[:aftervisibility] + suffix + rows[end:];
}


# EN: Move references with a renamed mask or detach them when the source is deleted.
# RU: Обновить связи при переименовании маски или снять их при удалении слоя.
changescenemaskrefs(rows: string, names: array of string, starts: array of int,
    previous, replacement: string): string
{
    # Work backwards so replacing a header leaves all earlier offsets intact.
    # Идти с конца, чтобы замена заголовка не сдвигала более ранние позиции.
    for (layer := len names-1; layer >= 0; layer--) {
        at := starts[layer] + len names[layer] + 4;
        if (scenemaskname(rows, at) == previous) {
            rows = setscenemask(rows, at, replacement);
        }
    }
    return rows;
}


# EN: Apply a revision-bound layer relationship in the current timeline. first is the
# one-based clipped layer; second is the one-based mask layer or zero to unlink.
# RU: Применить связь в текущем таймлайне по проверенной ревизии. first — слой
# под маской от единицы, second — слой маски от единицы или ноль для снятия.
scenelayermask(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message): int
{
    layers := cursor.layers;
    target := event.first - 1;
    source := event.second - 1;
    if (!cursor.mixed || cursor.mode > 1 || cursor.document != doc ||
        layers == nil || event.kind != Uibridge->Request || event.id != 0 ||
        event.flags != doc.revision || event.text != "" ||
        target < 0 || target >= len layers.names || source < -1 ||
        source >= len layers.names || source == target) {
        return Idecore->Conflict;
    }
    rows := doc.scene[layers.offset:];
    starts := layerstarts(rows, len layers.names);
    at := starts[target] + len layers.names[target] + 4;
    if (rows[at] == '|' && rows[at+1] == '1') {
        return Idecore->Conflict;
    }
    mask := "";
    if (source >= 0) {
        mask = layers.names[source];
        if (scenemaskname(rows, starts[source] + len mask + 4) != "") {
            return Idecore->Invalid;
        }
        for (index := 0; index < len layers.names; index++) {
            reference := scenemaskname(rows, starts[index] + len layers.names[index] + 4);
            if (reference == layers.names[target]) {
                return Idecore->Invalid;
            }
        }
    }
    return editscenerows(cursor, vector, doc, setscenemask(rows, at, mask));
}
