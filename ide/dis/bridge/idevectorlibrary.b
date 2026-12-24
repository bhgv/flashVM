# Copyright (c) 2026 bhgv
# EN: Read and merge detached MovieClip timeline and key artwork drafts.
# RU: Читать и объединять отдельные черновики таймлайнов и графики ключей MovieClip.

# EN: Copy catalog headers. Skip the encoded bitmap data without allocating copies.
# RU: Скопировать заголовки каталога, пропуская кодированные растры без копирования.
scenelibrary(doc: ref Document): string
{
    sys := load Sys Sys->PATH;
    catalog := "";
    bitmaps := "";
    (nil, rows) := sys->tokenize(doc.scene, "\n");
    child := 0;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'L' && !child) {
            break;
        }
        if (row[0] == 'B') {
            bar := 2;
            for (field := 0; field < 2; field++) {
                while (row[bar++] != '|') {
                }
            }
            bitmaps += row[:bar-1] + "\n";
        } else if (row[0] == 'C' || row[0] == 'T') {
            words := sceneitems(sys, row, "|", 7);
            linkage := 3;
            if (row[0] == 'T') {
                linkage = 4;
                child = 1;
            }
            catalog += words[0] + "|" + words[1] + "|" + words[linkage] + "\n";
        } else if (row[0] == 'E') {
            child = 0;
        }
    }
    return catalog + bitmaps;
}

# EN: Find the first root track, skipping ordered child definitions.
# RU: Найти первую корневую дорожку, пропуская определения дочерних символов.
rootlayerstart(rows: string): int
{
    child := 0;
    for (at := 0; at < len rows; at = librarylineend(rows, at)) {
        case rows[at] {
        'T' =>
            child = 1;
        'E' =>
            child = 0;
        'L' =>
            if (!child) {
                return at;
            }
        }
    }
    return -1;
}

# EN: Return the first offset after a row, including a final LF if present.
# RU: Вернуть позицию после строки, включая заключительный LF при наличии.
librarylineend(rows: string, at: int): int
{
    while (at < len rows && rows[at++] != '\n') {
    }
    return at;
}

# EN: Retain the immutable prefix and exact child body offsets. Static clips are previewed in place.
# RU: Сохранить неизменяемый префикс и точные границы тела. Статические клипы доступны для просмотра.
libraryclip(sys: Sys, rows: string, slot: int): (string, string, int, int, int)
{
    definitions := "";
    child := 0;
    for (at := 0; at < len rows;) {
        end := librarylineend(rows, at);
        code := rows[at];
        if (code == 'C' || code == 'T') {
            words := sceneitems(sys, rows[at:end-1], "|", 7);
            if (int words[1] == slot) {
                if (code == 'C') {
                    w := words[4];
                    h := words[5];
                    preview := "M|12|1\n" + definitions + rows[at:end] + "L|Artwork|1\nK|1\nP|~|" +
                        words[1] + "|0|0|1|~|M 0 0 L " + w + " 0 L " + w + " " + h + " L 0 " + h + " Z\n";
                    return (words[3], preview, 0, 0, 3);
                }
                last := end;
                while (last < len rows && rows[last] != 'E') {
                    last = librarylineend(rows, last);
                }
                prefix := end;
                while (rows[prefix] != 'L') {
                    prefix = librarylineend(rows, prefix);
                }
                return (words[4], rows[end:prefix] + definitions, prefix, last, 1);
            }
            if (code == 'T') {
                child = 1;
            }
        }
        if (child || code == 'V' || code == 'B' || code == 'G' || code == 'A' || code == 'C' || code == 'U') {
            definitions += rows[at:end];
        }
        if (code == 'E') {
            child = 0;
        }
        if (code == 'L' && !child) {
            break;
        }
        at = end;
    }
    return ("", "", 0, 0, 0);
}

# EN: Build a checked vector cover for a standalone timeline.
# RU: Собрать проверенную векторную обложку отдельного таймлайна.
librarycover(sys: Sys, rows: string): string
{
    reader := ref Reader("", 0, 0);
    if (!scenevalid(sys, rows, reader, nil)) {
        return "";
    }
    cover := libraryimage(rows);
    if (cover == "") {
        return "";
    }
    return scenewithcover(rows, cover);
}


# EN: Validate a complete SVG. Keep the scene authoritative if repeated cover images exceed its budget.
# RU: Проверить полный SVG. Если копии растров обложки превышают бюджет, сохранить данные сцены.
scenewithcover(rows, cover: string): string
{
    metadata := "  <metadata id=\"" + SceneId + "\">\n" + rows + "</metadata>\n";
    if (len cover + len metadata > MaxSVG) {
        cover = svg(create());
    }
    first := librarylineend(cover, 0);
    result := cover[:first] + metadata + cover[first:];
    (status, nil) := parse(result);
    if (status != Ok) {
        return "";
    }
    return result;
}


# EN: Project isolated first-frame artwork through an ordinary SVG document.
# RU: Показать изолированную графику первого кадра средствами обычного SVG.
libraryimage(rows: string): string
{
    page := create();
    page.scene = rows;
    (extent, nil, art) := mixedexposure(page, 1);
    if (!extent) {
        return "";
    }
    page.shapes = art;
    return svg(page);
}

# EN: Copy one checked definition into a separate timeline or static preview.
# RU: Скопировать проверенное определение в отдельный таймлайн или просмотр.
librarydraft(doc: ref Document, slot: int): (string, string, int)
{
    sys := load Sys Sys->PATH;
    (name, prefix, first, last, mode) := libraryclip(sys, doc.scene, slot);
    if (!mode) {
        return ("", "", 0);
    }
    if (mode == 1) {
        (rate, nil, nil) := movietiming(doc.scene);
        (nil, minimum, after) := movietiming(prefix);
        prefix = timingrow(rate, minimum, after != 0) + prefix[after:];
    }
    rows := prefix + doc.scene[first:last];
    if (mode == 1) {
        rows = libraryframevariants(doc, slot, rows);
    }
    return (name, librarycover(sys, rows), mode);
}


# EN: Present legacy clip variants as frame one when opening or comparing a draft.
# RU: Показать старые варианты клипа как первый кадр при открытии или сравнении.
libraryframevariants(doc: ref Document, slot: int, rows: string): string
{
    for (profile := 1; profile <= 3; profile += 2) {
        (nil, nil, source) := sceneclipscript(doc, slot, profile);
        if (source != "~") {
            rows = moviesplice(rows, 1, clipframekind(profile), source);
        }
    }
    return rows;
}


# EN: Remove the replaced legacy variants once their timeline owns the first frame.
# RU: Удалить заменённые старые варианты, после того как первый кадр перешёл таймлайну.
librarydropvariants(sys: Sys, rows: string, slot: int): string
{
    prefix := "U|" + string slot + "|";
    (unused, lines) := sys->tokenize(rows, "\n");
    retained := "";
    for (; lines != nil; lines = tl lines) {
        row := hd lines;
        if (len row <= len prefix || row[:len prefix] != prefix) {
            retained += row + "\n";
        }
    }
    return retained;
}


# EN: Merge the draft layers, duration, labels and frame scripts into slot of doc. Refuse changed
# dependencies or rate. Return the checked project and rows or two empty strings.
# RU: Объединить слои, длину, метки и скрипты кадров черновика со слотом документа. Отклонить правку
# зависимостей или частоты. Вернуть проект и строки либо две пустые строки.
librarycommit(doc: ref Document, slot: int, source: string): (string, string)
{
    sys := load Sys Sys->PATH;
    (nil, prefix, first, last, mode) := libraryclip(sys, doc.scene, slot);
    if (mode != 1) {
        return ("", "");
    }
    (status, draft) := parse(source);
    if (status != Ok || draft.scene == "") {
        return ("", "");
    }
    (inherited, nil, nil) := movietiming(doc.scene);
    (nil, original, oldstart) := movietiming(prefix);
    (rate, minimum, newstart) := movietiming(draft.scene);
    oldend := movieheader(prefix, oldstart);
    newend := movieheader(draft.scene, newstart);
    layer := rootlayerstart(draft.scene);
    if (rate != inherited || layer < newend ||
        draft.scene[newend:layer] != prefix[oldend:]) {
        return ("", "");
    }
    first -= oldend;
    header := prefix[:oldstart];
    if (minimum != original) {
        header = timingrow(SceneDefaultFps, minimum, 0);
    }
    body := header + draft.scene[newstart:newend] + draft.scene[layer:];
    if (body[len body-1] != '\n') {
        body += "\n";
    }
    if (body == libraryframevariants(doc, slot, doc.scene[first:last])) {
        return (doc.project, doc.scene);
    }
    rows := librarydropvariants(sys, doc.scene[:first] + body + doc.scene[last:], slot);
    return libraryproject(sys, doc, rows);
}

# EN: Copy the checked revised metadata, refreshing the cover only when its art changes.
# RU: Скопировать проверенные метаданные и обновить обложку при изменении рисунка.
libraryproject(sys: Sys, doc: ref Document, rows: string): (string, string)
{
    project := withclipmetadata(doc, rows);
    if (project == "" || libraryimage(rows) != libraryimage(doc.scene)) {
        cover := librarycover(sys, rows);
        if (cover != "") {
            project = cover;
        }
    }
    if (project == "") {
        return ("", "");
    }
    return (project, rows);
}

# EN: Keep the original row's suffix when its direct path was edited.
# RU: Сохранить дополнительные поля исходной строки при правке её контура.
KeyArtwork: adt {
    art: array of ref Shape;
    name, pivot, suffix: array of string;
    count: int;
};

# EN: Give each direct path a temporary identity and keep authored placement metadata.
# RU: Выдать временному контуру идентификатор и сохранить метаданные размещения.
keyartparts(sys: Sys, rows: string): ref KeyArtwork
{
    key := ref KeyArtwork(array[MaxShapes] of ref Shape, array[MaxShapes] of string,
        array[MaxShapes] of string, array[MaxShapes] of string, 0);
    (unused, lines) := sys->tokenize(rows, "\n");
    for (; lines != nil; lines = tl lines) {
        row := hd lines;
        (n, fields) := sys->tokenize(row, "|");
        if (n < 8 || n > 10 || hd fields != "P") {
            return nil;
        }
        name := hd tl fields;
        fields = tl tl fields;
        if (hd fields != "0") {
            continue;
        }
        fields = tl fields;
        appearance := hd tl tl tl fields;
        art := scrubshape(sys, "KeyPath" + string (key.count+1), fields, nil);
        if (art == nil || key.count == MaxShapes) {
            return nil;
        }
        joins := 0;
        while (joins < len appearance && appearance[joins] >= '0' && appearance[joins] <= '2') {
            joins++;
        }
        if (joins == len art.nodes) {
            art.joins = array[joins] of int;
            for (i := 0; i < joins; i++) {
                art.joins[i] = appearance[i]-'0';
            }
        }
        while (joins < len appearance && appearance[joins] != ';') {
            joins++;
        }
        i := key.count++;
        key.art[i] = art;
        key.name[i] = name;
        key.pivot[i] = appearance[joins:];
        trailing := tl tl tl tl tl fields;
        for (; trailing != nil; trailing = tl trailing) {
            key.suffix[i] += "|" + hd trailing;
        }
    }
    return key;
}

# EN: Copy one checked key's editable contours into an ordinary SVG.
# RU: Скопировать редактируемые контуры проверенного ключа в обычный SVG.
keyartdraft(rows: string): string
{
    sys := load Sys Sys->PATH;
    key := keyartparts(sys, rows);
    if (key == nil) {
        return "";
    }
    draft := create();
    draft.shapes = key.art[:key.count];
    result := svg(draft);
    (status, nil) := parse(result);
    if (status != Ok) {
        return "";
    }
    return result;
}

# EN: Reinsert direct paths at their original positions among library instances.
# RU: Вернуть прямые контуры на прежние позиции среди экземпляров библиотеки.
keyartcommit(rows, source: string): (int, string)
{
    sys := load Sys Sys->PATH;
    key := keyartparts(sys, rows);
    (status, draft) := parse(source);
    if (key == nil || status != Ok || draft.scene != "") {
        return (0, "");
    }
    replacement := array[key.count] of string;
    appended := "";
    for (i := 0; i < len draft.shapes; i++) {
        art := draft.shapes[i];
        if (art.objectid == "") {
            appended += "P|~|0|" + clipstyle(sys, art) + "\n";
        } else {
            if (len art.objectid < 8) {
                return (0, "");
            }
            j := int art.objectid[7:]-1;
            if (j < 0 || j >= key.count || art.objectid != key.art[j].objectid) {
                return (0, "");
            }
            style := clipstyle(sys, art);
            (nil, fields) := sys->tokenize(style, "|");
            geometry := hd tl tl tl tl fields;
            offset := len style-len geometry-1;
            replacement[j] = "P|" + key.name[j] + "|0|" + style[:offset] + key.pivot[j] +
                style[offset:] + key.suffix[j] + "\n";
        }
    }
    result := "";
    index := 0;
    for (at := 0; at < len rows;) {
        end := librarylineend(rows, at);
        row := rows[at:end];
        (nil, fields) := sys->tokenize(row, "|");
        if (hd tl tl fields == "0") {
            result += replacement[index++];
        } else {
            result += row;
            if (row[len row-1] != '\n') {
                result += "\n";
            }
        }
        at = end;
    }
    return (1, result + appended);
}

# EN: Find a static clip's linked group and convert its children to ordinary key rows.
# RU: Найти группу статического клипа и преобразовать её потомков в строки ключа.
staticartrows(sys: Sys, doc: ref Document, slot: int): (string, string, string, int, int)
{
    group := "G|" + string slot + "|";
    linkage := "C|" + string slot + "|";
    label := "";
    layer := "";
    key := "";
    first := 0;
    last := 0;
    rows := doc.scene;
    for (at := 0; at < len rows;) {
        end := librarylineend(rows, at);
        if (end-at > len group && rows[at:at+len group] == group) {
            words := sceneitems(sys, rows[at:end-1], "|", 4);
            first = at;
            layer = words[2];
            at = end;
            for (i := 0; i < int words[3]; i++) {
                end = librarylineend(rows, at);
                (count, fields) := sys->tokenize(rows[at:end-1], "|");
                path := rows[at+2:end-1];
                name := "~";
                if (count == 8) {
                    for (j := 1; j < count; j++) {
                        fields = tl fields;
                    }
                    name = hd fields;
                    path = path[:len path-len name-1];
                }
                key += "P|" + name + "|" + path + "\n";
                at = end;
            }
            last = at;
        } else {
            if (end-at > len linkage && rows[at:at+len linkage] == linkage) {
                words := sceneitems(sys, rows[at:end-1], "|", 7);
                label = words[3];
                break;
            }
            at = end;
        }
    }
    return (label, layer, key, first, last);
}

# EN: Open only the static clip's owned contours in the ordinary SVG editor.
# RU: Открыть в обычном редакторе SVG собственные контуры статического клипа.
staticartdraft(doc: ref Document, slot: int): (string, string)
{
    sys := load Sys Sys->PATH;
    (label, nil, key, nil, nil) := staticartrows(sys, doc, slot);
    if (label == "") {
        return ("", "");
    }
    return (label, keyartdraft(key));
}

# EN: Replace checked group children without changing registration, scripts or references.
# RU: Заменить проверенных потомков группы, сохранив рамку, код и ссылки.
staticartcommit(doc: ref Document, slot: int, source: string): (string, string)
{
    sys := load Sys Sys->PATH;
    (label, group, key, first, last) := staticartrows(sys, doc, slot);
    if (label == "") {
        return ("", "");
    }
    (valid, edited) := keyartcommit(key, source);
    if (!valid) {
        return ("", "");
    }
    if (edited == key) {
        return (doc.project, doc.scene);
    }
    (count, paths) := sys->tokenize(edited, "\n");
    rows := doc.scene[:first] + "G|" + string slot + "|" + group + "|" + string count + "\n";
    for (; paths != nil; paths = tl paths) {
        row := hd paths;
        names := 2;
        while (row[names] != '|') {
            names++;
        }
        rows += "A|" + row[names+1:];
        if (row[2:names] != "~") {
            rows += "|" + row[2:names];
        }
        rows += "\n";
    }
    rows += doc.scene[last:];
    return libraryproject(sys, doc, rows);
}
