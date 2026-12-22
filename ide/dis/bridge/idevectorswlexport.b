# Copyright (c) 2026 bhgv
# EN: Prepare a checked vector scene for the stock SWLP1 linker.
# RU: Подготовить проверенную векторную сцену для штатного линкера SWLP1.


# EN: Own the ordered stock linker definitions and the next unique direct shape ID.
# RU: Владеть определениями штатного линкера и следующим свободным ID контура.
ScenePlan: adt {
    assets: array of ref ScrubAsset; # Existing ordered library resolved by slot / определения библиотеки по слотам.
    definitions: list of string;   # Completed SWL records in reverse order / записи SWL в обратном порядке.
    next: int;                     # Fresh direct shape ID above the slot range / очередной ID выше диапазона слоёв.
    as3: int;                      # Plan a SWF 9 project / план проекта SWF 9.
};


# EN: Retain the source shapes of an authored key while the next key is read.
# RU: Удерживать исходные контуры заданного ключа при чтении соседнего ключа.
PlanKey: adt {
    frame: int;              # Exact one-based frame / номер кадра.
    flags: int;              # Tween and stop flags / флаги интерполяции и остановки.
    shapes: list of string;  # Placement rows in reverse order / строки размещения в обратном порядке.
};

# EN: Build a frozen plan and preserve each MovieClip as a separate timeline.
# RU: Собрать неизменяемый план, сохраняя самостоятельный таймлайн каждого MovieClip.
sceneplan(doc: ref Document, as3: int): (string, string)
{
    if (doc == nil || doc.scene == "") {
        return ("", "Open an SVG timeline before exporting a scene.");
    }
    sys := load Sys Sys->PATH;
    (unused, rows) := sys->tokenize(doc.scene, "\n");
    (valid, root, assets) := scrubassets(sys, rows);
    if (!valid) {
        return ("", "This scene could not be represented by the native SWF plan.");
    }
    plan := ref ScenePlan(assets, nil, 2*SceneSlots + 1, as3);
    (groupactions, initialactions, classes) := swlclipactions(sys, rows);
    linkage := "";
    links := 0;
    fps := 12;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'M') {
            (unused, timing) := sys->tokenize(row[2:], "|");
            fps = int hd timing;
        } else if (row[0] == 'B') {
            fields := sceneitems(sys, row, "|", 7);
            id := int fields[1];
            asset := assets[id-1];
            number := string (SceneSlots + id);
            plan.definitions = ("J " + number + " " + asset.bitmap + "\nB " + string id + " " +
                number + " " + string asset.width + " " + string asset.height + "\n") :: plan.definitions;
        } else if (row[0] == 'G') {
            fields := sceneitems(sys, row, "|", 4);
            id := int fields[1];
            body := assets[id-1].rows;
            if (!as3 && groupactions[id-1] != "") {
                body = ("S|1|" + groupactions[id-1]) :: body;
            }
            (frames, timeline, marks, problem) := swltimeline(sys, plan, body, 1, initialactions[id-1]);
            if (problem != "") {
                return ("", problem);
            }
            swlclipdefinition(plan, id, frames, timeline, classes[id-1], marks);
        } else if (row[0] == 'C') {
            fields := sceneitems(sys, row, "|", 7);
            linkage += " " + fields[1] + " " + fields[3];
            links++;
        } else if (row[0] == 'V') {
            (unused, fields) := sys->tokenize(row[2:], "|");
            id := int hd fields;
            plan.definitions = swlshape(id, assets[id-1].art) :: plan.definitions;
        } else if (row[0] == 'T') {
            fields := sceneitems(sys, row, "|", 7);
            id := int fields[1];
            clip := assets[id-1];
            (frames, timeline, marks, problem) := swltimeline(sys, plan, clip.rows, clip.extent, initialactions[id-1]);
            if (problem != "") {
                return ("", problem);
            }
            swlclipdefinition(plan, id, frames, timeline, classes[id-1], marks);
            linkage += " " + string id + " " + fields[4];
            links++;
            while (rows != nil && (hd rows)[0] != 'E') {
                rows = tl rows;
            }
        }
    }
    (frames, timeline, marks, problem) := swltimeline(sys, plan, root, 1, "");
    if (problem != "") {
        return ("", problem);
    }
    result := "SWLP1 " + string fps + " " + string frames + "\n";
    if (marks != "~") {
        result += "Z " + marks + "\n";
    }
    for (records := scrubrows(plan.definitions); records != nil; records = tl records) {
        result += hd records;
    }
    if (!as3 && links != 0) {
        result += "X " + string links + linkage + "\n";
    }
    return (result + timeline, "");
}


# EN: Index the three source profiles by checked definition.
# RU: Индексировать три профиля исходников по проверенным определениям.
swlclipactions(sys: Sys, rows: list of string): (array of string, array of string, array of string)
{
    actions := array[SceneSlots] of string;
    initial := array[SceneSlots] of string;
    classes := array[SceneSlots] of string;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (row[0] == 'C') {
            fields := sceneitems(sys, row, "|", 7);
            if (fields[6] != "~") {
                actions[int fields[1]-1] = fields[6];
            }
        } else if (row[0] == 'U') {
            fields := sceneitems(sys, row, "|", 4);
            if (fields[2] == "1") {
                initial[int fields[1]-1] = "A @1 " + fields[3] + "\n";
            } else {
                classes[int fields[1]-1] = fields[3];
            }
        }
    }
    return (actions, initial, classes);
}


# EN: Append a sprite, followed by its optional class name and copied AS3 body.
# RU: Добавить спрайт с необязательным именем класса и копией тела AS3.
swlclipdefinition(plan: ref ScenePlan, id, frames: int, timeline, source, marks: string)
{
    if (plan.as3 && (source != "" || marks != "~")) {
        if (source == "") {
            source = "~";
        }
        timeline += "Y VectorClip" + string id + " " + source + " " + marks + "\n";
    }
    plan.definitions = ("T " + string id + " " + string frames + "\n" + timeline) :: plan.definitions;
}


# EN: Build one timeline with distinct depths for each layer and sampled key spans.
# Keep labels, stops and frozen frame source for the ordinary compiler.
# RU: Собрать таймлайн с отдельными глубинами слоёв и вычисленными интервалами.
# Сохранить метки, остановки и исходники кадров для штатного компилятора.
swltimeline(sys: Sys, plan: ref ScenePlan, rows: list of string, extent: int, initial: string): (int, string, string, string)
{
    actions := array[SceneFrames+1] of string;
    labels := array[SceneFrames+1] of string;
    # EN: Untouched frames must never inherit bytes from another timeline's flags.
    # RU: Кадры без явной остановки не должны получать флаги другого таймлайна.
    stops := array[SceneFrames+1] of {* => 0};
    scripts := array[SceneFrames+1] of string;
    if (!plan.as3) {
        scripts[1] = initial; # An authored AS2 first frame takes precedence when encountered.
    }
    before, current: ref PlanKey;
    visible := 0;
    frame := 0;
    layer := -1;
    count := 0;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        (fields, words) := sys->tokenize(row[2:], "|");
        case row[0] {
        'L' =>
            if (!swltweenplan(sys, plan, before, current, actions, layer)) {
                return (0, "", "~", "The sampled keys exceeded the SWF character limit.");
            }
            before = current = nil;
            layer++;
            visible = hd tl words == "1";
            count = 0;
        'K' =>
            frame = int hd words;
            if (frame > extent) {
                extent = frame;
            }
            if (!swltweenplan(sys, plan, before, current, actions, layer)) {
                return (0, "", "~", "The sampled keys exceeded the SWF character limit.");
            }
            before = current;
            flags := 0;
            if (fields == 2) {
                flags = int hd tl words;
            }
            current = ref PlanKey(frame, flags, nil);
            if (visible) {
                if ((flags & 2) != 0) {
                    stops[frame] = 1;
                }
                for (i := 1; i <= count; i++) {
                    actions[frame] += "D " + string (layer*MaxShapes + i) + "\n";
                }
            }
            count = 0;
        'P' =>
            if (visible) {
                if (fields == 8) {
                    destination := int hd tl tl tl tl tl tl tl words;
                    if (destination > extent) {
                        extent = destination;
                    }
                }
                (placed, record) := swlplacement(sys, plan, words, layer*MaxShapes + ++count);
                if (!placed) {
                    return (0, "", "~", "Could not plan a vector placement.");
                }
                actions[frame] += record;
                current.shapes = row[2:] :: current.shapes;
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
            scriptframe := int hd words;
            if (!plan.as3) {
                scripts[scriptframe] = "A @" + hd tl words + "\n";
            }
            if (scriptframe > extent) {
                extent = scriptframe;
            }
        }
    }
    if (!swltweenplan(sys, plan, before, current, actions, layer)) {
        return (0, "", "~", "The sampled keys exceeded the SWF character limit.");
    }
    timeline := "";
    marks := "";
    for (frame = 1; frame <= extent; frame++) {
        timeline += labels[frame] + actions[frame] + scripts[frame];
        if (stops[frame]) {
            if (plan.as3) {
                marks += string frame + ",";
            } else {
                timeline += "A 0700\n";
            }
        }
        timeline += "F\n";
    }
    if (marks == "") {
        marks = "~";
    } else {
        marks = marks[:len marks-1];
    }
    return (extent, timeline + "E\n", marks, "");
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
        matrix = swlmatrix(sys, scrubmatrix(asset, quad));
    }
    if (len body > 5) {
        destination := int hd tl tl tl tl tl body;
        parents := 0;
        if (len body == 7) {
            scope := hd tl tl tl tl tl tl body;
            if (scope == "R") {
                parents = -1;
            } else {
                parents = int scope;
            }
        }
        if (plan.next > 65535) {
            return (0, "");
        }
        button := plan.next++;
        definition := "H " + string button + " " + string id + " " + string destination + " " +
            string parents + "\n";
        if (plan.as3) {
            definition = "T " + string button + " 1\nP " + string id + " 1 1 0 0 1 0 0 ~\nF\nE\n" +
                "Y VectorButton" + string button + " ~ ~ " + string destination + " " + string parents + "\n";
        }
        plan.definitions = definition :: plan.definitions;
        id = button;
    }
    return (1, "P " + string id + " " + string depth + " " + matrix + " " + name + "\n");
}


# EN: Format the stock linker's six finite affine coefficients.
# RU: Записать шесть конечных аффинных коэффициентов штатного линкера.
swlmatrix(sys: Sys, m: SvgMatrix): string
{
    return sys->sprint("%.10g %.10g %.10g %.10g %.10g %.10g", m.a, m.b, m.c, m.d, m.x, m.y);
}


# EN: Sample corresponding shapes between adjacent authored keys.
# RU: Вычислить соответствующие контуры между соседними заданными ключами.
swltweenplan(sys: Sys, plan: ref ScenePlan, before, after: ref PlanKey, actions: array of string, layer: int): int
{
    if (before == nil || after == nil || (before.flags & 5) == 0 || after.frame - before.frame < 2) {
        return 1;
    }
    left := scrubrows(before.shapes);
    right := scrubrows(after.shapes);
    positional := len left == len right;
    index := 0;
    for (; left != nil; left = tl left) {
        (unused, fields) := sys->tokenize(hd left, "|");
        match := tweenmatch(sys, fields, right, index, positional);
        depth := layer*MaxShapes + ++index;
        if (match != nil) {
            if (!swltweenitem(sys, plan, fields, match, actions, before, after.frame, depth)) {
                return 0;
            }
        }
    }
    return 1;
}


# EN: Keep an instance's character on motion frames or replace one sampled vector shape.
# RU: Сохранять ресурс экземпляра на кадрах движения или заменять вычисленный контур.
swltweenitem(sys: Sys, plan: ref ScenePlan, left, right: list of string, actions: array of string,
    before: ref PlanKey, end, depth: int): int
{
    slot := int hd tl left;
    if (slot != 0 && (before.flags & 1) != 0) {
        asset := plan.assets[slot-1];
        reader := ref Reader("", 0, 0);
        firstquad := pathdata(hd tl tl tl tl tl tl left, reader);
        lastquad := pathdata(hd tl tl tl tl tl tl right, reader);
        if (asset == nil || reader.bad || !scenequad(firstquad) || !scenequad(lastquad)) {
            return 0;
        }
        for (frame := before.frame + 1; frame < end; frame++) {
            phase := real (frame - before.frame) / real (end - before.frame);
            matrix := scrubmatrix(asset, tweenplacement(firstquad, lastquad, phase));
            actions[frame] += "P 0 " + string depth + " " + swlmatrix(sys, matrix) + " ~\n";
        }
    } else if (slot == 0 && (before.flags & 4) != 0) {
        firstshape := scrubshape(sys, "", tl tl left);
        lastshape := scrubshape(sys, "", tl tl right);
        if (firstshape == nil || lastshape == nil) {
            return 0;
        }
        for (frame := before.frame + 1; frame < end; frame++) {
            phase := real (frame - before.frame) / real (end - before.frame);
            art := tweenshape(firstshape, lastshape, phase);
            if (art != firstshape) {
                if (plan.next > 65535) {
                    return 0;
                }
                id := plan.next++;
                plan.definitions = swlshape(id, art) :: plan.definitions;
                actions[frame] += "D " + string depth + "\nP " + string id + " " + string depth +
                    " 1 0 0 1 0 0 " + hd left + "\n";
            }
        }
    }
    return 1;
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
    nodes := swlfillpath(shape);
    for (i := 0; i < len nodes; i++) {
        node := nodes[i];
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


# EN: Convert compound unoutlined SVG fills to disjoint SWF boundaries.
# Keep genuine holes. Never replace the borrowed editable path.
# RU: Преобразовать составную заливку SVG без обводки в неперекрывающиеся границы SWF.
# Сохранить настоящие отверстия и не заменять заимствованный редактируемый контур.
swlfillpath(shape: ref Shape): array of Node
{
    nodes := shape.nodes;
    if (!shape.fill || shape.width != 0) {
        return nodes;
    }
    for (i := 1; i < len nodes; i++) {
        if (nodes[i].verb == Move) {
            boundary := cutpaths(array[] of {CutResult(nodes, shape.joins)}, CutUnion, nil);
            if (boundary != nil && len boundary.nodes != 0) {
                return boundary.nodes;
            }
            return nodes;
        }
    }
    return nodes;
}
