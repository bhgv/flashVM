# Copyright (c) 2026 bhgv
# EN: Hit-test registered root placements and edit independent MovieClip sources.
# RU: Выбирать размещения корневой сцены и редактировать независимые исходники MovieClip.

# EN: Keep the topmost sampled outline or placement at one scene coordinate.
# RU: Хранить верхний контур или экземпляр в одной точке сцены.
ClipHit: adt {
    x, y: int; # Pointer in the logical viewport / указатель в логической области.
    slot: int; # Topmost asset, or zero for path / верхний ресурс или ноль для контура.
    age: int; # Elapsed frames of held placement / возраст удерживаемого экземпляра.
    layer, key, flags, ordinal: int; # Exact held placement / точное удерживаемое размещение.
    layername: string; # Timeline layer identity / имя слоя.
    fields: list of string; # Checked placement fields / проверенные поля размещения.
    art: ref Shape; # Sampled contour, retained for promotion / контур для преобразования в клип.
    quad: array of Node; # Sampled registration / рамка на текущем кадре.
};


# EN: Read only the immediate MovieClip under the pointer. Never promote ordinary paths.
# RU: Найти непосредственно указанный MovieClip. Обычный контур остаётся контуром.
pickmovieclip(doc: ref Document, frame, x, y: int): int
{
    sys := load Sys Sys->PATH;
    (hit, nil, rows) := scenehitat(sys, doc, frame, x, y);
    if (hit == nil || !hit.slot || !registeredclip(sys, rows, hit.slot)) {
        return 0;
    }
    return hit.slot;
}


# EN: Check whether an asset slot has a registered editable MovieClip definition.
# RU: Проверить регистрационную запись редактируемого MovieClip для слота ресурса.
registeredclip(sys: Sys, rows: list of string, slot: int): int
{
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'C' || row[0] == 'T') {
            (nil, fields) := sys->tokenize(row[2:], "|");
            if (int hd fields == slot) {
                return 1;
            }
        }
    }
    return 0;
}

# EN: Use the same sampled placement as preview, including its motion tween.
# RU: Использовать то же положение, что и при просмотре, включая интерполяцию.
scrubquad(fields, match: list of string, flags: int, phase: real, cache: ref ScenePathCache): array of Node
{
    reader := ref Reader("", 0, 0);
    quad := scenepathnodes(hd tl tl tl tl tl tl fields, reader, cache);
    if (reader.bad || !scenequad(quad)) {
        return nil;
    }
    if (match != nil && (flags & 1) != 0) {
        other := scenepathnodes(hd tl tl tl tl tl tl match, reader, cache);
        if (!reader.bad && scenequad(other)) {
            quad = tweenplacement(quad, other, phase);
        }
    }
    return quad;
}

# EN: Return the geometry hit by the local pointer, or nil. Clip hits use the registration quad.
# RU: Вернуть геометрию под указателем или nil. Для клипа используется рамка привязки.
probeclip(sys: Sys, hit: ref ClipHit, fields, match: list of string, flags: int, phase: real, cache: ref ScenePathCache): (ref Shape, array of Node)
{
    slot := int hd tl fields;
    art: ref Shape;
    quad: array of Node;
    if (slot != 0) {
        quad = scrubquad(fields, match, flags, phase, cache);
        if (quad != nil) {
            art = ref Shape(0, 0, 1, quad, nil, 0, nil, "", nil, nil);
        }
    } else {
        (valid, paths) := scrubplacement(sys, fields, match, nil, 0,
            SvgMatrix(1.0, 0.0, 0.0, 1.0, 0.0, 0.0), 0, flags, phase, 0, cache, nil);
        if (valid) {
            art = paths[0];
        }
    }
    if (art != nil) {
        radius := real art.width / 2.0 + real (slot == 0) * 2.0;
        if (len art.nodes > 64) {
            # The control hull contains every sampled point on Bézier curves.
            # Рамка управляющих точек содержит все точки кривых Безье.
            (left, top, right, bottom) := editbounds(art);
            if (real hit.x < real left-radius || real hit.x > real right+radius ||
                real hit.y < real top-radius || real hit.y > real bottom+radius) {
                return (nil, nil);
            }
        }
        (distance, inside) := editquery(nil, art, hit.x, hit.y, radius);
        if (inside || distance <= radius*radius) {
            return (art, quad);
        }
    }
    return (nil, nil);
}


# EN: Probe one held layer from front to back. Preserve the ordinal in forward
# paint order for positional tweens and for replacing the exact placement.
# RU: Проверить удерживаемый слой от переднего плана к заднему. Сохранить прямой
# порядковый номер для интерполяции по позиции и замены точного размещения.
picktrack(sys: Sys, span: ref ScrubSpan, frame, elapsed: int, hit: ref ClipHit, cache: ref ScenePathCache): int
{
    (age, phase) := scrubtime(span, frame, elapsed);
    rows := span.exposed;
    ordinal := len rows;
    following: list of string;
    if (phase > 0.0) {
        following = scrubrows(span.following);
    }
    positional := ordinal == len following;
    for (; rows != nil; rows = tl rows) {
        ordinal--;
        (nil, fields) := sys->tokenize(hd rows, "|");
        match: list of string;
        if (phase > 0.0) {
            match = tweenmatch(sys, fields, following, ordinal, positional);
        }
        (art, quad) := probeclip(sys, hit, fields, match, span.flags, phase, cache);
        if (art != nil) {
            hit.slot = int hd tl fields;
            hit.quad = quad;
            hit.age = age;
            hit.layer = span.layer;
            hit.layername = span.name;
            hit.key = span.key;
            hit.flags = span.flags | (span.locked << 3);
            hit.ordinal = ordinal;
            hit.fields = fields;
            hit.art = art;
            return 1;
        }
    }
    return 0;
}


# EN: Pick from the exact exposure of a checked document. Share the immutable
# source rows with the caller so a subsequent promotion can reuse them.
# RU: Выполнить выбор в точной экспозиции проверенного документа. Вернуть
# неизменяемые строки для повторного использования при преобразовании контура.
scenehitat(sys: Sys, doc: ref Document, frame, x, y: int): (ref ClipHit, array of ref ScrubAsset, list of string)
{
    if (doc == nil || doc.scene == "" || x < 0 || x > 1000 || y < 0 || y > 600 ||
        frame < 1 || frame > SceneFrames) {
        return (nil, nil, nil);
    }
    (unused, rows) := sys->tokenize(doc.scene, "\n");
    cache := scenepaths(doc);
    (valid, root, assets) := scrubassets(sys, rows, cache);
    if (!valid) {
        return (nil, nil, nil);
    }
    return (scenescopehit(sys, root, assets, frame, frame-1, x, y, cache), assets, rows);
}

scenescopehit(sys: Sys, rows: list of string, assets: array of ref ScrubAsset, frame, age, x, y: int, cache: ref ScenePathCache): ref ClipHit
{
    hit := ref ClipHit;
    hit.x = x;
    hit.y = y;
    (extent, nil, nil) := scrubtimeline(sys, rows, assets, frame, age,
        SvgMatrix(1.0, 0.0, 0.0, 1.0, 0.0, 0.0), 0, hit, 0, cache, nil);
    if (extent == 0 || hit.fields == nil) {
        return nil;
    }
    return hit;
}

# EN: Invert the exposed placement to visit its child timeline with the same pointer.
# RU: Обратить матрицу экземпляра и проверить ту же точку на дочернем таймлайне.
childcliphit(sys: Sys, assets: array of ref ScrubAsset, hit: ref ClipHit, cache: ref ScenePathCache): ref ClipHit
{
    if (hit == nil || hit.slot == 0) {
        return nil;
    }
    asset := assets[hit.slot-1];
    if (asset == nil || asset.rows == nil || asset.extent == 0) {
        return nil;
    }
    matrix := scrubmatrix(asset, hit.quad);
    det := matrix.a*matrix.d - matrix.b*matrix.c;
    if (det == 0.0) {
        return nil;
    }
    x := real hit.x - matrix.x;
    y := real hit.y - matrix.y;
    lx := (matrix.d*x - matrix.c*y)/det;
    ly := (matrix.a*y - matrix.b*x)/det;
    if (lx < -4000.0 || lx > 5000.0 || ly < -2400.0 || ly > 3000.0) {
        return nil;
    }
    return scenescopehit(sys, asset.rows, assets, 1 + hit.age % asset.extent, hit.age, int lx, int ly, cache);
}

# EN: Capture the visible instance chain down to the requested clip.
# RU: Снять цепочку видимых экземпляров до выбранного клипа.
sceneclipselected(sys: Sys, doc: ref Document, hit: ref ClipHit, assets: array of ref ScrubAsset,
    nested: int): (int, string)
{
    selected := 0;
    target := "";
    chain := "";
    for (depth := 0; hit != nil && hit.slot != 0 && depth < SceneSlots; depth++) {
        chain += placementcode(hit.layername, hit.key, hit.ordinal, hit.fields) + "\n";
        (serial, nil, nil) := sceneclipscript(doc, hit.slot, 2);
        if (serial > 0 && (!nested || depth > 0)) {
            selected = hit.slot;
            target = chain;
        }
        if (!nested) {
            break;
        }
        hit = childcliphit(sys, assets, hit, doc.scenePaths);
    }
    return (selected, target);
}

sceneclipscript(doc: ref Document, slot, profile: int): (int, string, string)
{
    if (slot < 1 || slot > SceneSlots || profile < 1 || profile > 3) {
        return (0, "", "");
    }
    sys := load Sys Sys->PATH;
    (unused, rows) := sys->tokenize(doc.scene, "\n");
    serial := 0;
    linkage := "";
    source := "~";
    local := 0;
    fromframe := 0;
    kind := clipframekind(profile);
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        case row[0] {
        'C' or 'T' =>
            words := sceneitems(sys, row, "|", 7);
            if (int words[1] == slot) {
                if (row[0] == 'C') {
                    serial = int words[2];
                    linkage = words[3];
                    if (profile == 2) {
                        source = words[6];
                    }
                } else {
                    serial = int words[3];
                    linkage = words[4];
                    local = 1;
                }
            }
        'E' =>
            local = 0;
        'U' =>
            words := sceneitems(sys, row, "|", 4);
            if (!fromframe && int words[1] == slot && int words[2] == profile) {
                source = words[3];
            }
        * =>
            if (local && row[0] == kind && len row > 4 && row[2:4] == "1|") {
                source = row[4:];
                fromframe = 1;
            }
        }
    }
    return (serial, linkage, source);
}

# EN: Replace metadata in place, preserving the original cover even for bitmap scenes.
# RU: Заменить метаданные на месте, сохранив обложку в том числе для растровых сцен.
sceneclipreplace(doc: ref Document, slot, serial, profile: int, before, after: string): (string, string)
{
    (identity, nil, source) := sceneclipscript(doc, slot, profile);
    if (identity <= 0 || identity != serial || source != before ||
        (after != "~" && !sceneaction(after))) {
        return ("", "");
    }
    if (before == after) {
        return (doc.project, doc.scene);
    }
    sys := load Sys Sys->PATH;
    (unused, rows) := sys->tokenize(doc.scene, "\n");
    result := clipvariantrows(sys, rows, slot, profile, before, after);
    return (withclipmetadata(doc, result), result);
}

# EN: Replace checked scene rows while preserving the original SVG cover byte for byte.
# RU: Заменить проверенные строки сцены, сохранив обложку SVG без изменений.
withclipmetadata(doc: ref Document, result: string): string
{
    project := doc.project;
    cover := ref Reader(project, 0, 0);
    if (len project != 0 && project[0] == 16rfeff) {
        cover.at++;
    }
    (name, attrs, short) := tag(cover);
    if (name == "?xml" && short) {
        (name, attrs, short) = tag(cover);
    }
    if (cover.bad || name != "svg" || short) {
        return "";
    }
    (name, attrs, short) = tag(cover);
    while (!cover.bad && name == "defs" && !short && len attrs == 0) {
        if (paintdefinition(cover) == nil) {
            return "";
        }
        (name, attrs, short) = tag(cover);
    }
    if (cover.bad || name != "metadata" || short) {
        return "";
    }
    first := cover.at+1;
    last := first+len doc.scene;
    closing := "</metadata>\n";
    if (last+len closing > len project || project[first:last] != doc.scene ||
        project[last:last+len closing] != closing) {
        return "";
    }
    if (len project + len result - len doc.scene > MaxSVG) {
        return "";
    }
    # Validate just the rewritten element. The existing drawing after it can contain a large embedded cover.
    # Проверить изменённый элемент отдельно. Существующий рисунок после него может содержать большую обложку.
    prefix := project[:first] + result;
    (valid, checked) := readscene(ref Reader(prefix + closing, cover.at, 0), attrs, scenepaths(doc));
    if (!valid || checked != result) {
        return "";
    }
    candidate := prefix + project[last:];
    if (len array of byte candidate > MaxSVG) {
        return "";
    }
    return candidate;
}

# EN: Map a bound dialect to the compatible timeline row.
# RU: Сопоставить диалект редактора со строкой таймлайна.
clipframekind(profile: int): int
{
    if (profile == 1) {
        return 'I';
    }
    if (profile == 3) {
        return 'J';
    }
    return 'S';
}


# EN: Update a static variant or canonicalize a timeline's first frame.
# RU: Обновить статический вариант или привести первый кадр таймлайна к строке кадра.
clipvariantrows(sys: Sys, rows: list of string, slot, profile: int, before, after: string): string
{
    result := "";
    variant := "U|" + string slot + "|" + string profile + "|";
    static := "C|" + string slot + "|";
    timeline := "T|" + string slot + "|";
    kind := clipframekind(profile);
    first := "x|1|";
    first[0] = kind;
    local := 0;
    inserted := 0;
    timelinefound := 0;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (len row > len timeline && row[:len timeline] == timeline) {
            local = 1;
            timelinefound = 1;
        } else if (local && (row[0] == kind || row[0] == 'L' || row[0] == 'E')) {
            if (!inserted && after != "~") {
                result += first + after + "\n";
            }
            inserted = 1;
            if (len row > 4 && row[:4] == first) {
                continue;
            }
            if (row[0] == 'E') {
                local = 0;
            }
        } else if (len row > len static && row[:len static] == static) {
            if (profile == 2) {
                words := sceneitems(sys, row, "|", 7);
                row = row[:len row-len words[6]] + after;
            } else if (before == "~" && after != "~") {
                row += "\n" + variant + after;
            }
        } else if (len row > len variant && row[:len variant] == variant) {
            if (!timelinefound && after != "~") {
                result += variant + after + "\n";
            }
            continue;
        }
        result += row + "\n";
    }
    return result;
}

# EN: Write the selected standalone SVG path as a clip with local coordinates.
# RU: Записать выбранный контур обычного SVG как клип с локальными координатами.
sceneclipmake(doc: ref Document, x, y: int): (string, string, int)
{
    if (doc.project != "" || len doc.points != 0 || len doc.chain != 0 ||
        x < 0 || x > 1000 || y < 0 || y > 600) {
        return ("", "", 0);
    }
    selected := -1;
    for (i := len doc.shapes-1; i >= 0; i--) {
        path := doc.shapes[i];
        radius := real path.width / 2.0 + 1.0;
        (distance, inside) := editquery(nil, path, x, y, radius);
        if (inside || distance <= radius*radius) {
            selected = i;
            break;
        }
    }
    (project, rows, slot, nil) := sceneclipindex(doc, selected);
    return (project, rows, slot);
}


# EN: Convert a checked standalone path by index, without repeating a hit-test.
# RU: Преобразовать проверенный плоский контур по индексу, без повторного поиска под мышью.
sceneclipindex(doc: ref Document, selected: int): (string, string, int, string)
{
    if (doc.project != "" || len doc.points || len doc.chain || selected < 0 || selected >= len doc.shapes) {
        return ("", "", 0, "");
    }
    sys := load Sys Sys->PATH;
    art := doc.shapes[selected];
    (left, top, right, bottom) := editbounds(art);
    if (left == right) {
        right++;
    }
    if (top == bottom) {
        bottom++;
    }
    local := scrubtransform(art, SvgMatrix(1.0, 0.0, 0.0, 1.0, real -left, real -top), "");
    rows := "M|12|1\nG|1|ClipArt|1\nA|0|" + clipstyle(sys, local) + "\nC|1|1|clip_1|" +
        string (right-left) + "|" + string (bottom-top) + "|~\nL|Artwork|1\nK|1\n";
    location := "";
    for (i := 0; i < len doc.shapes; i++) {
        art = doc.shapes[i];
        name := art.objectid;
        if (name == "") {
            name = "~";
        }
        if (i == selected) {
            quad := sys->sprint("M %d %d L %d %d L %d %d L %d %d Z",
                left, top, right, top, right, bottom, left, bottom);
            (nil, fields) := sys->tokenize(name + "|1|0|0|1|~|" + quad, "|");
            location = placementcode("Artwork", 1, i, fields);
            rows += "P|" + name + "|1|0|0|1|~|" + quad + "\n";
        } else {
            rows += "P|" + name + "|0|" + clipstyle(sys, art) + "\n";
        }
    }
    cover := svg(doc);
    for (at := 0; at < len cover && cover[at] != '\n'; at++) {
    }
    if (at == len cover) {
        return ("", "", 0, "");
    }
    opening := "  <metadata id=\"" + SceneId + "\">\n";
    project := cover[:at+1] + opening + rows + "</metadata>\n" + cover[at+1:];
    if (len array of byte project > MaxSVG) {
        return ("", "", 0, "");
    }
    # Check the inserted element. The unchanged cover was serialized from this owner.
    # Проверить вставленный элемент. Обложка сериализована из проверенного документа.
    (valid, checked) := readscene(ref Reader(project, at+len opening, 0), array[] of {"id", SceneId}, scenepaths(doc));
    if (!valid || checked != rows) {
        return ("", "", 0, "");
    }
    return (project, rows, 1, location);
}

# EN: Preserve the path's join marks, gradient and independent fill/stroke paint.
# RU: Сохранить соединения, градиент и раздельное оформление заливки и штриха.
clipstyle(sys: Sys, art: ref Shape): string
{
    style := "~";
    if (len art.joins == len art.nodes) {
        style = "";
        for (i := 0; i < len art.joins; i++) {
            style[len style] = '0'+art.joins[i];
        }
    }
    if (len art.paint == 4) {
        style += sys->sprint(":%d,%d,%d,%d", art.paint[0], art.paint[1], art.paint[2], art.paint[3]);
    }
    geometry := svggeometry(art);
    return sys->sprint("%d|%d|%d|%s|%s", art.color, art.width, art.fill, style, geometry[:len geometry-1]);
}


# EN: Use the same lossless path encoding as clip creation without replacing any shape.
# RU: Сохранить контуры как при создании клипа, не заменяя ни одной фигуры.
flatrows(doc: ref Document): string
{
    if (doc.project != "" || len doc.points || len doc.chain) {
        return "";
    }
    sys := load Sys Sys->PATH;
    rows := "";
    for (i := 0; i < len doc.shapes; i++) {
        art := doc.shapes[i];
        name := art.objectid;
        if (name == "") {
            name = "~";
        }
        rows += "P|" + name + "|0|" + clipstyle(sys, art) + "\n";
    }
    return "K|1\n" + rows;
}
