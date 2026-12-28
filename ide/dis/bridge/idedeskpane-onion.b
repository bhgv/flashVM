# Copyright (c) 2026 bhgv
# EN: Keep adjacent exposures in a read-only projection of the paired scene.
# RU: Хранить соседние экспозиции в проекции парной сцены для просмотра.

OnionSample: adt {
    scene: string;                  # Exact authored scene / точная авторская сцена.
    frame: int;                     # Playhead whose neighbors were sampled / курсор кальки.
    before: array of string;        # Styled packet for the previous frame / пакет предыдущего кадра.
    after: array of string;         # Styled packet for the next frame / пакет следующего кадра.
};


# EN: Compare projected vector or bitmap geometry and paint, including tween placement.
# RU: Сравнить геометрию и оформление контура или растра с учётом интерполяции.
sameonionshape(a, b: ref Idevector->Shape): int
{
    if (a == b) {
        return 1;
    }
    if (a.color != b.color || a.width != b.width || a.fill != b.fill ||
        len a.nodes != len b.nodes || len a.paint != len b.paint) {
        return 0;
    }
    if (a.raster != nil || b.raster != nil) {
        return a.raster != nil && b.raster != nil &&
            a.raster.slot == b.raster.slot && a.raster.matrix == b.raster.matrix;
    }
    for (i := 0; i < len a.paint; i++) {
        if (a.paint[i] != b.paint[i]) {
            return 0;
        }
    }
    for (i = 0; i < len a.nodes; i++) {
        n := a.nodes[i];
        m := b.nodes[i];
        if (n.verb != m.verb || n.x != m.x || n.y != m.y ||
            n.cx != m.cx || n.cy != m.cy || n.c2x != m.c2x || n.c2y != m.c2y) {
            return 0;
        }
    }
    return 1;
}


# EN: Return one neighbor's paint and geometry without duplicating held artwork.
# RU: Вернуть оформление и геометрию соседнего кадра без повторов текущих экспозиций.
onionneighbor(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document, codec: Uibridge,
    frame: int, current: array of ref Idevector->Shape): array of string
{
    (nil, nil, candidates) := paneexposure(cursor, vector, doc, frame);
    if (len candidates == 0) {
        return nil;
    }
    changed := array[len candidates] of ref Idevector->Shape;
    count := 0;
    for (i := 0; i < len candidates; i++) {
        found := 0;
        for (j := 0; j < len current && !found; j++) {
            found = sameonionshape(candidates[i], current[j]);
        }
        if (!found) {
            changed[count++] = candidates[i];
        }
    }
    if (count == 0) {
        return nil;
    }
    return styledexposure(vector, codec, changed[:count]);
}

# EN: Encode one immutable style and geometry publication.
# RU: Упаковать неизменяемые стили и геометрию экспозиции.
styledexposure(vector: Idevector, codec: Uibridge, paths: array of ref Idevector->Shape): array of string
{
    preview := vector->create();
    preview.shapes = paths;
    paint := vectorpaint(codec, preview.shapes);
    parts := vector->rasterparts(preview, vector->pairedparts(preview));
    packet := array[len parts + 1] of string;
    packet[0] = codec->hexword(len paint) + paint;
    packet[1:] = parts;
    return packet;
}


# EN: Count ASCII bytes in an owned array of immutable fragments.
# RU: Посчитать байты ASCII в принадлежащем владельцу массиве неизменяемых фрагментов.
onionsize(parts: array of string): int
{
    total := 0;
    for (i := 0; i < len parts; i++) {
        total += len parts[i];
    }
    return total;
}


# EN: Wrap the canonical snapshot and two optional layers in one checked delivery.
# RU: Объединить рабочий снимок и два необязательных слоя в одной проверяемой доставке.
sceneviewparts(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    codec: Uibridge): array of string
{
    parts := vector->pairedparts(doc);
    if (cursor.mixed || cursor.mode == 1 || cursor.mode == 3) {
        parts = vector->rasterparts(doc, parts);
    }
    if (!cursor.onion || cursor.tick != nil || cursor.extent <= 1) {
        return parts;
    }
    sample := cursor.adjacent;
    if (sample == nil || sample.scene != doc.scene || sample.frame != cursor.frame) {
        before, after: array of string;
        if (cursor.frame > 1) {
            before = onionneighbor(cursor, vector, doc, codec, cursor.frame-1, doc.shapes);
        }
        if (cursor.frame < cursor.extent) {
            after = onionneighbor(cursor, vector, doc, codec, cursor.frame+1, doc.shapes);
        }
        sample = ref OnionSample(doc.scene, cursor.frame, before, after);
        cursor.adjacent = sample;
    }
    if (len sample.before == 0 && len sample.after == 0) {
        return parts;
    }
    primary := onionsize(parts);
    before := onionsize(sample.before);
    after := onionsize(sample.after);
    if (25 + primary + before + after > 8650000) {
        return parts;
    }
    packet := array[1 + len parts + len sample.before + len sample.after] of string;
    packet[0] = "o" + codec->hexword(primary) + codec->hexword(before) + codec->hexword(after);
    packet[1:] = parts;
    if (before != 0) {
        packet[1 + len parts:] = sample.before;
    }
    if (after != 0) {
        packet[1 + len parts + len sample.before:] = sample.after;
    }
    return packet;
}
