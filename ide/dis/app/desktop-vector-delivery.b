# Copyright (c) 2026 bhgv
# EN: Track exact AS3 geometry bases across ordered view publications.
# RU: Хранить точную базу геометрии AS3 между последовательными снимками.

ScopeLayer: adt {
    affine: string;          # Context coordinates to the root scene / координаты окружения в корневую сцену.
    packet: array of string; # Immutable styled geometry / неизменяемая геометрия со стилями.
    size: int;
};

ScopeContext: adt {
    owner: chan of Idedeskpane->Request; # Exact camera owner / точный владелец камеры.
    slot, generation: int;
    affine: array of real; # Active definition to the root scene / активный символ в корневую сцену.
    layers: array of ref ScopeLayer;
    positioned: int;
};

# EN: Count the assembled ASCII packet without copying its geometry.
# RU: Посчитать размер ASCII-пакета без копирования геометрии.
scopebytes(parts: array of string): int
{
    count := 0;
    for (i := 0; i < len parts; i++) {
        count += len parts[i];
    }
    return count;
}

# EN: Compose local placement with the previously entered symbol pose.
# RU: Применить местное преобразование, затем положение предыдущего символа.
scopemultiply(parent, child: array of real): array of real
{
    return array[] of {
        parent[0]*child[0] + parent[2]*child[1], parent[1]*child[0] + parent[3]*child[1],
        parent[0]*child[2] + parent[2]*child[3], parent[1]*child[2] + parent[3]*child[3],
        parent[0]*child[4] + parent[2]*child[5] + parent[4], parent[1]*child[4] + parent[3]*child[5] + parent[5]
    };
}

scopeaffine(sys: Sys, m: array of real): string
{
    return sys->sprint("%.12g %.12g %.12g %.12g %.12g %.12g", m[0], m[1], m[2], m[3], m[4], m[5]);
}

# EN: Extend the captured context by the picked scene's exterior.
# RU: Добавить окружение выбранного экземпляра к сохранённому контексту.
placescope(desktop: ref DesktopState, origin, generation: int, previous: ref LibraryDraft,
    point: Idedeskpane->Reply): ref ScopeContext
{
    if (desktop.snapshotmode != "paired-as3") {
        return nil;
    }
    sys := desktop.sys;
    (count, words) := sys->tokenize(point.transfer, " ");
    if (count != 6) {
        return nil;
    }
    m := array[6] of real;
    for (i := 0; i < 6; i++) {
        m[i] = real hd words;
        words = tl words;
    }
    parent := array[] of {1.0, 0.0, 0.0, 1.0, 0.0, 0.0};
    layers: array of ref ScopeLayer;
    owner := desktop.windows[origin-1];
    if (previous != nil && previous.scope != nil) {
        scope := previous.scope;
        if (desktop.windows[scope.slot-1] != scope.owner || desktop.textids[scope.slot-1] != scope.generation) {
            return nil;
        }
        parent = scope.affine;
        layers = scope.layers;
        owner = scope.owner;
        origin = scope.slot;
        generation = scope.generation;
    }
    if (len point.parts != 0 && len layers < 16) {
        extended := array[len layers+1] of ref ScopeLayer;
        extended[0:] = layers;
        extended[len layers] = ref ScopeLayer(scopeaffine(sys, parent), point.parts, scopebytes(point.parts));
        layers = extended;
    }
    return ref ScopeContext(owner, origin, generation, scopemultiply(parent, m), layers, 0);
}

activescope(desktop: ref DesktopState, slot: int): ref ScopeContext
{
    if (desktop.snapshotmode != "paired-as3") {
        return nil;
    }
    draft := librarydraftstate(desktop, slot);
    if (draft == nil || draft.scope == nil) {
        return nil;
    }
    scope := draft.scope;
    if (desktop.windows[scope.slot-1] != scope.owner || desktop.textids[scope.slot-1] != scope.generation) {
        return nil;
    }
    return scope;
}

# EN: Let the layout owner align the active edit and its input rectangle.
# RU: Совместить редактируемое окно и его область ввода у владельца раскладки.
scopelayout(desktop: ref DesktopState)
{
    scope := activescope(desktop, desktop.active);
    if (scope == nil || scope.positioned) {
        return;
    }
    request := Idedesktop->Request(1, Idedesktop->PlaceScopedWindow, desktop.view.ticket, desktop.active,
        scope.slot, 0, 0, "", "", 0, 0, 0, nil, nil);
    view := deskcall(desktop.layout, request);
    if (view.status == Idedesktop->Ok) {
        desktop.view = view;
        scope.positioned = 1;
    }
}

# EN: Prefix the existing primary with its camera and append stable scene fragments.
# RU: Добавить камеру к текущей геометрии и приложить постоянные части окружения.
scopeparts(desktop: ref DesktopState, slot: int, primary: array of string): array of string
{
    scope := activescope(desktop, slot);
    if (scope == nil || !scope.positioned || len primary == 0) {
        return primary;
    }
    affine := scopeaffine(desktop.sys, scope.affine);
    size := scopebytes(primary);
    available := 8650000 - 41 - len affine - size;
    if (available < 0) {
        return primary;
    }
    count := 1 + len primary;
    layers := 0;
    for (i := 0; i < len scope.layers; i++) {
        layer := scope.layers[i];
        available -= 16 + len layer.affine + layer.size;
        if (available < 0) {
            break;
        }
        count += 1 + len layer.packet;
        layers++;
    }
    codec := desktop.codec;
    result := array[count] of string;
    result[0] = "s" + codec->hexword(size) + codec->hexword(scope.slot) + codec->hexword(scope.generation) +
        codec->hexword(len affine) + codec->hexword(layers) + affine;
    result[1:] = primary;
    write := 1 + len primary;
    for (i = 0; i < layers; i++) {
        layer := scope.layers[i];
        result[write++] = codec->hexword(len layer.affine) + codec->hexword(layer.size) + layer.affine;
        result[write:] = layer.packet;
        write += len layer.packet;
    }
    return result;
}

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
publishvector(desktop: ref DesktopState, slot, revision: int, parts: array of string,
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
        revision, serial, previousserial, parts, previous);
    return ref PublishedVector(owner, serial, parts);
}
