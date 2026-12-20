# Copyright (c) 2026 bhgv
# EN: Read selection bounds and validate copied AS3 results for one Undo entry.
# RU: Прочитать рамку выделения и принять проверенный результат AS3 за один шаг отмены.


# EN: Return the current hull or a one-based suggested second path for operation.
# RU: Вернуть текущую рамку или предлагаемый номер второго контура от единицы.
geometryfield(doc: ref Document, operation: int): string
{
    source := appearanceowner(doc);
    if (source == nil || source.raster != nil || operation < Bounds || operation > Intersection) {
        return "";
    }
    if (operation == Bounds) {
        (x, y, right, bottom) := pickbounds(doc.edit, source);
        return string x + "," + string y + "," + string (right-x) + "," + string (bottom-y);
    }
    for (i := len doc.shapes-1; i >= 0; i--) {
        other := doc.shapes[i];
        if (i != doc.edit.selected && other.fill && other.raster == nil) {
            return string (i+1);
        }
    }
    return "1";
}


# EN: Decode the AS3 worker's space-separated line runs in bulk. Check each
# decimal by round trip. Fall back to the full grammar for any other syntax.
# RU: Пакетно разобрать линейные участки из AS3. Сверить запись каждого
# числа обратным преобразованием. Для прочих записей использовать общий разбор.
linearcommands(text: string): array of Node
{
    sys := load Sys Sys->PATH;
    if (sys == nil) {
        return nil;
    }
    (size, tokens) := sys->tokenize(text, " ");
    if (size < 6 || size > 3*MaxNodes) {
        return nil;
    }
    capacity := (size + 1) / 2;
    if (capacity > MaxNodes) {
        capacity = MaxNodes;
    }
    nodes := array[capacity] of Node;
    count := 0;
    open := 0;
    drawn := 0;
    while (tokens != nil && count < capacity) {
        op := hd tokens;
        tokens = tl tokens;
        if (op == "Z" && open) {
            nodes[count++] = Node(Close, 0, 0, 0, 0, 0, 0);
            open = 0;
            continue;
        }
        if (tokens == nil || tl tokens == nil || (op != "M" && (op != "L" || !open))) {
            return nil;
        }
        a := hd tokens;
        b := hd tl tokens;
        tokens = tl tl tokens;
        if (len a > 5 || len b > 5) {
            return nil;
        }
        x := int a;
        y := int b;
        if (string x != a || string y != b || !workspacepoint(x, y)) {
            return nil;
        }
        verb := Move;
        if (op == "L") {
            verb = Segment;
            drawn = 1;
        }
        nodes[count++] = Node(verb, x, y, 0, 0, 0, 0);
        open = 1;
    }
    if (tokens != nil || !drawn) {
        return nil;
    }
    return nodes[:count];
}


# EN: Admit the copied AS3 result under the selection/revision fence of the pane.
# Zero mask keeps the original verbs and join modes. Boolean masks use bit i
# for path i and keep the bottom operand's ID, paint and stacking position.
# RU: Принять результат AS3 после проверки выделения и ревизии в окне.
# Нулевая маска сохраняет команды и стыки. Бит i выбирает контур i.
# Сохраняются имя, оформление и позиция нижнего операнда.
applygeometry(doc: ref Document, operation: int, text: string): int
{
    source := appearanceowner(doc);
    if (source == nil || source.raster != nil) {
        return Conflict;
    }
    codec := load Uibridge Uibridge->PATH;
    if (codec == nil || len text < 9 || len text > MaxNodes*40+8 ||
        operation < Bounds || operation > Intersection) {
        return Invalid;
    }
    (valid, mask) := codec->parseword(array of byte text[:8], 0);
    if (!valid || (len doc.shapes < 32 && (mask >> len doc.shapes) != 0)) {
        return Invalid;
    }
    first := doc.edit.selected;
    remaining := len doc.shapes;
    if (operation == Bounds) {
        if (mask != 0) {
            return Invalid;
        }
    } else {
        if (!(mask & (1 << first))) {
            return Invalid;
        }
        for (i := 0; i < len doc.shapes; i++) {
            if (mask & (1 << i)) {
                if (!doc.shapes[i].fill || doc.shapes[i].raster != nil) {
                    return Invalid;
                }
                if (i < first) {
                    first = i;
                }
                remaining--;
            }
        }
        if (remaining > len doc.shapes-2) {
            return Invalid;
        }
        source = doc.shapes[first];
    }
    if (operation == Unite && text[8] == 'A') {
        return alignpaths(doc, codec, mask, text);
    }
    reader := ref Reader("", 0, 0);
    nodes: array of Node;
    if (text[8:] != "-") {
        if (len text >= 512 && len text <= 14*MaxNodes+8) {
            nodes = linearcommands(text[8:]);
        }
        if (nodes == nil) {
            nodes = pathdata(text[8:], reader);
        }
        if (reader.bad || nodes == nil) {
            return Invalid;
        }
    }
    if (operation == Bounds) {
        if (len nodes != len source.nodes) {
            return Invalid;
        }
        # EN: Compare only coordinates used by the verb. Avoid rebuilding the source SVG.
        # RU: Сравнить только значимые координаты команды без повторной записи SVG.
        same := 1;
        for (i := 0; i < len nodes; i++) {
            n := nodes[i];
            old := source.nodes[i];
            if (n.verb != old.verb) {
                return Invalid;
            }
            if (same && n.verb != Close) {
                same = n.x == old.x && n.y == old.y;
                if (same && (n.verb == Quadratic || n.verb == Cubic)) {
                    same = n.cx == old.cx && n.cy == old.cy;
                }
                if (same && n.verb == Cubic) {
                    same = n.c2x == old.c2x && n.c2y == old.c2y;
                }
            }
        }
        if (same) {
            return Ok;
        }
    } else if (nodes != nil) {
        remaining++;
    }
    updated := array[remaining] of ref Shape;
    at := 0;
    total := 0;
    target := -1;
    for (i := 0; i < len doc.shapes; i++) {
        if (i == first && nodes != nil) {
            shape := *source;
            shape.area = nil;
            shape.author = 0;
            shape.nodes = nodes;
            if (operation != Bounds) {
                shape.joins = nil;
            }
            updated[at] = ref shape;
            target = at;
        } else if (mask & (1 << i)) {
            continue;
        } else {
            updated[at] = doc.shapes[i];
        }
        total += len updated[at].nodes;
        at++;
    }
    if (total > MaxTotal) {
        return Limit;
    }
    return vectorreplace(doc, updated, target);
}


# EN: Validate the worker's translations and commit all selected contours in one step.
# RU: Проверить сдвиги от потока и применить ко всем выбранным контурам за один шаг.
alignpaths(doc: ref Document, codec: Uibridge, mask: int, text: string): int
{
    if (len text < 26 || (text[9] != '0' && text[9] != '1')) {
        return Invalid;
    }
    vertical := text[9] == '1';
    data := array of byte text;
    at := 10;
    moved := 0;
    shapes := array[len doc.shapes] of ref Shape;
    shapes[0:] = doc.shapes;
    for (i := 0; i < len shapes; i++) {
        if (!(mask & (1 << i))) {
            continue;
        }
        if (at + 8 > len data) {
            return Invalid;
        }
        (ok, amount) := codec->parseword(data, at);
        if (!ok || amount < 1000 || amount > 19000) {
            return Invalid;
        }
        at += 8;
        dx := (amount - 10000) * !vertical;
        dy := (amount - 10000) * vertical;
        art := shapes[i];
        (x, y, right, bottom) := editbounds(art);
        if (x + dx < -4000 || y + dy < -2400 || right + dx > 5000 || bottom + dy > 3000) {
            return Invalid;
        }
        if (dx || dy) {
            shapes[i] = scrubtransform(art, SvgMatrix(1.0, 0.0, 0.0, 1.0, real dx, real dy), art.objectid);
            moved = 1;
        }
    }
    if (at != len data) {
        return Invalid;
    }
    if (!moved) {
        return Ok;
    }
    return vectorreplace(doc, shapes, doc.edit.selected);
}


# EN: Read the first nonzero chord as the frame for an absolute rotation.
# RU: Взять первый ненулевой отрезок за отсчёт абсолютного угла.
transformangle(shape: ref Shape, math: Math): real
{
    start := Point(0, 0);
    for (i := 0; i < len shape.nodes; i++) {
        n := shape.nodes[i];
        if (n.verb == Move) {
            start = Point(n.x, n.y);
        } else if (n.verb != Close && (n.x != start.x || n.y != start.y)) {
            return math->atan2(real (n.y-start.y), real (n.x-start.x));
        }
    }
    return 0.0;
}


# EN: Build one affine operation about a chosen point of the selection hull.
# The two values are hundredths of page units, percent or degrees.
# RU: Собрать аффинную операцию относительно выбранной точки рамки.
# Два значения заданы в сотых долях единицы, процента или градуса.
transformmatrix(first: ref Shape, box: array of int, mode, a, b: int): (int, SvgMatrix)
{
    anchor := mode%9;
    relative := (mode/9)%2;
    operation := mode/18;
    width := real (box[2]-box[0]);
    height := real (box[3]-box[1]);
    x := real box[0]+width*real (anchor%3)*0.5;
    y := real box[1]+height*real (anchor/3)*0.5;
    u := real a/100.0;
    v := real b/100.0;
    m := SvgMatrix(1.0, 0.0, 0.0, 1.0, 0.0, 0.0);
    if (operation == 0) {
        m.x = u;
        m.y = v;
        if (!relative) {
            m.x -= x;
            m.y -= y;
        }
    } else if (operation == 1) {
        if (u <= 0.0 || v <= 0.0) {
            return (0, m);
        }
        sx := u/100.0;
        sy := v/100.0;
        if (!relative) {
            if (width > 0.0) {
                sx = u/width;
            }
            if (height > 0.0) {
                sy = v/height;
            }
        }
        m = SvgMatrix(sx, 0.0, 0.0, sy, x*(1.0-sx), y*(1.0-sy));
    } else {
        math := load Math Math->PATH;
        if (math == nil) {
            return (0, m);
        }
        angle := u*0.017453292519943295;
        if (!relative) {
            angle -= transformangle(first, math);
        }
        c := math->cos(angle);
        s := math->sin(angle);
        m = SvgMatrix(c, s, -s, c, x-x*c+y*s, y-x*s-y*c);
    }
    return (1, m);
}


# EN: Check both endpoints and active Bézier handles before publishing the transform.
# RU: Проверить вершины и активные ручки Безье до публикации преобразования.
transformfits(shape: ref Shape, m: SvgMatrix): int
{
    for (i := 0; i < len shape.nodes; i++) {
        n := shape.nodes[i];
        controls := 1;
        if (n.verb == Close) {
            continue;
        } else if (n.verb == Cubic) {
            controls = 3;
        } else if (n.verb == Quadratic) {
            controls = 2;
        }
        for (c := 0; c < controls; c++) {
            x := n.x;
            y := n.y;
            if (c == 1) {
                (x, y) = (n.cx, n.cy);
            } else if (c == 2) {
                (x, y) = (n.c2x, n.c2y);
            }
            px := m.x + m.a*real x + m.c*real y;
            py := m.y + m.b*real x + m.d*real y;
            if (px < -4000.0 || px > 5000.0 || py < -2400.0 || py > 3000.0) {
                return 0;
            }
        }
    }
    return 1;
}


# EN: Apply a revision-fenced affine to the current vector selection in one Undo unit.
# Duplicate adds new contours above the originals with fresh anonymous SVG identities.
# RU: Применить преобразование к векторному выделению одной операцией Undo.
# Дубликаты добавляются над оригиналами без повторения исходных идентификаторов SVG.
transformselection(doc: ref Document, mode, a, b, duplicate: int): int
{
    if (doc == nil || doc.project != "" || doc.tool != Select || len doc.points || doc.edit == nil ||
        doc.edit.mode || doc.revision == Sys->Maxint || mode < 0 || mode >= 54 ||
        a < -1000000 || a > 1000000 || b < -1000000 || b > 1000000) {
        return Invalid;
    }
    part := selectionof(doc);
    paths := doc.shapes;
    chosen := array[len paths] of {* => 0};
    single := doc.edit.selected;
    if (part != nil) {
        paths = part.pieces;
        chosen = part.chosen;
    } else if (single >= 0 && single < len paths) {
        chosen[single] = 1;
    } else {
        return Conflict;
    }
    box := array[] of {5000, 3000, -4000, -2400};
    first: ref Shape;
    count := 0;
    for (i := 0; i < len paths; i++) {
        if (!chosen[i]) {
            continue;
        }
        if (paths[i].raster != nil || paths[i].author != 0) {
            return Conflict;
        }
        if (first == nil) {
            first = paths[i];
        }
        (l, t, r, btm) := editbounds(paths[i]);
        if (l < box[0]) {
            box[0] = l;
        }
        if (t < box[1]) {
            box[1] = t;
        }
        if (r > box[2]) {
            box[2] = r;
        }
        if (btm > box[3]) {
            box[3] = btm;
        }
        count++;
    }
    if (!count) {
        return Conflict;
    }
    total := len paths;
    if (duplicate) {
        total = len doc.shapes + count;
    }
    if (total > MaxShapes) {
        return Limit;
    }
    (valid, matrix) := transformmatrix(first, box, mode, a, b);
    if (!valid) {
        return Invalid;
    }
    if (!duplicate && matrix.a == 1.0 && matrix.d == 1.0 && matrix.b == 0.0 &&
        matrix.c == 0.0 && matrix.x == 0.0 && matrix.y == 0.0) {
        return Ok;
    }
    updated := array[total] of ref Shape;
    marks := array[total] of {* => 0};
    at := 0;
    if (duplicate) {
        updated[0:] = doc.shapes;
        at = len doc.shapes;
    }
    for (i = 0; i < len paths; i++) {
        if (chosen[i]) {
            if (!transformfits(paths[i], matrix)) {
                return Limit;
            }
            name := paths[i].objectid;
            if (duplicate) {
                name = "";
            }
            copy := scrubtransform(paths[i], matrix, name);
            copy.area = nil;
            updated[at] = copy;
            marks[at++] = 1;
        } else if (!duplicate) {
            updated[at++] = paths[i];
        }
    }
    nodes := 0;
    selectednodes := 0;
    for (i = 0; i < len updated; i++) {
        nodes += len updated[i].nodes;
        if (marks[i]) {
            selectednodes += len updated[i].nodes;
        }
    }
    if (nodes > MaxTotal || selectednodes > MaxNodes) {
        return Limit;
    }
    status := vectorreplace(doc, updated, -1);
    if (status == Ok) {
        status = adoptselection(doc, updated, marks);
    }
    return status;
}
