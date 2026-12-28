# Copyright (c) 2026 bhgv
# EN: Validate authored scene metadata and the embedded SVG image preview.
# RU: Проверять метаданные сцены и встроенный предпросмотр изображений SVG.

SceneId: con "flashvm-scene-v1"; # Versioned standard SVG metadata element.
SceneImageInput: con 196608;    # Compressed bytes per library image.
SceneImagePixels: con 1048576;  # Total decoded pixels per library image.
SceneImageExtent: con 2880;     # Public BitmapData extent in either dimension.
SceneLayers: con 8;             # Maximum layers per timeline.
SceneDefaultFps: con 12;        # Canonical inherited symbol timing field.
SceneKeys: con 64;              # Maximum sum of keyed exposures over all layers.
SceneFrames: con MaxSceneFrames;           # One-based authored frame numbers.
SceneMaxFps: con 60;             # Maximum integer frames per second in movie timing.
SceneActionHex: con 16384;      # Two lowercase hex digits per byte of an 8 KiB source.


# EN: Require exactly count nonempty fields even when the tokenizer skips repeats.
# RU: Проверить точное количество непустых полей, даже если разбор пропускает повторы.
sceneitems(sys: Sys, line, separators: string, count: int): array of string
{
    (n, words) := sys->tokenize(line, separators);
    if (n != count) {
        return nil;
    }
    output := array[n] of string;
    length := n-1;
    for (i := 0; i < n; i++) {
        output[i] = hd words;
        words = tl words;
        length += len output[i];
    }
    if (len separators == 1) {
        if (length != len line) {
            return nil;
        }
    } else {
        boundaries := 1;
        for (i = 0; i < len line; i++) {
            if (line[i] == separators[0]) {
                boundaries++;
            }
        }
        if (boundaries != count) {
            return nil;
        }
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


# EN: Require two canonical half-unit coordinates for an authored rotation center.
# RU: Проверить две канонические координаты центра вращения в половинах единицы.
scenepivot(text: string): int
{
    r := ref Reader(text, 0, 0);
    for (axis := 0; axis < 2; axis++) {
        sign := 1;
        if (r.at < len text && text[r.at] == '-') {
            r.at++;
            sign = -1;
        }
        value := sign * boundednumber(r, 10000);
        if (r.bad || value < -8000+3200*axis || value > 10000-4000*axis) {
            return 0;
        }
        if (axis == 0) {
            if (r.at >= len text || text[r.at] != ',') {
                return 0;
            }
            r.at++;
        }
    }
    return r.at == len text;
}


# EN: Validate ordinary path style and canonical path data at the given field offset.
# RU: Проверить обычный стиль и канонические данные контура с данного поля.
scenepath(words: array of string, first: int, r: ref Reader, cache: ref ScenePathCache): array of Node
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
    nodes := scenepathnodes(words[first+4], r, cache);
    if (rgb < 0 || rgb > 16rffffff || width < 0 || width > 32 ||
        (fill != 0 && fill != 1) || (!width && !fill) || len nodes == 0) {
        return nil;
    }
    joins := words[first+3];
    for (i = 0; i < len joins; i++) {
        if (joins[i] == ';') {
            if (!scenepivot(joins[i+1:])) {
                return nil;
            }
            joins = joins[0:i];
            break;
        }
    }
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
include "idevectorscenetimeline.b";


# EN: Check timing, layer/asset/key order, references, limits and object identities
# before accepting any authored data. Metadata cannot execute or fetch a resource.
# RU: Проверить темп, порядок слоёв, ресурсов и ключей, ссылки, лимиты и идентичность
# объектов до приёма данных. Метаданные не исполняют код и не загружают ресурсы.
scenevalid(sys: Sys, source: string, r: ref Reader, cache: ref ScenePathCache): int
{
    (count, lines) := sys->tokenize(source, "\n");
    timelineRows := 1 + 4*SceneFrames + SceneLayers + SceneKeys*(MaxShapes+1);
    if (count == 0 || count > (SceneSlots+1)*(timelineRows+2)) {
        return 0;
    }
    assets := array[SceneSlots] of string;
    rendered := array[SceneSlots] of {* => 0};
    painted := array[SceneSlots] of {* => 0};
    unsupported := array[SceneSlots] of {* => 0};
    groups := array[SceneSlots] of {* => 0};
    clipids := array[SceneSlots] of string;
    clipnumbers := array[SceneSlots] of {* => 0};
    clipsources := array[SceneSlots] of {* => 0};
    childnames := array[MaxShapes] of string;
    namedchildren := 0;
    group := -1;
    groupchildren := 0;
    root := newscenetimeline();
    clip: ref SceneTimeline = nil;
    clipSlot := -1;
    for (; lines != nil; lines = tl lines) {
        line := hd lines;
        if (len line < 3 || line[1] != '|') {
            return 0;
        }
        if (groupchildren && line[0] != 'A') {
            return 0;
        }
        if (clip != nil) {
            if (line[0] == 'E') {
                words := sceneitems(sys, line, "|", 2);
                (valid, leaves, nodes, masklimits) := scenetimelineextent(clip);
                if (words == nil || integer(words[1], r) != clipSlot+1 || !valid || r.bad) {
                    return 0;
                }
                painted[clipSlot] = leaves;
                rendered[clipSlot] = nodes;
                unsupported[clipSlot] = masklimits;
                clip = nil;
            } else if (!scenetimelinerow(sys, line, r, clip, painted, rendered, unsupported, 1, cache)) {
                return 0;
            }
            continue;
        }
        case line[0] {
        'V' or 'B' or 'G' or 'T' =>
            root.artwork = 1;
            n := 8;
            if (line[0] == 'B' || line[0] == 'T') {
                n = 7;
            }
            if (line[0] == 'G') {
                n = 4;
            }
            words := sceneitems(sys, line, "|", n);
            if (root.layer || words == nil) {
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
                unsupported[slot] = NoVectorStencil | NoMaskedPaint;
            } else if (line[0] == 'V') {
                rendered[slot] = len scenepath(words, 3, r, cache);
                if (!rendered[slot]) {
                    return 0;
                }
                unsupported[slot] = masklimitations(sys, words, 3);
            } else if (line[0] == 'T') {
                if (!sceneclipidentity(slot, integer(words[3], r), words[4],
                    integer(words[5], r), integer(words[6], r), clipnumbers, clipids)) {
                    return 0;
                }
                clipSlot = slot;
                clip = newscenetimeline();
            } else {
                group = slot;
                groups[slot] = 1;
                namedchildren = 0;
                painted[slot] = 0;
                groupchildren = integer(words[3], r);
                if (groupchildren < 0 || groupchildren > MaxShapes) {
                    return 0;
                }
                if (!groupchildren) {
                    painted[slot] = rendered[slot] = 1;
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
            geometry := scenepath(words, 2, r, cache);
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
                unsupported[group] |= unsupported[slot-1];
            } else {
                unsupported[group] |= masklimitations(sys, words, 2);
            }
            painted[group] += parts;
            rendered[group] += size;
            if (painted[group] > MaxShapes || rendered[group] > MaxTotal) {
                return 0;
            }
            groupchildren--;
        'C' =>
            if (root.layer || !sceneclip(sys, line, r, groups, clipnumbers, clipids)) {
                return 0;
            }
        'U' =>
            if (root.layer || !sceneclipsource(sys, line, r, clipnumbers, clipsources)) {
                return 0;
            }
        * =>
            if (!scenetimelinerow(sys, line, r, root, painted, rendered, unsupported, 0, cache)) {
                return 0;
            }
        }
        if (r.bad) {
            return 0;
        }
    }
    (valid, nil, nil, nil) := scenetimelineextent(root);
    return groupchildren == 0 && clip == nil && valid;
}


# EN: Consume the exact metadata element and return its verified rows.
# RU: Прочитать точный элемент метаданных и вернуть проверенные строки.
readscene(r: ref Reader, attrs: array of string, cache: ref ScenePathCache): (int, string)
{
    opening := "  <metadata id=\"" + SceneId + "\">\n";
    if (len attrs != 2 || attrs[0] != "id" || attrs[1] != SceneId ||
        r.at + 1 < len opening || r.at >= len r.text ||
        r.text[r.at+1-len opening:r.at+1] != opening) {
        return (0, "");
    }
    text := r.text;
    end := len text;
    first := r.at+1;
    bytes := array of byte text[first:];
    length := 0;
    while (length < len bytes) {
        c := int bytes[length];
        if (c == '<') {
            break;
        }
        if ((c != '\n' && (c < ' ' || c > '~')) || c == '&' || c == '>') {
            return (0, "");
        }
        length++;
    }
    # Each accepted byte is one ASCII scalar in the original string.
    # Каждый принятый байт соответствует одному символу ASCII исходной строки.
    at := first+length;
    closing := "</metadata>\n";
    if (at + len closing > end || text[at:at+len closing] != closing) {
        return (0, "");
    }
    sys := load Sys Sys->PATH;
    rows := text[first:at];
    if (sys == nil || !scenevalid(sys, rows, r, cache)) {
        return (0, "");
    }
    r.at = at + len closing;
    return (1, rows);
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
