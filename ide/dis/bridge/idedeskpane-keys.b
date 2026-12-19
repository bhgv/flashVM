# Copyright (c) 2026 bhgv
# EN: Edit held, blank and explicit keys in a checked flat root scene.
# RU: Редактировать удерживаемые, пустые и явные ключи проверенной плоской сцены.


# EN: Find the held key's row and body limits in one selected layer.
# Return an absent range for a locked or missing layer.
# RU: Найти границы строки удерживаемого ключа и его тела в выбранном слое.
# Для заблокированного или отсутствующего слоя вернуть пустой диапазон.
keyrange(rows: string, selected, frame: int): (int, int, int, int)
{
    layer := -1;
    first := -1;
    body := -1;
    exact := 0;
    for (at := 0; at < len rows;) {
        end := at;
        while (end < len rows && rows[end] != '\n') {
            end++;
        }
        next := end;
        if (end < len rows) {
            next++;
        }
        if (end > at && rows[at] == 'L') {
            if (++layer > selected) {
                return (first, body, at, exact);
            }
            if (layer == selected) {
                i := at + 2;
                while (rows[i] != '|') {
                    i++;
                }
                if (end > i + 2) {
                    return (-1, -1, -1, 0);
                }
            }
        } else if (end > at && rows[at] == 'K' && layer == selected) {
            number := int rows[at+2:end];
            if (number > frame) {
                return (first, body, at, exact);
            }
            first = at;
            body = next;
            exact = number == frame;
        }
        at = next;
    }
    return (first, body, len rows, exact);
}


# EN: Publish which operations the selected frame can perform.
# RU: Опубликовать доступные операции выбранного кадра.
keymarker(cursor: ref SceneCursor): string
{
    (first, nil, nil, exact) := keyrange(cursor.document.scene, cursor.layers.selected, cursor.frame);
    if (first < 0) {
        return "l";
    }
    if (!exact) {
        return "h";
    }
    if (cursor.frame == 1) {
        return "f";
    }
    return "k";
}


# EN: Insert a held copy or blank key, or remove an explicit key after frame one.
# RU: Вставить копию удерживаемого или пустой ключ либо удалить явный ключ после первого.
editkey(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, operation: int): int
{
    if (cursor.layers == nil) {
        return Idecore->Conflict;
    }
    rows := doc.scene;
    (first, body, tail, exact) := keyrange(rows, cursor.layers.selected, cursor.frame);
    if (first < 0 || (operation == SceneKeyHold && exact) ||
        (operation == SceneKeyRemove && (!exact || cursor.frame == 1))) {
        return Idecore->Conflict;
    }
    if (operation == SceneKeyRemove) {
        return editscenerows(cursor, vector, doc, rows[:first] + rows[tail:]);
    }
    if (operation == SceneKeyBlank && exact) {
        return editscenerows(cursor, vector, doc, rows[:body] + rows[tail:]);
    }
    inserted := "K|" + string cursor.frame + "\n";
    if (rows[tail-1] != '\n') {
        inserted = "\n" + inserted;
    }
    if (operation == SceneKeyHold) {
        inserted += rows[body:tail];
    }
    return editscenerows(cursor, vector, doc, rows[:tail] + inserted + rows[tail:]);
}
