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
