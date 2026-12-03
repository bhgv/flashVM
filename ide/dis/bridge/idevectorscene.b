# Copyright (c) 2026 bhgv
# EN: Validate authored scene metadata and the embedded SVG image preview.
# RU: Проверять метаданные сцены и встроенный предпросмотр изображений SVG.

SceneId: con "flashvm-scene-v1"; # Versioned standard SVG metadata element.
SceneImageInput: con 196608;    # Compressed bytes per library image.
SceneImagePixels: con 1048576;  # Total decoded pixels per library image.
SceneImageExtent: con 2880;     # Public BitmapData extent in either dimension.
SceneSlots: con 16;             # Stable one-based definition slots.
SceneKeys: con 64;              # Maximum sum of keyed exposures over all layers.
SceneFrames: con 120;           # One-based authored frame numbers.
SceneMaxFps: con 60;             # Maximum integer frames per second in movie timing.
SceneActionHex: con 16384;      # Two lowercase hex digits per byte of an 8 KiB source.


# EN: Require exactly count nonempty fields even when the tokenizer skips repeats.
# RU: Проверить точное количество непустых полей, даже если разбор пропускает повторы.
sceneitems(sys: Sys, line, separators: string, count: int): array of string
{
    boundaries := 1;
    for (i := 0; i < len line; i++) {
        if (line[i] == separators[0]) {
            boundaries++;
        }
    }
    (n, words) := sys->tokenize(line, separators);
    if (n != count || boundaries != count) {
        return nil;
    }
    output := array[n] of string;
    for (i = 0; i < n; i++) {
        output[i] = hd words;
        words = tl words;
    }
    return output;
}


# EN: Accept only supported image MIME suffixes in an embedded payload.
# RU: Принять только поддерживаемые суффиксы MIME для встраиваемых данных.
sceneformat(format: string): int
{
    return format == "png" || format == "jpeg" || format == "gif";
}


# EN: Validate a canonical, bounded base64 image field without decoding it.
# RU: Проверить каноническое поле base64 в пределах бюджета без декодирования.
scenebase64(text: string): int
{
    size := len text;
    if (size == 0 || size%4 != 0 || size > (SceneImageInput+2)/3*4) {
        return 0;
    }
    end := size;
    while (end > size-2 && text[end-1] == '=') {
        end--;
    }
    for (i := 0; i < end; i++) {
        c := text[i];
        if (!(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z') &&
            !(c >= '0' && c <= '9') && c != '+' && c != '/') {
            return 0;
        }
    }
    return 1;
}


# EN: Validate ordinary path style and canonical path data at the given field offset.
# RU: Проверить обычный стиль и канонические данные контура с данного поля.
scenepath(words: array of string, first: int, r: ref Reader): array of Node
{
    color := words[first];
    if (len color == 0 || len color > 8) {
        return nil;
    }
    rgb := 0;
    for (i := 0; i < len color; i++) {
        if (color[i] < '0' || color[i] > '9') {
            return nil;
        }
        rgb = 10*rgb + color[i]-'0';
    }
    width := integer(words[first+1], r);
    fill := integer(words[first+2], r);
    nodes := pathdata(words[first+4], r);
    if (rgb < 0 || rgb > 16rffffff || width < 0 || width > 32 ||
        (fill != 0 && fill != 1) || (!width && !fill) || len nodes == 0) {
        return nil;
    }
    joins := words[first+3];
    for (i = 0; i < len joins; i++) {
        if (joins[i] == ':') {
            if (!paintrecord(joins[i+1:])) {
                return nil;
            }
            joins = joins[0:i];
            break;
        }
    }
    if (joins != "~") {
        if (len joins != len nodes) {
            return nil;
        }
        for (i := 0; i < len nodes; i++) {
            if (joins[i] < '0' || joins[i] > '2' || (nodes[i].verb == Close && joins[i] != '0')) {
                return nil;
            }
        }
    }
    return nodes;
}


# EN: Check both SVG fields that determine the decoded bitmap storage quota.
# RU: Проверить оба поля размера изображения для ограничения памяти декодера.
scenedimensions(w, h: string, r: ref Reader): int
{
    width := integer(w, r);
    height := integer(h, r);
    return width > 0 && height > 0 && width <= SceneImageExtent && height <= SceneImageExtent &&
        width <= SceneImagePixels/height;
}


# EN: Check the fixed quad used by library placements, including nested groups.
# RU: Проверить фиксированную рамку экземпляра библиотеки, включая группы.
scenequad(nodes: array of Node): int
{
    return len nodes == 5 && nodes[0].verb == Move && nodes[1].verb == Segment &&
        nodes[2].verb == Segment && nodes[3].verb == Segment && nodes[4].verb == Close;
}


include "idevectorsceneactions.b";


# EN: Check timing, layer/asset/key order, references, limits and object identities
# before accepting any authored data. Metadata cannot execute or fetch a resource.
# RU: Проверить темп, порядок слоёв, ресурсов и ключей, ссылки, лимиты и идентичность
# объектов до приёма данных. Метаданные не исполняют код и не загружают ресурсы.
scenevalid(sys: Sys, source: string, r: ref Reader): int
{
    (count, lines) := sys->tokenize(source, "\n");
    if (count == 0 || count > 1 + 2*SceneFrames + SceneSlots*(MaxShapes+2) + 8 + SceneKeys*(MaxShapes+1)) {
        return 0;
    }
    assets := array[SceneSlots] of string;
    rendered := array[SceneSlots] of {* => 0};
    painted := array[SceneSlots] of {* => 0};
    groups := array[SceneSlots] of {* => 0};
    clipids := array[SceneSlots] of string;
    clipnumbers := array[SceneSlots] of {* => 0};
    childnames := array[MaxShapes] of string;
    namedchildren := 0;
    group := -1;
    groupchildren := 0;
    layers := array[8] of string;
    names := array[SceneKeys*MaxShapes] of string;
    owners := array[len names] of int;
    known := 0;
    layer := 0;
    key := 0;
    action := 0;
    label := 0;
    timing := 0;
    labels := array[SceneFrames+1] of string;
    artwork := 0;
    keys := 0;
    objects := 0;
    leaves := 0;
    nodes := 0;
    maxobjects := 0;
    maxnodes := 0;
    totalobjects := 0;
    totalnodes := 0;
    keynames := array[MaxShapes] of string;
    for (; lines != nil; lines = tl lines) {
        line := hd lines;
        if (len line < 3 || line[1] != '|') {
            return 0;
        }
        if (groupchildren && line[0] != 'A') {
            return 0;
        }
        case line[0] {
        'M' =>
            words := sceneitems(sys, line, "|", 3);
            if (timing || action || label || artwork || words == nil) {
                return 0;
            }
            fps := integer(words[1], r);
            frames := integer(words[2], r);
            if (fps < 1 || fps > SceneMaxFps || frames < 0 || frames > SceneFrames) {
                return 0;
            }
            timing = 1;
        'S' =>
            words := sceneitems(sys, line, "|", 3);
            if (artwork || words == nil) {
                return 0;
            }
            frame := integer(words[1], r);
            if (frame <= action || frame > SceneFrames || !sceneaction(words[2])) {
                return 0;
            }
            action = frame;
        'N' =>
            words := sceneitems(sys, line, "|", 3);
            if (artwork || words == nil) {
                return 0;
            }
            frame := integer(words[1], r);
            name := words[2];
            if (frame <= label || frame > SceneFrames || !validobjectid(name)) {
                return 0;
            }
            for (i := 1; i <= label; i++) {
                if (labels[i] == name) {
                    return 0;
                }
            }
            labels[frame] = name;
            label = frame;
        'V' or 'B' or 'G' =>
            artwork = 1;
            n := 8;
            if (line[0] == 'B') {
                n = 7;
            }
            if (line[0] == 'G') {
                n = 4;
            }
            words := sceneitems(sys, line, "|", n);
            if (layer || words == nil) {
                return 0;
            }
            slot := integer(words[1], r)-1;
            if (slot < 0 || slot >= SceneSlots || assets[slot] != "" || !validobjectid(words[2])) {
                return 0;
            }
            for (i := 0; i < SceneSlots; i++) {
                if (assets[i] == words[2]) {
                    return 0;
                }
            }
            assets[slot] = words[2];
            painted[slot] = 1;
            if (line[0] == 'B') {
                if (!sceneformat(words[3]) || !scenedimensions(words[4], words[5], r) || !scenebase64(words[6])) {
                    return 0;
                }
                rendered[slot] = 5;
            } else if (line[0] == 'V') {
                rendered[slot] = len scenepath(words, 3, r);
                if (!rendered[slot]) {
                    return 0;
                }
            } else {
                group = slot;
                groups[slot] = 1;
                namedchildren = 0;
                painted[slot] = 0;
                groupchildren = integer(words[3], r);
                if (groupchildren <= 0 || groupchildren > MaxShapes) {
                    return 0;
                }
            }
        'A' =>
            words := sceneitems(sys, line, "|", 7);
            if (words == nil) {
                words = sceneitems(sys, line, "|", 8);
            }
            if (!groupchildren || words == nil) {
                return 0;
            }
            if (len words == 8) {
                name := words[7];
                if (!validobjectid(name)) {
                    return 0;
                }
                for (i := 0; i < namedchildren; i++) {
                    if (childnames[i] == name) {
                        return 0;
                    }
                }
                childnames[namedchildren++] = name;
            }
            geometry := scenepath(words, 2, r);
            slot := integer(words[1], r);
            if (len geometry == 0 || slot < 0 || slot > SceneSlots) {
                return 0;
            }
            parts := 1;
            size := len geometry;
            if (slot) {
                if (slot-1 == group || !rendered[slot-1] || !scenequad(geometry)) {
                    return 0;
                }
                parts = painted[slot-1];
                size = rendered[slot-1];
            }
            painted[group] += parts;
            rendered[group] += size;
            if (painted[group] > MaxShapes || rendered[group] > MaxTotal) {
                return 0;
            }
            groupchildren--;
        'C' =>
            if (layer || !sceneclip(sys, line, r, groups, clipnumbers, clipids)) {
                return 0;
            }
        'L' =>
            artwork = 1;
            words := sceneitems(sys, line, "|", 3);
            if (words == nil) {
                words = sceneitems(sys, line, "|", 4);
                if (words == nil || words[3] != "1") {
                    return 0;
                }
            }
            if (layer >= len layers || (layer && !key) || words == nil ||
                !validobjectid(words[1]) || (words[2] != "0" && words[2] != "1")) {
                return 0;
            }
            for (i := 0; i < layer; i++) {
                if (layers[i] == words[1]) {
                    return 0;
                }
            }
            layers[layer++] = words[1];
            totalobjects += maxobjects;
            totalnodes += maxnodes;
            maxobjects = maxnodes = key = 0;
        'K' =>
            words := sceneitems(sys, line, "|", 2);
            if (words == nil) {
                words = sceneitems(sys, line, "|", 3);
                if (words == nil || len words[2] != 1 || words[2][0] < '1' || words[2][0] > '7') {
                    return 0;
                }
            }
            if (!layer || words == nil || ++keys > SceneKeys) {
                return 0;
            }
            frame := integer(words[1], r);
            if (frame <= key || frame > SceneFrames || (!key && frame != 1)) {
                return 0;
            }
            key = frame;
            objects = nodes = leaves = 0;
        'P' =>
            words := sceneitems(sys, line, "|", 8);
            if (words == nil) {
                words = sceneitems(sys, line, "|", 9);
                if (words == nil) {
                    return 0;
                }
                target := integer(words[8], r);
                if (target <= 0 || target > SceneFrames) {
                    return 0;
                }
            }
            if (!key || words == nil || objects >= MaxShapes) {
                return 0;
            }
            name := words[1];
            if (name != "~") {
                if (!validobjectid(name)) {
                    return 0;
                }
                for (i := 0; i < objects; i++) {
                    if (keynames[i] == name) {
                        return 0;
                    }
                }
                for (i = 0; i < known && names[i] != name; i++) {
                }
                if (i < known && owners[i] != layer) {
                    return 0;
                }
                if (i == known) {
                    names[known] = name;
                    owners[known++] = layer;
                }
            }
            keynames[objects++] = name;
            geometry := scenepath(words, 3, r);
            slot := integer(words[2], r);
            if (len geometry == 0 || slot < 0 || slot > SceneSlots) {
                return 0;
            }
            size := len geometry;
            parts := 1;
            if (slot) {
                if (!rendered[slot-1] || !scenequad(geometry)) {
                    return 0;
                }
                size = rendered[slot-1];
                parts = painted[slot-1];
            }
            nodes += size;
            leaves += parts;
            if (leaves > maxobjects) {
                maxobjects = leaves;
            }
            if (nodes > maxnodes) {
                maxnodes = nodes;
            }
        * =>
            return 0;
        }
        if (r.bad) {
            return 0;
        }
    }
    return groupchildren == 0 && layer != 0 && key != 0 && totalobjects+maxobjects <= MaxShapes &&
        totalnodes+maxnodes <= MaxTotal;
}


# EN: Consume the exact metadata element emitted by the SVG worker.
# RU: Прочитать точный элемент метаданных, записанный потоком SVG.
readscene(r: ref Reader, attrs: array of string): int
{
    opening := "  <metadata id=\"" + SceneId + "\">\n";
    if (len attrs != 2 || attrs[0] != "id" || attrs[1] != SceneId ||
        r.at + 1 < len opening || r.at >= len r.text ||
        r.text[r.at+1-len opening:r.at+1] != opening) {
        return 0;
    }
    first := ++r.at;
    while (r.at < len r.text && r.text[r.at] != '<') {
        c := r.text[r.at++];
        if ((c != '\n' && (c < ' ' || c > '~')) || c == '&' || c == '>') {
            return 0;
        }
    }
    closing := "</metadata>\n";
    if (r.at + len closing > len r.text || r.text[r.at:r.at+len closing] != closing) {
        return 0;
    }
    sys := load Sys Sys->PATH;
    if (sys == nil || !scenevalid(sys, r.text[first:r.at], r)) {
        return 0;
    }
    r.at += len closing;
    return 1;
}


# EN: Validate SVG preview image attributes, allowing only an embedded image URI.
# RU: Проверить атрибуты предпросмотра, разрешая только URI встроенного изображения.
sceneimage(values: array of string, r: ref Reader): int
{
    for (i := 0; i < len values; i += 2) {
        name := values[i];
        if (name != "id" && name != "href" && name != "width" && name != "height" && name != "transform") {
            return 0;
        }
    }
    uri := attribute(values, "href", "");
    prefix := "data:image/";
    if (len uri <= len prefix || uri[:len prefix] != prefix) {
        return 0;
    }
    at := len prefix;
    while (at < len uri && at < len prefix+5 && uri[at] != ';') {
        at++;
    }
    delimiter := ";base64,";
    if (at+len delimiter >= len uri || !sceneformat(uri[len prefix:at]) ||
        uri[at:at+len delimiter] != delimiter || !scenebase64(uri[at+len delimiter:])) {
        return 0;
    }
    matrix := attribute(values, "transform", "");
    if (len matrix < 8 || len matrix > 256 || matrix[:7] != "matrix(" || matrix[len matrix-1] != ')') {
        return 0;
    }
    sys := load Sys Sys->PATH;
    if (sys == nil || sceneitems(sys, matrix[7:len matrix-1], " ", 6) == nil) {
        return 0;
    }
    for (i = 7; i < len matrix-1; i++) {
        c := matrix[i];
        if (!(c >= '0' && c <= '9') && c != ' ' && c != '.' && c != '-' && c != '+' && c != 'e' && c != 'E') {
            return 0;
        }
    }
    return scenedimensions(attribute(values, "width", ""), attribute(values, "height", ""), r);
}
