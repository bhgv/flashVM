# Copyright (c) 2026 bhgv
# EN: Prepare a checked vector scene for the stock SWLP1 linker.
# RU: Подготовить проверенную векторную сцену для штатного линкера SWLP1.


# EN: Own the ordered stock linker definitions and the next unique direct shape ID.
# RU: Владеть определениями штатного линкера и следующим свободным ID контура.
ScenePlan: adt {
    assets: array of ref ScrubAsset; # Existing ordered library resolved by slot / определения библиотеки по слотам.
    definitions: list of string;   # Completed SWL records in reverse order / записи SWL в обратном порядке.
    next: int;                     # Fresh direct shape ID above the slot range / очередной ID выше диапазона слоёв.
};


# EN: Build a frozen plan and preserve each MovieClip as a separate timeline.
# RU: Собрать неизменяемый план, сохраняя самостоятельный таймлайн каждого MovieClip.
sceneplan(doc: ref Document): (string, string)
{
    if (doc == nil || doc.scene == "") {
        return ("", "Open an SVG timeline before exporting a scene.");
    }
    sys := load Sys Sys->PATH;
    (unused, rows) := sys->tokenize(doc.scene, "\n");
    (valid, root, assets) := scrubassets(sys, rows);
    if (!valid) {
        return ("", "Export currently supports direct paths, vector definitions and held vector MovieClips.");
    }
    plan := ref ScenePlan(assets, nil, SceneSlots + 1);
    linkage := "";
    links := 0;
    fps := 12;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'M') {
            (unused, timing) := sys->tokenize(row[2:], "|");
            fps = int hd timing;
        } else if (row[0] == 'V') {
            (unused, fields) := sys->tokenize(row[2:], "|");
            id := int hd fields;
            plan.definitions = swlshape(id, assets[id-1].art) :: plan.definitions;
        } else if (row[0] == 'T') {
            fields := sceneitems(sys, row, "|", 7);
            id := int fields[1];
            clip := assets[id-1];
            (frames, timeline, problem) := swltimeline(sys, plan, clip.rows, clip.extent);
            if (problem != "") {
                return ("", problem);
            }
            plan.definitions = ("T " + string id + " " + string frames + "\n" + timeline) :: plan.definitions;
            linkage += " " + string id + " " + fields[4];
            links++;
            while (rows != nil && (hd rows)[0] != 'E') {
                rows = tl rows;
            }
        }
    }
    (frames, timeline, problem) := swltimeline(sys, plan, root, 1);
    if (problem != "") {
        return ("", problem);
    }
    result := "SWLP1 " + string fps + " " + string frames + "\n";
    for (records := scrubrows(plan.definitions); records != nil; records = tl records) {
        result += hd records;
    }
    if (links != 0) {
        result += "X " + string links + linkage + "\n";
    }
    return (result + timeline, "");
}


# EN: Build one held timeline with distinct depths for each visible layer.
# Preserve labels and refuse unsupported script/tween records before linking.
# RU: Собрать удерживаемый таймлайн с отдельными глубинами для видимых слоёв.
# Сохранить метки и отклонить неподдерживаемые скрипты или интерполяции до сборки.
swltimeline(sys: Sys, plan: ref ScenePlan, rows: list of string, extent: int): (int, string, string)
{
    actions := array[SceneFrames+1] of string;
    labels := array[SceneFrames+1] of string;
    visible := 0;
    frame := 0;
    layer := -1;
    count := 0;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        (fields, words) := sys->tokenize(row[2:], "|");
        case row[0] {
        'L' =>
            layer++;
            visible = hd tl words == "1";
            count = 0;
        'K' =>
            frame = int hd words;
            if (frame > extent) {
                extent = frame;
            }
            if (fields != 1) {
                return (0, "", "Export currently requires held keys without tween or stop flags.");
            }
            if (visible) {
                for (i := 1; i <= count; i++) {
                    actions[frame] += "D " + string (layer*MaxShapes + i) + "\n";
                }
            }
            count = 0;
        'P' =>
            if (visible) {
                if (fields != 7) {
                    return (0, "", "Export does not yet support linked frame buttons.");
                }
                (placed, record) := swlplacement(sys, plan, words, layer*MaxShapes + ++count);
                if (!placed) {
                    return (0, "", "Could not plan a vector placement.");
                }
                actions[frame] += record;
            }
        'N' =>
            number := int hd words;
            labels[number] = "L " + hd tl words + "\n";
            if (number > extent) {
                extent = number;
            }
        'M' =>
            minimum := int hd tl words;
            if (minimum > extent) {
                extent = minimum;
            }
        'S' =>
            return (0, "", "Export does not yet compile scene frame scripts.");
        }
    }
    timeline := "";
    for (frame = 1; frame <= extent; frame++) {
        timeline += labels[frame] + actions[frame] + "F\n";
    }
    return (extent, timeline + "E\n", "");
}


# EN: Prepare one placement using the scene's stock affine registration.
# RU: Подготовить размещение со штатной аффинной привязкой сцены.
swlplacement(sys: Sys, plan: ref ScenePlan, words: list of string, depth: int): (int, string)
{
    name := hd words;
    id := int hd tl words;
    body := tl tl words;
    matrix := "1 0 0 1 0 0";
    if (id == 0) {
        path := scrubshape(sys, "", body);
        if (path == nil || plan.next > 65535) {
            return (0, "");
        }
        id = plan.next++;
        plan.definitions = swlshape(id, path) :: plan.definitions;
    } else {
        asset := plan.assets[id-1];
        reader := ref Reader("", 0, 0);
        quad := pathdata(hd tl tl tl tl body, reader);
        if (asset == nil || reader.bad || !scenequad(quad)) {
            return (0, "");
        }
        m := scrubmatrix(asset, quad);
        matrix = sys->sprint("%.10g %.10g %.10g %.10g %.10g %.10g", m.a, m.b, m.c, m.d, m.x, m.y);
    }
    return (1, "P " + string id + " " + string depth + " " + matrix + " " + name + "\n");
}


# EN: Write one SWL shape with the native paint and path representation.
# RU: Записать контур SWL со штатным оформлением и представлением пути.
swlshape(id: int, shape: ref Shape): string
{
    fill := -1;
    stroke := -1;
    filla := 255;
    strokea := 255;
    gradient := -1;
    if (shape.fill) {
        fill = shape.color;
    }
    if (shape.width > 0) {
        stroke = shape.color;
    }
    if (shape.paint != nil) {
        stroke = shape.paint[0];
        filla = (shape.paint[1]*255+50)/100;
        strokea = (shape.paint[2]*255+50)/100;
        gradient = shape.paint[3];
    }
    result := "S " + string id + " " + string fill + " " + string filla + " " + string gradient + " " +
        string stroke + " " + string strokea + " " + string shape.width + " ";
    commands := "MLQZC";
    for (i := 0; i < len shape.nodes; i++) {
        node := shape.nodes[i];
        result += commands[node.verb:node.verb+1] + " ";
        if (node.verb == Close) {
            continue;
        }
        if (node.verb == Quadratic || node.verb == Cubic) {
            result += string node.cx + " " + string node.cy + " ";
        }
        if (node.verb == Cubic) {
            result += string node.c2x + " " + string node.c2y + " ";
        }
        result += string node.x + " " + string node.y + " ";
    }
    return result + ";\n";
}
