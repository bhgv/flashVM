# Copyright (c) 2026 bhgv
# EN: Apply Merge Drawing's opaque colour partition to one released brush.
# RU: Применять разбиение непрозрачных заливок Merge Drawing к отпущенной кисти.


# EN: A borrowed immutable mask is empty when there are no covered cells.
# RU: Заимствованная маска пуста, когда ни одна ячейка не покрыта.
paintempty(mask: array of byte, work: ref Work): int
{
    for (i := 0; i < len mask; i++) {
        if (i % 512 == 0) {
            checkwork(work);
        }
        if (mask[i] != byte 0) {
            return 0;
        }
    }
    return 1;
}


# EN: Return a new remainder if any source cells intersect cut; nil means
# the caller may keep source and its original vector geometry.
# RU: Вернуть новый остаток при пересечении source и cut. Nil позволяет
# сохранить исходную маску и её векторную геометрию.
paintsubtract(source, cut: array of byte, work: ref Work): array of byte
{
    remainder: array of byte;
    for (i := 0; i < len source; i++) {
        if (i % 512 == 0) {
            checkwork(work);
        }
        if ((source[i] & cut[i]) != byte 0) {
            if (remainder == nil) {
                remainder = array[len source] of byte;
                remainder[0:] = source;
            }
            remainder[i] &= (byte 255 ^ cut[i]);
        }
    }
    return remainder;
}


# EN: Compare immutable coverage; nil masks are unavailable, never equal.
# RU: Сверить неизменяемое покрытие. Nil означает, что маска недоступна.
paintsame(a, b: array of byte, work: ref Work): int
{
    if (a == nil || b == nil) {
        return 0;
    }
    for (i := 0; i < len a; i++) {
        if (i % 512 == 0) {
            checkwork(work);
        }
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}


# EN: Compute visible same-colour candidates from top to bottom. Keep a borrowed
# or newly rendered mask for each entire shape, including covered parts, to
# remove the new footprint from lower shapes without revealing buried paint.
# RU: Сверху вниз вычислить видимые одноцветные области. Сохранить маску полной
# фигуры, включая скрытые участки, чтобы при переносе мазка они не открывались.
paintlayers(doc: ref Document, color, count: int): (array of array of byte, array of array of byte)
{
    above := zerobytes(GridBytes);
    areas := array[count] of array of byte;
    visible := array[count] of array of byte;
    for (index := count - 1; index >= 0; index--) {
        old := doc.shapes[index];
        mask := shapearea(old, doc.work);
        areas[index] = mask;
        if (old.objectid == "" && old.color == color && old.fill) {
            visible[index] = array[GridBytes] of byte;
        }
        for (part := 0; part < GridBytes; part++) {
            if (part % 512 == 0) {
                checkwork(doc.work);
            }
            if (visible[index] != nil) {
                visible[index][part] = mask[part] & (byte 255 ^ above[part]);
            }
            above[part] |= mask[part];
        }
    }
    return (areas, visible);
}


# EN: Test that a whole input contributes no covered cell outside the visible
# union. Hidden parts can enter geometry only if other joined paint covers them.
# RU: Проверить, что полная фигура не добавляет ячеек за пределами видимого
# объединения. Скрытые части допустимы, если их покрывает объединяемый рисунок.
paintsubset(input, combined: array of byte, work: ref Work): int
{
    for (i := 0; i < len input; i++) {
        if (i % 512 == 0) {
            checkwork(work);
        }
        if ((input[i] & (byte 255 ^ combined[i])) != byte 0) {
            return 0;
        }
    }
    return 1;
}


# EN: Retain an exact source fill or unite all compatible outlines with the
# nib in one vector operation. Outlines with partly hidden coverage outside
# the visible union and unsupported stroke styles use the combined mask.
# RU: Сохранить исходную заливку или объединить совместимые контуры с кистью
# одной операцией. Скрытое покрытие вне видимой области и обводки идут по маске.
paintjoin(doc: ref Document, used: array of int, areas: array of array of byte,
    combined: array of byte, exact: array of Node, merged: int): (ref Shape, ref CutResult)
{
    for (i := 0; i < len used; i++) {
        if (used[i] && paintsame(combined, areas[i], doc.work)) {
            return (doc.shapes[i], nil);
        }
    }
    if (exact == nil || merged >= 16) {
        return (nil, nil);
    }
    inputs := array[merged+1] of CutResult;
    inputs[0] = CutResult(exact, nil);
    next := 1;
    for (i = 0; i < len used; i++) {
        if (used[i]) {
            old := doc.shapes[i];
            if (old.width != 0 || !paintsubset(areas[i], combined, doc.work)) {
                return (nil, nil);
            }
            inputs[next++] = CutResult(old.nodes, old.joins);
        }
    }
    return (nil, cutboolean(inputs, 1, doc.work));
}


# EN: Use a conservative hull plus stroke and cell-touch padding before
# rasterizing an unchanged layer. Raw strokes require the full merge path.
# RU: Проверить консервативную оболочку с запасом на обводку и касание ячеек
# до растеризации прежнего слоя. Сырые штрихи требуют полного объединения.
brushoverlaps(shape: ref Shape, shapes: array of ref Shape): int
{
    (left, top, right, bottom) := editbounds(shape);
    for (index := 0; index < len shapes; index++) {
        prior := shapes[index];
        (a, b, c, d) := editbounds(prior);
        padding := (prior.width + 1) / 2 + 1;
        if (prior.author != 0 || (left <= c + padding && right >= a - padding &&
                                  top <= d + padding && bottom >= b - padding)) {
            return 1;
        }
    }
    return 0;
}


# EN: Substitute the exact disjoint outline while preserving the original
# shapes and immutable history. Return Limit before committing any change.
# RU: Подставить точный непересекающийся контур, сохраняя исходные фигуры
# и неизменяемую историю. Вернуть Limit до публикации изменений.
brushseparate(doc: ref Document, shape: ref Shape): int
{
    count := len doc.shapes;
    total := len shape.nodes;
    for (index := 0; index < count - 1; index++) {
        total += len doc.shapes[index].nodes;
    }
    if (total > MaxTotal) {
        return Limit;
    }
    replacement := array[count] of ref Shape;
    replacement[0:] = doc.shapes[:count - 1];
    replacement[count - 1] = shape;
    doc.shapes = replacement;
    return Ok;
}


# EN: Try a vector union of adjacent opaque fills on this exposure. Include
# all intersecting bounds before committing so moving a path to the top
# cannot change its order relative to any unmerged drawing.
# RU: Попытаться объединить соседние непрозрачные заливки этой экспозиции.
# Учесть все пересекающиеся габариты, чтобы перенос наверх не менял
# порядок относительно не участвующих в объединении фигур.
brushjoincurves(doc: ref Document, stroke: ref Shape): int
{
    count := len doc.shapes-1;
    (left, top, right, bottom) := editbounds(stroke);
    joined := array[count] of {* => 0};
    paths := array[16] of CutResult;
    paths[0] = CutResult(stroke.nodes, stroke.joins);
    used := 1;
    changed := 1;
    while (changed) {
        changed = 0;
        for (i := 0; i < count; i++) {
            if (joined[i]) {
                continue;
            }
            shape := doc.shapes[i];
            (x0, y0, x1, y1) := editbounds(shape);
            padding := (shape.width+1)/2+1;
            if (x1+padding < left || x0-padding > right || y1+padding < top || y0-padding > bottom) {
                continue;
            }
            if (used == len paths || shape.author != 0 || !shape.fill || shape.width != 0 ||
                shape.color != stroke.color || shape.paint != nil || shape.objectid != "" || shape.raster != nil) {
                return Conflict;
            }
            joined[i] = 1;
            changed = 1;
            paths[used++] = CutResult(shape.nodes, shape.joins);
            if (x0 < left) {
                left = x0;
            }
            if (x1 > right) {
                right = x1;
            }
            if (y0 < top) {
                top = y0;
            }
            if (y1 > bottom) {
                bottom = y1;
            }
        }
    }
    if (used == 1) {
        return brushseparate(doc, stroke);
    }
    union := cutboolean(paths[:used], 1, doc.work);
    if (union == nil) {
        return Conflict;
    }
    pieces := paintregions(stroke.color, nil, union.nodes, union.modes, doc.work);
    if (pieces == nil || count+1-used+len pieces > MaxShapes) {
        return Conflict;
    }
    replacement := array[count+1-used+len pieces] of ref Shape;
    at := 0;
    total := 0;
    for (i := 0; i < count; i++) {
        if (!joined[i]) {
            replacement[at++] = doc.shapes[i];
            total += len doc.shapes[i].nodes;
        }
    }
    for (i = 0; i < len pieces; i++) {
        replacement[at++] = pieces[i];
        total += len pieces[i].nodes;
    }
    if (total > MaxTotal) {
        return Limit;
    }
    doc.shapes = replacement;
    return Ok;
}


# EN: Apply one stroke to a private document. Only publish complete bounded
# geometry. The original shapes and their masks belong to immutable Undo.
# RU: Применить один мазок к частному документу. Публиковать только полный
# допустимый результат. Исходные фигуры и маски принадлежат истории Undo.
mergebrush(doc: ref Document, raw: ref Shape): int
{
    exact: array of Node;
    if (raw.fill && raw.width == 0) {
        exact = raw.nodes;
    } else {
        exact = brushcapsule(raw, doc.work);
        if (exact == nil) {
            exact = brushsweep(raw, doc.work);
        }
    }
    footprint: array of byte;
    count := len doc.shapes - 1;
    if (exact != nil) {
        outlined := ref Shape(raw.color, 0, 1, exact, nil, 0, nil, "", nil, nil);
        if (raw.author == BrushCurves) {
            status := brushjoincurves(doc, outlined);
            if (status != Conflict) {
                return status;
            }
            status = brushcarve(doc, outlined);
            if (status != Conflict) {
                return status;
            }
            return brushseparate(doc, outlined);
        }
        footprint = shapearea(outlined, doc.work);
        if (!brushoverlaps(outlined, doc.shapes[:count])) {
            outlined.area = footprint;
            return brushseparate(doc, outlined);
        }
    } else {
        if (raw.author == BrushCurves) {
            return brushseparate(doc, ref Shape(raw.color, raw.width, raw.fill, raw.nodes,
                nil, 0, raw.joins, "", nil, nil));
        }
        footprint = shapearea(raw, doc.work);
    }
    (areas, visible) := paintlayers(doc, raw.color, count);
    used := array[count] of { * => 0 };
    combined := array[GridBytes] of byte;
    combined[0:] = footprint;
    merged := 0;
    changed := 1;
    while (changed) {
        changed = 0;
        for (index := 0; index < count; index++) {
            part := visible[index];
            if (!used[index] && part != nil && touches(combined, part, doc.work)) {
                used[index] = 1;
                merged++;
                changed = 1;
                for (byteindex := 0; byteindex < GridBytes; byteindex++) {
                    if (byteindex % 512 == 0) {
                        checkwork(doc.work);
                    }
                    combined[byteindex] |= part[byteindex];
                }
            }
        }
    }
    original: ref Shape;
    outline: ref CutResult;
    if (merged > 0) {
        (original, outline) = paintjoin(doc, used, areas, combined, exact, merged);
    } else if (exact != nil) {
        outline = ref CutResult(exact, nil);
    }
    replacement := array[MaxShapes] of ref Shape;
    retained := 0;
    total := 0;
    for (index := 0; index <= count; index++) {
        pieces: array of ref Shape = nil;
        if (index == count) {
            if (original != nil) {
                pieces = array[] of {original};
            } else if (merged > 0 && outline != nil) {
                geometric := shapearea(ref Shape(raw.color, 0, 1, outline.nodes, nil, 0, nil, "", nil, nil), doc.work);
                pieces = paintregions(raw.color, geometric, outline.nodes, outline.modes, doc.work);
            }
            if (pieces == nil) {
                if (merged == 0) {
                    pieces = paintislands(raw.color, combined, exact, doc.work);
                } else {
                    pieces = paintislands(raw.color, combined, nil, doc.work);
                }
            }
            if (pieces == nil) {
                return Limit;
            }
        } else if (!used[index]) {
            prior := doc.shapes[index];
            cut: array of byte;
            if (prior.objectid == "") {
                cut = paintsubtract(areas[index], combined, doc.work);
            }
            if (cut == nil) {
                pieces = array[] of {prior};
            } else if (!paintempty(cut, doc.work)) {
                hole: array of Node = nil;
                if (merged == 0 && exact != nil && prior.fill && prior.width == 0) {
                    hole = painthole(prior.nodes, exact, footprint, areas[index], doc.work);
                }
                if (hole == nil && outline != nil && prior.fill && prior.width == 0) {
                    inputs := array[] of {CutResult(prior.nodes, prior.joins), *outline};
                    outlinecut := cutboolean(inputs, 0, doc.work);
                    if (outlinecut != nil) {
                        pieces = paintregions(prior.color, nil, outlinecut.nodes, outlinecut.modes, doc.work);
                    }
                }
                if (pieces == nil) {
                    pieces = paintislands(prior.color, cut, hole, doc.work);
                }
                if (pieces == nil) {
                    return Limit;
                }
                if (hole != nil && len prior.joins != 0) {
                    joins := array[len hole] of {* => 0};
                    joins[0:] = prior.joins;
                    pieces[0].joins = joins;
                }
            }
        }
        if (retained + len pieces > MaxShapes) {
            return Limit;
        }
        for (i := 0; i < len pieces; i++) {
            total += len pieces[i].nodes;
            if (total > MaxTotal) {
                return Limit;
            }
            replacement[retained++] = pieces[i];
        }
    }
    doc.shapes = replacement[0:retained];
    return Ok;
}


# EN: Admit a copied FlashVM outline as editable geometry and one Undo entry.
# Merge Drawing receives the finished outline if other paint overlaps it.
# deferred leaves that merge to the normal pane worker. The caller owns doc.
# RU: Принять скопированный контур FlashVM как редактируемую геометрию
# с одной записью Undo. При перекрытии Merge Drawing получает готовый контур.
# deferred оставляет объединение штатному воркеру. Документ у вызывающего.
brushoutline(doc: ref Document, path: string, deferred: int): int
{
    if (doc == nil || doc.project != "" || doc.tool != Brush || doc.width < 2 ||
        len doc.points || doc.revision == 2147483647 ||
        len doc.shapes == MaxShapes || len path > 32*MaxNodes) {
        return Invalid;
    }
    reader := ref Reader(path, 0, 0);
    nodes := pathdata(path, reader);
    if (reader.bad || len nodes < 4 || nodes[len nodes-1].verb != Close) {
        return Invalid;
    }
    vertices := 0;
    for (index := 0; index < len nodes; index++) {
        if (nodes[index].verb == Close) {
            if (vertices < 3) {
                return Invalid;
            }
            vertices = 0;
        } else {
            vertices++;
        }
    }
    shape := ref Shape(doc.color, 0, 1, nodes, nil, 0, nil, "", nil, nil);
    total := len nodes;
    overlaps := brushoverlaps(shape, doc.shapes);
    for (index = 0; index < len doc.shapes; index++) {
        prior := doc.shapes[index];
        total += len prior.nodes;
    }
    if (total > MaxTotal) {
        return Limit;
    }
    if (overlaps) {
        shape.author = Brush;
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
