# Copyright (c) 2026 bhgv
# EN: Encode legacy SWF fills while preserving compound brush coverage.
# RU: Кодировать заливки ранних SWF с сохранением покрытия составной кисти.


SwlContourNodes: con 8; # Maximum commands in a compact contour / предел команд компактного контура.


# EN: Keep contours with intersecting bounds in separate opaque shape layers.
# RU: Размещать контуры с пересекающимися рамками в отдельных непрозрачных слоях.
SwlFillLayer: adt {
    boxes: list of CutBox; # Borrowed contour extents / рамки исходных контуров.
    path: string;          # Disjoint path records / записи неперекрывающихся контуров.
};


# EN: Use one SWF character at the original depth. A compound opaque brush may
# require a static sprite with disjoint paths per child, composited in the same color.
# Return zero if its new character IDs cannot fit in the plan.
# RU: Сохранить один ресурс на исходной глубине. Составная непрозрачная кисть
# может требовать статический спрайт с неперекрывающимися путями одного цвета.
# Вернуть ноль при исчерпании номеров ресурсов.
swlplanfill(plan: ref ScenePlan, id: int, shape: ref Shape): int
{
    parts := swlopaquelayers(shape);
    if (len parts < 2) {
        path := "";
        if (parts == nil) {
            nodes := swlfillpath(shape);
            path = swlpathnodes(nodes, 0, len nodes);
        } else {
            path = parts[0].path;
        }
        plan.definitions = swlshape(id, shape, path) :: plan.definitions;
        return 1;
    }
    if (plan.next + len parts > 65536) {
        return 0;
    }
    timeline := "";
    for (i := 0; i < len parts; i++) {
        child := plan.next++;
        plan.definitions = swlshape(child, shape, parts[i].path) :: plan.definitions;
        timeline += "P " + string child + " " + string (i+1) + " 1 0 0 1 0 0 ~\n";
    }
    swlclipdefinition(plan, id, 1, timeline + "F\nE\n", "", "~");
    return 1;
}


# EN: Pack compact simple contours of the same winding and opaque solid paint.
# Such contours union by ordinary compositing. Mixed windings, gradients and
# transparent shapes need their original fill boundary computation.
# RU: Уложить компактные простые контуры с одинаковым обходом и сплошным цветом.
# Их объединяет обычная непрозрачная отрисовка. Встречные обходы, градиенты
# и прозрачность обрабатываются расчётом общей границы заливки.
swlopaquelayers(shape: ref Shape): array of SwlFillLayer
{
    nodes := shape.nodes;
    paint := shape.paint;
    if (!shape.fill || shape.width != 0 || len nodes < 8 ||
        (paint != nil && (paint[0] >= 0 || paint[1] != 100 || paint[3] >= 0))) {
        return nil;
    }
    layers := array[len nodes/4] of SwlFillLayer;
    points := array[3*SwlContourNodes+1] of CutPoint;
    ends := array[SwlContourNodes] of int;
    used := 0;
    winding := 0;
    last := 0;
    for (first := 0; first < len nodes; first = last) {
        last = first+1;
        while (last < len nodes && nodes[last].verb != Move) {
            last++;
        }
        (sign, box) := swlwinding(nodes, first, last, points, ends);
        if (!sign || (winding && winding != sign)) {
            return nil;
        }
        winding = sign;
        layer := 0;
        while (layer < used && swlboxoverlap(layers[layer].boxes, box)) {
            layer++;
        }
        if (layer == used) {
            layers[used++] = SwlFillLayer(nil, "");
        }
        layers[layer].boxes = box :: layers[layer].boxes;
        layers[layer].path += swlpathnodes(nodes, first, last);
    }
    return layers[:used];
}


# EN: Test whether this hull can share an even-odd fill with existing hulls.
# RU: Проверить, можно ли положить рамку в одну чётно-нечётную заливку с другими.
swlboxoverlap(boxes: list of CutBox, next: CutBox): int
{
    for (; boxes != nil; boxes = tl boxes) {
        box := hd boxes;
        if (box.left <= next.right && next.left <= box.right &&
            box.top <= next.bottom && next.top <= box.bottom) {
            return 1;
        }
    }
    return 0;
}


# EN: Check that the closed contour turns once around an interior point.
# Every Bézier must turn monotonically over an angle smaller than a half-turn.
# Use caller-owned point and end buffers to check nodes[start:stop].
# Rounded nib controls can move off a convex hull after integer rounding.
# RU: Проверить один оборот замкнутого контура вокруг внутренней точки.
# Каждая кривая должна монотонно проходить угол меньше половины оборота.
# Для nodes[start:stop] использовать буферы точек и концов вызывающей стороны.
# После округления ручки круглой кисти могут выйти из выпуклой оболочки.
swlwinding(nodes: array of Node, start, stop: int,
    points: array of CutPoint, ends: array of int): (int, CutBox)
{
    box: CutBox;
    length := stop-start;
    if (length < 4 || length > SwlContourNodes || nodes[start].verb != Move || nodes[stop-1].verb != Close) {
        return (0, box);
    }
    count := 0;
    for (i := 0; i < length-1; i++) {
        node := nodes[start+i];
        if (node.verb == Close) {
            return (0, box);
        }
        if (node.verb == Quadratic || node.verb == Cubic) {
            points[count++] = cutpoint(node.cx, node.cy);
        }
        if (node.verb == Cubic) {
            points[count++] = cutpoint(node.c2x, node.c2y);
        }
        points[count++] = cutpoint(node.x, node.y);
        ends[i] = count-1;
    }
    ends[length-1] = count;
    points[count] = points[0];
    first := points[0];
    box = CutBox(first.x, first.y, first.x, first.y);
    sum := CutPoint(0.0, 0.0);
    for (i = 0; i < count; i++) {
        point := points[i];
        sum = CutPoint(sum.x+point.x, sum.y+point.y);
        if (point.x < box.left) {
            box.left = point.x;
        }
        if (point.x > box.right) {
            box.right = point.x;
        }
        if (point.y < box.top) {
            box.top = point.y;
        }
        if (point.y > box.bottom) {
            box.bottom = point.y;
        }
    }
    for (i = 0; i <= count; i++) {
        # EN/RU: Subtract the average in scaled coordinates / вычесть среднее без деления.
        point := points[i];
        points[i] = CutPoint(point.x*real count - sum.x, point.y*real count - sum.y);
    }
    (direction, turns) := swlturns(points, count+1);
    if (direction == 0 || turns != direction) {
        return (0, box);
    }
    # EN: The angle derivative of a Bézier has the sign of its ordered
    # control-point cross products when they all agree.
    # RU: Производная угла Безье сохраняет знак согласованных попарных
    # векторных произведений управляющих точек в порядке обхода.
    for (i = 1; i < length; i++) {
        end := ends[i];
        for (u := ends[i-1]; u < end; u++) {
            a := points[u];
            for (v := u+1; v <= end; v++) {
                b := points[v];
                side := (a.x*b.y-a.y*b.x)*real direction;
                if (side < 0.0 || (side == 0.0 && a.x*b.x+a.y*b.y <= 0.0)) {
                    return (0, box);
                }
            }
        }
    }
    return (direction, box);
}


# EN: Count complete turns of the used control points about the origin.
# Reject a reversal, an edge through the origin or a vertex coinciding with it.
# RU: Сосчитать обороты used управляющих точек вокруг начала координат.
# Отклонить разворот, ребро через начало координат и совпадающую с ним точку.
swlturns(points: array of CutPoint, used: int): (int, int)
{
    direction := 0;
    turns := 0;
    for (i := 1; i < used; i++) {
        a := points[i-1];
        b := points[i];
        side := a.x*b.y-a.y*b.x;
        if (side == 0.0) {
            if (a.x*b.x+a.y*b.y <= 0.0) {
                return (0, 0);
            }
            continue;
        }
        sign := 2*(side > 0.0)-1;
        if (direction && direction != sign) {
            return (0, 0);
        }
        direction = sign;
        if (a.y <= 0.0 && b.y > 0.0 && side > 0.0) {
            turns++;
        } else if (a.y > 0.0 && b.y <= 0.0 && side < 0.0) {
            turns--;
        }
    }
    return (direction, turns);
}


# EN: Write one SWL shape with the native paint and path representation.
# RU: Записать контур SWL со штатным оформлением и представлением пути.
swlshape(id: int, shape: ref Shape, path: string): string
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
    return result + path + ";\n";
}


# EN: Format nodes[start:stop] without changing their cubic controls.
# RU: Записать узлы nodes[start:stop], сохраняя исходные ручки Безье.
swlpathnodes(nodes: array of Node, start, stop: int): string
{
    result := "";
    commands := "MLQZC";
    for (i := start; i < stop; i++) {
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
    return result;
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


# EN: Give the AS2 scene planner the same filled-contour export as the AS3 planner.
# RU: Применять к контурам плана AS2 ту же экспортную заливку, что и в плане AS3.
swllegacyfills(input: string, debug: int): (string, string)
{
    sys := load Sys Sys->PATH;
    start := 0;
    if (debug) {
        while (start+1 < len input && (input[start] != '\n' || input[start+1] != '\n')) {
            start++;
        }
        start += 2;
    }
    if (start+6 > len input || input[start:start+6] != "SWLP1 ") {
        return (input, "");
    }
    (count, rows) := sys->tokenize(input[start:], "\n");
    maxid := 0;
    for (rest := rows; rest != nil; rest = tl rest) {
        row := hd rest;
        if (len row > 2 && row[1] == ' ' &&
            (row[0] == 'S' || row[0] == 'B' || row[0] == 'J' || row[0] == 'H' || row[0] == 'T')) {
            for (end := 2; end < len row && row[end] >= '0' && row[end] <= '9'; end++) {
            }
            id := int row[2:end];
            if (id > maxid) {
                maxid = id;
            }
        }
    }
    plan := ref ScenePlan(nil, nil, maxid+1, 0);
    records := array[count+1] of array of byte;
    records[0] = array of byte input[:start];
    length := len records[0];
    changed := 0;
    for (index := 1; rows != nil; rows = tl rows) {
        row := hd rows;
        (id, shape) := swllegacyshape(sys, row);
        if (shape != nil) {
            if (!swlplanfill(plan, id, shape)) {
                return ("", "The brush layers exceeded the SWF character limit.");
            }
            row = "";
            for (parts := plan.definitions; parts != nil; parts = tl parts) {
                row = hd parts + row;
            }
            plan.definitions = nil;
            changed = 1;
        } else {
            row += "\n";
        }
        records[index++] = array of byte row;
        length += len records[index-1];
        if (length > Fircompiler->MaxScenePlan) {
            return ("", "The brush layers exceeded the SWF plan size limit.");
        }
    }
    if (!changed) {
        return (input, "");
    }
    bytes := array[length] of byte;
    offset := 0;
    for (i := 0; i < len records; i++) {
        bytes[offset:] = records[i];
        offset += len records[i];
    }
    return (string bytes, "");
}


# EN: Only filled compound contours require the legacy SWF conversion.
# RU: Преобразование для ранних SWF требуется только составным заливкам.
swllegacyshape(sys: Sys, row: string): (int, ref Shape)
{
    if (len row < 16 || row[:2] != "S " || row[len row-1] != ';') {
        return (0, nil);
    }
    end := 2;
    for (fields := 0; fields < 7 && end < len row; fields++) {
        while (end < len row && row[end] != ' ') {
            end++;
        }
        end++;
    }
    if (end >= len row || row[end] != 'M') {
        return (0, nil);
    }
    for (next := end+1; next < len row && row[next] != 'M'; next++) {
    }
    if (next == len row) {
        return (0, nil);
    }
    args := sceneitems(sys, row[2:end-1], " ", 7);
    if (args == nil || args[2] != "255" || args[3] != "-1" || args[4] != "-1" || args[6] != "0") {
        return (0, nil);
    }
    id := int args[0];
    fill := int args[1];
    if (id < 1 || id > 65535 || args[0] != string id || fill < 0 || fill > 16rffffff ||
        args[1] != string fill) {
        return (0, nil);
    }
    reader := ref Reader("", 0, 0);
    nodes := pathdata(row[end:len row-1], reader);
    if (reader.bad || len nodes == 0) {
        return (0, nil);
    }
    return (id, ref Shape(fill, 0, 1, nodes, nil, 0, nil, "", nil, nil));
}
