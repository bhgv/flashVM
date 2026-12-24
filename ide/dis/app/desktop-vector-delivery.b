# Copyright (c) 2026 bhgv
# EN: Track exact AS3 geometry bases across ordered view publications.
# RU: Хранить точную базу геометрии AS3 между последовательными снимками.


# EN: Compare the exact immutable parts of two vector publications. A revision
# alone misses view-only changes such as tool overlays, camera and onion skin.
# RU: Сравнить неизменяемые части двух векторных снимков. Ревизия сама по себе
# не учитывает временную геометрию инструментов, камеру и кальку.
samevectorparts(current, previous: array of string): int
{
    if (len current == 0 || len current != len previous) {
        return 0;
    }
    for (i := 0; i < len current; i++) {
        if (current[i] != previous[i]) {
            return 0;
        }
    }
    return 1;
}


# EN: Deliver a new body for this owner in the ordered layout stream. Base,
# when provided, belongs to that same owner and supplies immutable segments.
# RU: Передать новое тело геометрии в порядке раскладки. Необязательная
# база принадлежит тому же владельцу и содержит неизменяемые части.
publishvector(desktop: ref DesktopState, slot: int, snapshot: Idedeskpane->Reply,
              owner: chan of Idedeskpane->Request, base: ref PublishedVector): ref PublishedVector
{
    serial := ++desktop.vectorserial;
    if (serial == 0) {
        serial = ++desktop.vectorserial;
    }
    previous: array of string;
    previousserial := 0;
    if (base != nil) {
        previous = base.parts;
        previousserial = base.serial;
    }
    desktop.bulk->publishview(desktop.codec, desktop.output, desktop.view.ticket, slot,
        snapshot.revision, serial, previousserial, snapshot.parts, previous);
    return ref PublishedVector(owner, serial, snapshot.parts);
}
