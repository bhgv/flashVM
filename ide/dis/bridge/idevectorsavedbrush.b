# Copyright (c) 2026 bhgv
# EN: Commit AS brush outlines at the document boundary.
# RU: Сохранять контуры кисти AS на границе документа.


# EN: Admit a copied FlashVM outline as editable geometry and one Undo entry.
# Merge Drawing receives the finished outline if other paint overlaps it.
# deferred leaves that merge to the normal pane worker. The caller owns doc.
# RU: Принять скопированный контур FlashVM как редактируемую геометрию
# с одной записью Undo. При перекрытии Merge Drawing получает готовый контур.
# deferred оставляет объединение штатному воркеру. Документ у вызывающего.
brushoutline(doc: ref Document, path: string, origin, saved, deferred: int): int
{
    if (doc == nil || doc.project != "" || doc.tool != Brush || (origin < 0 && doc.width < 2) ||
        len doc.points || doc.revision == 2147483647 ||
        len doc.shapes == MaxShapes || len path > (32+8*saved)*MaxNodes) {
        return Invalid;
    }
    (nodes, joins) := savedbrushpath(path, saved);
    if (nodes == nil) {
        return Invalid;
    }
    if (joins != nil && doc.brushMode) {
        # EN: Resolve protection against the implicitly closed SVG fill.
        # RU: Рассчитать защиту по неявно замкнутой заливке SVG.
        (nodes, joins) = closebrushfill(nodes, joins);
        if (nodes == nil) {
            return Limit;
        }
    }
    shape := ref Shape(doc.color, 0, 1, nodes, nil, 0, joins, "", nil, nil);
    total := len nodes;
    # EN: Keep deliberately edited normal outlines as exact individual paths.
    # RU: Сохранять вручную изменённые обычные контуры отдельными точными путями.
    overlaps := joins == nil && brushoverlaps(shape, doc.shapes);
    for (index := 0; index < len doc.shapes; index++) {
        prior := doc.shapes[index];
        total += len prior.nodes;
    }
    if (total > MaxTotal) {
        return Limit;
    }
    if (origin >= 0 && doc.brushMode != 0) {
        shape.paint = array[] of {doc.brushMode, origin, 0};
        overlaps = 1;
    }
    if (overlaps) {
        shape.author = Brush;
        if (origin >= 0) {
            shape.author = BrushCurves;
        }
    }
    replacement := array[len doc.shapes + 1] of ref Shape;
    if (len doc.shapes) {
        replacement[0:] = doc.shapes;
    }
    replacement[len doc.shapes] = shape;
    for (index = 0; index < len doc.redo; index++) {
        doc.redo[index] = nil;
    }
    status := vectorreplace(doc, replacement, -1);
    if (status == Ok && overlaps && !deferred) {
        status = refine(doc);
    }
    return status;
}


# EN: Read the optional @join-digits: prefix reserved for explicit Save.
# The original brush format still requires closed rings.
# RU: Прочитать необязательный префикс @цифры-узлов: при явном сохранении.
# Прежний формат кисти по-прежнему требует замкнутые кольца.
savedbrushpath(path: string, saved: int): (array of Node, array of int)
{
    prefix := "";
    if (saved && len path && path[0] == '@') {
        at := 1;
        while (at < len path && at <= MaxNodes && path[at] >= '0' && path[at] <= '2') {
            at++;
        }
        if (at >= len path || path[at] != ':' || at == 1) {
            return (nil, nil);
        }
        prefix = path[1:at];
        path = path[at+1:];
    }
    reader := ref Reader(path, 0, 0);
    nodes := pathdata(path, reader);
    if (reader.bad || len nodes < 2) {
        return (nil, nil);
    }
    if (prefix != "") {
        if (len prefix != len nodes) {
            return (nil, nil);
        }
        joins := array[len nodes] of int;
        for (i := 0; i < len nodes; i++) {
            if (nodes[i].verb == Close && prefix[i] != '0') {
                return (nil, nil);
            }
            joins[i] = prefix[i]-'0';
        }
        return (nodes, joins);
    }
    if (len nodes < 4 || nodes[len nodes-1].verb != Close) {
        return (nil, nil);
    }
    vertices := 0;
    for (i := 0; i < len nodes; i++) {
        if (nodes[i].verb == Close) {
            if (vertices < 3) {
                return (nil, nil);
            }
            vertices = 0;
        } else {
            vertices++;
        }
    }
    return (nodes, nil);
}


# EN: Materialize the SVG fill's implicit closing edges only for protection Booleans.
# RU: Добавить неявные замыкающие рёбра заливки SVG только для отсечения защиты.
closebrushfill(nodes: array of Node, joins: array of int): (array of Node, array of int)
{
    output := array[MaxNodes] of Node;
    modes := array[MaxNodes] of int;
    written := 0;
    for (i := 0; i < len nodes; i++) {
        if (written == MaxNodes) {
            return (nil, nil);
        }
        output[written] = nodes[i];
        modes[written++] = joins[i];
        if (nodes[i].verb != Close && (i+1 == len nodes || nodes[i+1].verb == Move)) {
            if (written == MaxNodes) {
                return (nil, nil);
            }
            output[written] = Node(Close, 0, 0, 0, 0, 0, 0);
            modes[written++] = 0;
        }
    }
    return (output[:written], modes[:written]);
}
