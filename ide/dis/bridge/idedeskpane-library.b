# Copyright (c) 2026 bhgv
# EN: Guard each detached library draft at the revision of its parent owner.
# RU: Проверять каждый отдельный черновик библиотеки по ревизии его владельца.

librarycontrol(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    request: Request, sys: Sys): (int, string)
{
    event := request.event;
    if (event.kind != Uibridge->Request || cursor.document != doc ||
        event.flags != doc.revision || doc.revision == Sys->Maxint) {
        return (Idecore->Conflict, "");
    }
    if (event.code == ReadLibraryClip && cursor.mode == 0) {
        (name, source, mode) := vector->librarydraft(doc, event.first);
        if (source != "") {
            return (Idecore->Ok, string mode + "|" + name + "\n" + source);
        }
        return (Idecore->Invalid, "");
    }
    if (event.code == ReadStaticArtwork && cursor.mode == 0) {
        (name, source) := vector->staticartdraft(doc, event.first);
        if (source != "") {
            return (Idecore->Ok, "4|" + name + "\n" + source);
        }
        return (Idecore->Invalid, "");
    }
    if ((event.code == ApplyLibraryClip || event.code == ApplyStaticArtwork) && cursor.mode == 0) {
        project, rows: string;
        if (event.code == ApplyLibraryClip) {
            (project, rows) = vector->librarycommit(doc, event.first, request.text);
        } else {
            (project, rows) = vector->staticartcommit(doc, event.first, request.text);
        }
        if (project == "") {
            return (Idecore->Invalid, "");
        }
        if (project != doc.project) {
            stopscene(cursor);
            recordobject(cursor, doc);
            doc.scene = rows;
            doc.project = project;
            doc.revision++;
            refreshobjectscene(cursor, vector, doc, doc.shapes);
        }
        return (Idecore->Ok, "");
    }
    layers := cursor.layers;
    if ((cursor.mode != 0 && cursor.mode != 1) || layers == nil) {
        return (Idecore->Conflict, "");
    }
    frame := event.first;
    layer := event.second;
    if (event.code == ReadKeyArt) {
        layer = layers.selected;
        if (frame != cursor.frame || event.text != layers.names[layer]) {
            return (Idecore->Conflict, "");
        }
    }
    if (layer < 0 || layer >= len layers.names || frame < 1 || frame > cursor.extent) {
        return (Idecore->Invalid, "");
    }
    rows := doc.scene[layers.offset:];
    (first, body, tail, exact) := keyrange(rows, layer, frame);
    if (first < 0 || !exact) {
        return (Idecore->Invalid, "");
    }
    if (event.code == ReadKeyArt) {
        source := vector->keyartdraft(rows[body:tail]);
        if (source != "") {
            stopscene(cursor);
            return (Idecore->Ok, sys->sprint("%d|%s\n", layer, layers.names[layer]) + source);
        }
    } else if (event.code == ApplyKeyArt) {
        (valid, revised) := vector->keyartcommit(rows[body:tail], request.text);
        if (valid) {
            return (editscenerows(cursor, vector, doc, rows[:body] + revised + rows[tail:]), "");
        }
    }
    return (Idecore->Invalid, "");
}


# EN: Frame metadata and the catalog precede selected paint in the paired record.
# RU: Метаданные кадра и каталог предшествуют стилю выделения в парной записи.
vectorpresentation(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    codec: Uibridge, paint: string): string
{
    selected := vector->selectedpaint(doc);
    if (selected != nil) {
        paint = selectedopacity(codec, selected) + paint;
    }
    prefix := "";
    if ((!cursor.mode || (cursor.mixed && cursor.mode == 1)) && doc.scene != "") {
        catalog := "";
        if (!cursor.mode) {
            catalog = vector->scenelibrary(doc);
        }
        layers := cursor.layers;
        if (layers != nil && len layers.names > 1) {
            starts := layerstarts(doc.scene[layers.offset:], len layers.names);
            for (i := 0; i < len layers.names; i++) {
                at := layers.offset + starts[i];
                end := at + 4 + len layers.names[i];
                if (doc.scene[end] == '|') {
                    end += 2;
                }
                catalog += doc.scene[at:end] + "\n";
            }
        }
        prefix = "b" + codec->hexword(len catalog) + catalog;
    }
    return prefix + scenedeclaration(codec, cursor) + paint;
}
