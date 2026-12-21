# Copyright (c) 2026 bhgv
# EN: Replace MovieClip artwork and order its dependencies before publication.
# RU: Заменять рисунок MovieClip и упорядочивать зависимости перед публикацией.

UpdateAsset: adt {
    rows: string; # Definition and linked scripts / определение и связанный код.
    kind: int;    # Definition record code / код строки определения.
    linkage: string; # Static MovieClip record, if present / строка статического MovieClip.
    scripts: string; # Additional script profiles / дополнительные профили кода.
};


# EN: Retain the clip identity, code, layer and key metadata while replacing frame-one art.
# RU: Заменить рисунок первого кадра, сохранив идентификатор, код, слой и свойства ключа.
updatecliprows(asset: ref UpdateAsset, art: string, sys: Sys): string
{
    rows := asset.rows;
    if (asset.kind == 'T') {
        at := 0;
        while (rows[at] != 'K') {
            at = libraryrowend(rows, at);
        }
        first := libraryrowend(rows, at);
        end := first;
        while (rows[end] == 'P' || rows[end] == '\n') {
            end = libraryrowend(rows, end);
        }
        return rows[:first] + art + rows[end:];
    }
    if (asset.kind != 'G' || asset.linkage == "") {
        return "";
    }
    (unused, fields) := sys->tokenize(asset.linkage, "|\n");
    (nil, names) := sys->tokenize(rows[:libraryrowend(rows, 0)], "|\n");
    slot := hd tl fields;
    fields = tl tl fields;
    header := "T|" + slot + "|" + hd tl tl names;
    for (i := 0; i < 4; i++) {
        header += "|" + hd fields;
        fields = tl fields;
    }
    header += "\n";
    if (hd fields != "~") {
        header += "S|1|" + hd fields + "\n";
    }
    return header + "L|Layer_1|1\nK|1\n" + art + "E|" + slot + "\n";
}


# EN: Record direct dependencies from every key and group child before expanding any artwork.
# RU: Найти прямые зависимости всех ключей и групп до разворачивания рисунка.
updateassetdeps(rows: string): int
{
    deps := 0;
    for (at := 0; at < len rows; at = libraryrowend(rows, at)) {
        code := rows[at];
        if (code != 'A' && code != 'P') {
            continue;
        }
        first := at+2;
        if (code == 'P') {
            (nil, first) = libraryfield(rows, first);
        }
        (field, nil) := libraryfield(rows, first);
        slot := int field;
        if (slot) {
            deps |= 1 << (slot-1);
        }
    }
    return deps;
}


# EN: Preserve existing definition order whenever it satisfies dependencies. No ready
# definition means a cycle, so refuse the entire proposed replacement.
# RU: Сохранять порядок определений, если это разрешают зависимости. Отсутствие
# готового определения означает цикл и отменяет замену целиком.
updateassetorder(assets: array of ref UpdateAsset, order: array of int): (int, string)
{
    deps := array[len assets] of {* => 0};
    for (i := 0; i < len order; i++) {
        slot := order[i];
        deps[slot] = updateassetdeps(assets[slot].rows);
    }
    ready := 0;
    result := "";
    for (i = 0; i < len order; i++) {
        for (j := 0; j < len order; j++) {
            slot := order[j];
            bit := 1 << slot;
            if (!(ready & bit) && (deps[slot] & ready) == deps[slot]) {
                asset := assets[slot];
                result += asset.rows + asset.linkage + asset.scripts;
                ready |= bit;
                break;
            }
        }
        if (j == len order) {
            return (0, "");
        }
    }
    return (1, result);
}


# EN: Read complete asset blocks from the validated prefix and replace exactly one clip.
# RU: Прочитать целые блоки ресурсов из проверенной сцены и заменить один клип.
updateclip(prefix: string, target: int, art: string, sys: Sys): (int, string)
{
    assets := array[Idevector->SceneSlots] of ref UpdateAsset;
    order := array[len assets] of int;
    count := 0;
    metadata := "";
    for (at := 0; at < len prefix;) {
        code := prefix[at];
        end := libraryrowend(prefix, at);
        if (code == 'M' || code == 'S' || code == 'N' || code == '\n') {
            metadata += prefix[at:end];
            at = end;
            continue;
        }
        (field, nil) := libraryfield(prefix, at+2);
        slot := int field - 1;
        if (code == 'C') {
            assets[slot].linkage = prefix[at:end];
        } else if (code == 'U') {
            assets[slot].scripts += prefix[at:end];
        } else {
            if (code == 'T') {
                while (prefix[end] != 'E') {
                    end = libraryrowend(prefix, end);
                }
                end = libraryrowend(prefix, end);
            } else if (code == 'G') {
                while (end < len prefix && (prefix[end] == 'A' || prefix[end] == '\n')) {
                    end = libraryrowend(prefix, end);
                }
            }
            assets[slot] = ref UpdateAsset(prefix[at:end], code, "", "");
            order[count++] = slot;
        }
        at = end;
    }
    asset := assets[target-1];
    if (asset == nil) {
        return (Idecore->Invalid, "");
    }
    changed := updatecliprows(asset, art, sys);
    if (changed == "") {
        return (Idecore->Invalid, "");
    }
    if (changed == asset.rows) {
        return (Idecore->Ok, prefix);
    }
    asset.rows = changed;
    asset.linkage = "";
    (valid, sorted) := updateassetorder(assets, order[:count]);
    if (!valid) {
        return (Idecore->Invalid, "cycle");
    }
    return (Idecore->Ok, metadata + sorted);
}


# EN: Freeze the selected exposure at the displayed revision, then commit one Undo item.
# RU: Зафиксировать выбранную экспозицию показанной ревизии и записать одну операцию отмены.
libraryupdatecontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message, sys: Sys): (int, string)
{
    layers := cursor.layers;
    if (!cursor.mixed || cursor.mode != 0 || layers == nil || cursor.tick != nil ||
        event.first < 1 || event.first > Idevector->SceneSlots || event.second != cursor.frame ||
        event.text != layers.names[layers.selected] || !(layers.mask & (1 << layers.selected))) {
        return (Idecore->Conflict, "");
    }
    rows := doc.scene[layers.offset:];
    (first, body, tail, nil) := keyrange(rows, layers.selected, cursor.frame);
    if (first < 0 || body == tail) {
        return (Idecore->Invalid, "");
    }
    art := vector->samplelibrarykey(rows, first, body, tail, cursor.frame);
    (paths, nil) := sys->tokenize(art, "\n");
    if (!paths) {
        return (Idecore->Invalid, "");
    }
    prefix := doc.scene[:layers.offset];
    (status, revised) := updateclip(prefix, event.first, art, sys);
    if (status != Idecore->Ok) {
        return (status, revised);
    }
    if (revised != prefix && !applysceneprefix(cursor, vector, doc, revised, rows)) {
        return (Idecore->Invalid, "");
    }
    return (Idecore->Ok, "");
}
