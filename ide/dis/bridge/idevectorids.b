# Copyright (c) 2026 bhgv
# EN: Validate persistent names and resolve paths without sharing a display heap.
# RU: Проверять постоянные имена и находить контуры без доступа к куче отображения.


# EN: Check an explicit SVG ID. The portable alphabet can be serialized verbatim.
# RU: Проверить заданный ID SVG. Допустимые символы записываются без экранирования.
validobjectid(id: string): int
{
    if (len id == 0 || len id > MaxObjectId) {
        return 0;
    }
    for (i := 0; i < len id; i++) {
        c := id[i];
        letter := (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
        following := (c >= '0' && c <= '9') || c == '-' || c == '.';
        if (!letter && (i == 0 || !following)) {
            return 0;
        }
    }
    return 1;
}


# EN: Look for an exact nonempty name in the borrowed immutable path array.
# Return its index or -1. No I/O, allocation or editor state change is required.
# RU: Найти точное непустое имя в заимствованном массиве неизменяемых путей.
# Вернуть индекс или -1. Без ввода-вывода и изменения состояния редактора.
objectindex(shapes: array of ref Shape, id: string): int
{
    if (id != "") {
        for (i := 0; i < len shapes; i++) {
            if (shapes[i].objectid == id) {
                return i;
            }
        }
    }
    return -1;
}


# EN: Find an exact ID in doc's current paths. Return a read-only borrowed
# shape or nil when absent. The call stays local to the document owner's process.
# RU: Найти точный ID среди текущих фигур doc. Вернуть заимствованную
# неизменяемую фигуру или nil. Вызов выполняется в процессе владельца.
findshape(doc: ref Document, id: string): ref Shape
{
    if (doc != nil) {
        index := objectindex(doc.shapes, id);
        if (index >= 0) {
            return doc.shapes[index];
        }
    }
    return nil;
}
