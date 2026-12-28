# Copyright (c) 2026 bhgv
# EN: Project held vector keys from checked root and symbol timelines.
# RU: Показывать удерживаемые векторные ключи корневого и вложенных таймлайнов.


# EN: Extract a checked direct path and its optional paint without owning the source document.
# RU: Извлечь проверенный прямой контур и оформление без владения исходным документом.
scrubshape(sys: Sys, name: string, fields: list of string, cache: ref ScenePathCache): ref Shape
{
    rgb := int hd fields;
    fields = tl fields;
    width := int hd fields;
    fields = tl fields;
    fill := int hd fields;
    fields = tl fields;
    appearance := hd fields;
    geometry := hd tl fields;
    reader := ref Reader("", 0, 0);
    nodes := scenepathnodes(geometry, reader, cache);
    if (reader.bad || len nodes == 0) {
        return nil;
    }
    (valid, paint) := scrubpaint(sys, appearance);
    if (!valid) {
        return nil;
    }
    if (name == "~") {
        name = "";
    }
    if (cache != nil) {
        # Exposed shapes receive their own nodes. Later editing cannot alter the parser's entries.
        # Опубликованные фигуры получают копию узлов. Правка фигуры не меняет записи разбора.
        copy := array[len nodes] of Node;
        copy[0:] = nodes;
        nodes = copy;
    }
    return ref Shape(rgb, width, fill, nodes, nil, 0, nil, name, paint, nil);
}


# EN: Decode the optional checked paint in appearance. Return nil paint when absent
# and zero status for an invalid explicit paint field.
# RU: Прочитать необязательное оформление из appearance. При отсутствии вернуть
# nil, при некорректном явном оформлении вернуть нулевой статус.
scrubpaint(sys: Sys, appearance: string): (int, array of int)
{
    for (at := 0; at < len appearance && appearance[at] != ';'; at++) {
        if (appearance[at] == ':') {
            end := at+1;
            while (end < len appearance && appearance[end] != ';') {
                end++;
            }
            values := sceneitems(sys, appearance[at+1:end], ",", 4);
            if (values == nil) {
                return (0, nil);
            }
            return (1, array[] of {int values[0], int values[1], int values[2], int values[3]});
        }
    }
    return (1, nil);
}


# EN: Read a checked project's supported asset definitions and project one frame.
# RU: Прочитать поддерживаемые определения проекта и показать нужный кадр.
sceneexposure(doc: ref Document, frame: int): (int, string, array of ref Shape)
{
    return projectexposure(doc, frame, frame-1, 0, nil);
}


# EN: Include projected bitmap leaves along with ordinary paths.
# RU: Включить размещённые растры вместе с обычными контурами.
mixedexposure(doc: ref Document, frame: int): (int, string, array of ref Shape)
{
    return mixedexposureat(doc, frame, frame-1);
}

# EN: Keep the independent playback time of a clip sampled inside its parent.
# RU: Сохранять независимое время клипа, выбранного в родительской сцене.
mixedexposureat(doc: ref Document, frame, age: int): (int, string, array of ref Shape)
{
    return projectexposure(doc, frame, age, 1, nil);
}

# EN: Project one checked timeline with the requested bitmap support.
# RU: Показать кадр проверенного таймлайна с заданной поддержкой растров.
projectexposure(doc: ref Document, frame, age, mixed: int, mark: ref BoundMark): (int, string, array of ref Shape)
{
    if (doc == nil || doc.scene == "" || frame < 1 || frame > SceneFrames || age < frame-1) {
        return (0, "", nil);
    }
    sys := load Sys Sys->PATH;
    if (sys == nil) {
        return (0, "", nil);
    }
    (unused, rows) := sys->tokenize(doc.scene, "\n");
    cache := scenepaths(doc);
    (valid, root, assets) := scrubassets(sys, rows, cache);
    if (!valid) {
        return (0, "", nil);
    }
    identity := SvgMatrix(1.0, 0.0, 0.0, 1.0, 0.0, 0.0);
    return scrubtimeline(sys, root, assets, frame, age, identity, 0, nil, mixed, cache, mark);
}


# EN: Retain the checked key bodies around the requested frame of one track.
# RU: Удерживать проверенные тела ключей вокруг нужного кадра одной дорожки.
ScrubSpan: adt {
    key: int;                   # Exposed source frame / исходный кадр.
    flags: int;                 # Source key control flags / флаги исходного ключа.
    keys: int;                  # Number of keys on this track / число ключей дорожки.
    next: int;                  # Following key or zero / следующий ключ или ноль.
    layer: int;                 # One-based layer / номер слоя.
    name: string;               # Layer identity / имя слоя.
    mask: string;               # Named stencil / имя маски.
    locked: int;                # Authored layer lock / блокировка слоя.
    exposed: list of string;    # Latest exposure, reversed / текущая экспозиция в обратном порядке.
    following: list of string;  # Following exposure, reversed / следующая экспозиция в обратном порядке.
};


# EN: Resolve one root or child timeline, keeping the latest exposed key per visible layer.
# Return zero extent when this drawing needs its embedded cover instead.
# RU: Разрешить корневой или вложенный таймлайн по последним ключам видимых слоёв.
# Вернуть нулевую длину, если рисунку нужна встроенная обложка.
scrubtimeline(sys: Sys, rows: list of string, assets: array of ref ScrubAsset, frame, elapsed: int,
    parent: SvgMatrix, depth: int, hit: ref ClipHit, mixed: int, cache: ref ScenePathCache, mark: ref BoundMark): (int, string, array of ref Shape)
{
    if (depth > SceneSlots) {
        return (0, "", nil);
    }
    shapes: array of ref Shape;
    tracks := array[SceneLayers] of ref ScrubSpan;
    if (hit == nil) {
        shapes = array[MaxShapes] of ref Shape;
    }
    label := "";
    visible := 0;
    accepting := 0;
    extent := 0;
    masked := 0;
    span := ref ScrubSpan(0, 0, 0, 0, 0, "", "", 0, nil, nil);
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'P') {
            # Keep raw placement fields until the row is rendered or probed.
            # Хранить поля размещения до отрисовки или проверки попадания.
            if (accepting == 1) {
                span.exposed = row[2:] :: span.exposed;
            } else if (accepting == 2) {
                span.following = row[2:] :: span.following;
            }
            continue;
        }
        (count, words) := sys->tokenize(row[2:], "|");
        case row[0] {
        'M' or 'N' or 'I' or 'S' or 'J' =>
            number := int hd words;
            if (row[0] == 'M') {
                number = int hd tl words;
            } else if (row[0] == 'N' && number == frame) {
                label = hd tl words;
            }
            if (number > extent) {
                extent = number;
            }
        'L' =>
            if (count < 2 || count > 4 || span.layer >= SceneLayers) {
                return (0, "", nil);
            }
            if (span.layer) {
                tracks[span.layer-1] = span;
            }
            visible = hd tl words == "1";
            accepting = 0;
            name := "";
            if (count == 4) {
                name = hd tl tl tl words;
                masked = 1;
            }
            span = ref ScrubSpan(0, 0, 0, 0, span.layer+1, hd words, name,
                count >= 3 && hd tl tl words == "1", nil, nil);
        'K' =>
            number := int hd words;
            if (number > extent) {
                extent = number;
            }
            span.keys++;
            accepting = 0;
            if (visible && number <= frame) {
                span.key = number;
                span.flags = 0;
                if (count == 2) {
                    span.flags = int hd tl words;
                }
                span.exposed = nil;
                accepting = 1;
            } else if (visible && span.next == 0) {
                span.next = number;
                accepting = 2;
            }
        * =>
            return (0, "", nil);
        }
    }
    if (extent == 0 || frame > extent) {
        return (0, "", nil);
    }
    if (span.layer) {
        tracks[span.layer-1] = span;
    }
    tracks = tracks[:span.layer];
    if (masked) {
        (valid, used) := scrubmasked(sys, tracks, assets, shapes, frame, elapsed, parent, depth, hit, mixed, cache, mark);
        if (!valid) {
            return (0, "", nil);
        }
        if (hit != nil) {
            return (extent, label, nil);
        }
        return (extent, label, shapes[:used]);
    }
    if (hit != nil) {
        for (i := len tracks - 1; i >= 0; i--) {
            if (picktrack(sys, tracks[i], frame, elapsed, hit, cache)) {
                break;
            }
        }
        return (extent, label, nil);
    }
    used := 0;
    for (i := 0; i < len tracks; i++) {
        used = scrubtrack(sys, tracks[i], assets, shapes, used, frame, elapsed, parent, depth, mixed, cache, mark);
        if (used < 0) {
            return (0, "", nil);
        }
    }
    return (extent, label, shapes[:used]);
}


# EN: Return the child age and tween fraction for this held key and its next key.
# A single key keeps its child clocks across parent loops.
# RU: Вернуть возраст дочернего клипа и долю интерполяции между ключами.
# Одиночный ключ сохраняет ход дочерних клипов при повторе родителя.
scrubtime(span: ref ScrubSpan, frame, elapsed: int): (int, real)
{
    age := frame - span.key;
    if (span.keys == 1) {
        age = elapsed;
    }
    phase := 0.0;
    if ((span.flags & 5) != 0 && span.key < frame && span.next > frame) {
        phase = real (frame - span.key) / real (span.next - span.key);
    }
    return (age, phase);
}


# EN: Append one exposed layer in paint order. Return the new count or -1 on invalid geometry.
# RU: Добавить экспозицию слоя по порядку отрисовки. Вернуть число фигур или -1 при неверной геометрии.
scrubtrack(sys: Sys, span: ref ScrubSpan, assets: array of ref ScrubAsset, shapes: array of ref Shape,
    used, frame, elapsed: int, parent: SvgMatrix, depth, mixed: int, cache: ref ScenePathCache, mark: ref BoundMark): int
{
    (age, phase) := scrubtime(span, frame, elapsed);
    index := 0;
    rows := scrubrows(span.exposed);
    following: list of string;
    if (phase > 0.0) {
        following = scrubrows(span.following);
    }
    positional := len rows == len following;
    for (; rows != nil; rows = tl rows) {
        (unused, fields) := sys->tokenize(hd rows, "|");
        match: list of string;
        if (phase > 0.0) {
            match = tweenmatch(sys, fields, following, index, positional);
        }
        child: ref BoundMark;
        selected := 0;
        if (mark != nil && depth < len mark.chain &&
            mark.chain[depth] == placementcode(span.name, span.key, index, fields)) {
            if (depth == 0) {
                mark.layer = span.layer;
            }
            if (depth+1 == len mark.chain) {
                if (mark.omit) {
                    index++;
                    continue;
                }
                selected = 1;
            } else {
                child = mark;
            }
        }
        (valid, leaves) := scrubplacement(sys, fields, match, assets, age, parent, depth, span.flags, phase, mixed, cache, child);
        if (!valid || used + len leaves > len shapes) {
            return -1;
        }
        for (i := 0; i < len leaves; i++) {
            shapes[used++] = leaves[i];
            if (selected) {
                mark.paths = leaves[i] :: mark.paths;
            }
        }
        index++;
    }
    return used;
}
