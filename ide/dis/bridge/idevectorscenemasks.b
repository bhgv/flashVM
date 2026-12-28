# Copyright (c) 2026 bhgv
# EN: Resolve same-scope layer masks and compose immutable preview contours.
# RU: Разрешать маски внутри таймлайна и собирать неизменяемые контуры предпросмотра.

NoVectorStencil, NoMaskedPaint: con 1<<iota;


# EN: Preserve the distinction between stencil coverage and paint we can clip exactly.
# RU: Различать геометрию маски и оформление, которое можно отсечь точно.
masklimitations(sys: Sys, fields: array of string, first: int): int
{
    if (int fields[first+2] == 0) {
        return NoMaskedPaint;
    }
    (unused, paint) := scrubpaint(sys, fields[first+3]);
    if (int fields[first+1] != 0 && (paint == nil || paint[2] != 0)) {
        return NoMaskedPaint;
    }
    if (paint != nil && paint[3] >= 0) {
        return NoMaskedPaint;
    }
    return 0;
}


# EN: Convert names to source indexes and reject links to missing or masked sources.
# RU: Преобразовать имена в номера масок и отвергнуть ссылки на отсутствующие или маскируемые слои.
masklinks(names, masks: array of string): (int, int, array of int)
{
    sources := array[len names] of {* => -1};
    stencils := 0;
    for (i := 0; i < len names; i++) {
        if (masks[i] == "") {
            continue;
        }
        for (j := 0; j < len names && names[j] != masks[i]; j++) {
        }
        if (j == len names || masks[j] != "") {
            return (0, 0, nil);
        }
        sources[i] = j;
        stencils |= 1 << j;
    }
    return (1, stencils, sources);
}


# EN: Make implicit SVG fill closure explicit for the curve solver.
# RU: Добавить явное замыкание SVG-заливки для вычислений над кривыми.
maskoutline(shape: ref Shape): ref CutResult
{
    nodes := shape.nodes;
    if (!shape.fill || shape.raster != nil || len nodes > CutCommandLimit) {
        return nil;
    }
    count := 0;
    for (i := 0; i < len nodes; i++) {
        if (nodes[i].verb != Close && (i+1 == len nodes || nodes[i+1].verb == Move)) {
            count++;
        }
    }
    if (!count) {
        return ref CutResult(nodes, shape.joins);
    }
    if (len nodes + count > CutCommandLimit) {
        return nil;
    }
    closed := array[len nodes+count] of Node;
    used := 0;
    for (i = 0; i < len nodes; i++) {
        closed[used++] = nodes[i];
        if (nodes[i].verb != Close && (i+1 == len nodes || nodes[i+1].verb == Move)) {
            closed[used++] = Node(Close, 0, 0, 0, 0, 0, 0);
        }
    }
    return ref CutResult(closed, nil);
}


# EN: Combine one stencil once per exposure. A blank key has empty coverage.
# RU: Собрать одну маску на экспозицию. Пустой ключ даёт пустую область.
maskstencil(shapes: array of ref Shape): ref CutResult
{
    paths := array[len shapes] of CutResult;
    count := 0;
    for (i := 0; i < len shapes; i++) {
        if (shapes[i].raster != nil) {
            return nil;
        }
        if (!shapes[i].fill) {
            continue;
        }
        path := maskoutline(shapes[i]);
        if (path == nil) {
            return nil;
        }
        paths[count++] = *path;
    }
    if (count == 0) {
        return ref CutResult(nil, nil);
    }
    if (count == 1) {
        return ref paths[0];
    }
    return cutpaths(paths[:count], CutUnion, nil);
}


# EN: Keep an instance's path identities aligned with its final visible contours.
# RU: Сохранять соответствие путей экземпляра его итоговым видимым контурам.
maskboundpath(mark: ref BoundMark, before, after: ref Shape)
{
    if (mark == nil) {
        return;
    }
    keep: list of ref Shape;
    for (paths := mark.paths; paths != nil; paths = tl paths) {
        path := hd paths;
        if (path == before) {
            path = after;
        }
        if (path != nil) {
            keep = path :: keep;
        }
    }
    mark.paths = nil;
    for (; keep != nil; keep = tl keep) {
        mark.paths = hd keep :: mark.paths;
    }
}


# EN: Intersect only the target layer's projected fills, leaving all key rows intact.
# RU: Пересечь только показанные заливки маскируемого слоя, сохранив строки ключей.
maskproject(shapes: array of ref Shape, first, end: int, stencil: ref CutResult, mark: ref BoundMark): int
{
    used := first;
    hull := ref Shape(0, 0, 1, stencil.nodes, nil, 0, nil, "", nil, nil);
    (left, top, right, bottom) := editbounds(hull);
    for (i := first; i < end; i++) {
        leaf := shapes[i];
        if ((leaf.width && (leaf.paint == nil || leaf.paint[2] != 0)) ||
            (leaf.paint != nil && leaf.paint[3] >= 0)) {
            return -1;
        }
        (a, b, c, d) := editbounds(leaf);
        if (a >= right || c <= left || b >= bottom || d <= top) {
            maskboundpath(mark, leaf, nil);
            continue;
        }
        cut := maskoutline(leaf);
        if (cut == nil) {
            return -1;
        }
        result := cutpaths(array[] of {*cut, *stencil}, CutIntersect, nil);
        if (result == nil) {
            return -1;
        }
        if (len result.nodes == 0) {
            maskboundpath(mark, leaf, nil);
            continue;
        }
        clipped := ref *leaf;
        clipped.width = 0;
        clipped.nodes = result.nodes;
        clipped.joins = result.modes;
        clipped.area = nil;
        shapes[used++] = clipped;
        maskboundpath(mark, leaf, clipped);
    }
    return used;
}


# EN: Share the stencil from each source key and composite targets in painter order.
# A hit probe reads the same stencil while walking layers from front to back.
# RU: Использовать общую маску ключа и собирать целевые слои по порядку отрисовки.
# Проверка попадания использует те же маски при обходе с переднего плана.
scrubmasked(sys: Sys, tracks: array of ref ScrubSpan, assets: array of ref ScrubAsset, shapes: array of ref Shape,
    frame, elapsed: int, parent: SvgMatrix, depth: int, hit: ref ClipHit, mixed: int,
    cache: ref ScenePathCache, mark: ref BoundMark): (int, int)
{
    count := len tracks;
    names := array[count] of string;
    masks := array[count] of string;
    for (i := 0; i < count; i++) {
        names[i] = tracks[i].name;
        masks[i] = tracks[i].mask;
    }
    (valid, stencils, sources) := masklinks(names, masks);
    if (!valid) {
        return (0, 0);
    }
    prepared := array[count] of ref CutResult;
    used := 0;
    for (order := 0; order < count; order++) {
        index := order;
        if (hit != nil) {
            index = count-1-order;
        }
        span := tracks[index];
        if ((stencils & (1 << index)) || span.exposed == nil) {
            continue;
        }
        source := sources[index];
        stencil: ref CutResult;
        if (source >= 0) {
            stencil = prepared[source];
            if (stencil == nil) {
                temporary := array[MaxShapes] of ref Shape;
                size := scrubtrack(sys, tracks[source], assets, temporary, 0, frame, elapsed, parent, depth, 1, cache, nil);
                if (size < 0) {
                    return (0, 0);
                }
                stencil = maskstencil(temporary[:size]);
                if (stencil == nil) {
                    return (0, 0);
                }
                prepared[source] = stencil;
            }
            if (len stencil.nodes == 0) {
                continue;
            }
        }
        if (hit != nil) {
            if (stencil != nil) {
                (unused, winding) := paintmeasure(stencil.nodes, Point(hit.x, hit.y), nil);
                if (!winding) {
                    continue;
                }
            }
            if (picktrack(sys, span, frame, elapsed, hit, cache)) {
                break;
            }
        } else {
            first := used;
            used = scrubtrack(sys, span, assets, shapes, used, frame, elapsed, parent, depth, mixed, cache, mark);
            if (used >= 0 && stencil != nil) {
                used = maskproject(shapes, first, used, stencil, mark);
            }
            if (used < 0) {
                return (0, 0);
            }
        }
    }
    total := 0;
    for (i = 0; i < used; i++) {
        total += len shapes[i].nodes;
    }
    return (total <= MaxTotal, used);
}
