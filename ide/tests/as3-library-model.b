# Copyright (c) 2026 bhgv
# EN: Check preservation and revision fencing for detached vector drafts.
# RU: Проверить сохранность данных и контроль ревизий векторных черновиков.
implement Check;
include "sys.m";
include "idecore.m";
include "uibridge.m";
include "idevector.m";
include "idedeskpane.m";

Check: module { init: fn(); };

# EN: Borrow one owner for a synchronous command and return its reply.
# RU: Выполнить синхронную команду владельцу и вернуть его ответ.
snapshot(owner: chan of Idedeskpane->Request, operation: int, source: string,
    event: ref Uibridge->Message): Idedeskpane->Reply
{
    reply := chan of Idedeskpane->Reply;
    owner <-= Idedeskpane->Request(1, operation, source, event, nil, reply);
    return <-reply;
}


# EN: Send one synchronous operation bound to a specific revision and frame.
# RU: Синхронно передать операцию с привязкой к ревизии и номеру кадра.
control(owner: chan of Idedeskpane->Request, code, revision, frame: int, value: string): Idedeskpane->Reply
{
    return snapshot(owner, Idedeskpane->VectorControl, "", ref Uibridge->Message(
        Uibridge->Request, 0, code, revision, frame, 0, value));
}

# EN: Place a library entry through the revision and exposure checked pane command.
# RU: Разместить запись командой окна с проверкой ревизии и экспозиции.
placeasset(owner: chan of Idedeskpane->Request, rev, slot, frame: int, layer: string): Idedeskpane->Reply
{
    return snapshot(owner, Idedeskpane->VectorControl, "", ref Uibridge->Message(Uibridge->Request, 0,
        Idedeskpane->PlaceLibraryAsset, rev, slot, frame, layer));
}

# EN: Duplicate a held child key with an added raster, then merge and undo.
# RU: Скопировать удерживаемый ключ клипа с растром, затем применить и отменить.
checkplacement(vector: Idevector, panes: Idedeskpane, doc: ref Idevector->Document, draft: string)
{
    root := panes->start(panes->Vector, "", doc.project);
    rev := snapshot(root, panes->Snapshot, "paired-as3", nil).revision;
    applied := placeasset(root, rev, 2, 1, "Back");
    if (applied.status != Idecore->Ok || applied.revision != rev+1 ||
        placeasset(root, rev, 5, 1, "Back").status != Idecore->Conflict) {
        raise "fail: root library placement revision";
    }
    control(root, 5, rev+1, 0, "");
    if (snapshot(root, panes->FetchSource, "", nil).transfer != doc.project) {
        raise "fail: root placement Undo";
    }
    snapshot(root, panes->Shutdown, "", nil);
    child := panes->startlibrary(draft, 1, nil, 0);
    rev = snapshot(child, panes->Snapshot, "paired-as3", nil).revision;
    control(child, panes->SceneLast, rev, 0, "");
    if (placeasset(child, rev, 6, 1, "PulseArt").status != Idecore->Conflict ||
        placeasset(child, rev, 6, 4, "Back").status != Idecore->Conflict ||
        placeasset(child, rev, 2, 4, "PulseArt").status != Idecore->Invalid) {
        raise "fail: stale frame, layer or recursive placement";
    }
    applied = placeasset(child, rev, 6, 4, "PulseArt");
    (nil, page) := vector->parse(draft);
    sys := load Sys Sys->PATH;
    (nil, catalog) := sys->tokenize(vector->scenelibrary(page), "|");
    if (catalog == nil) {
        if (applied.status != Idecore->Invalid) {
            raise "fail: placed missing bitmap";
        }
    } else {
        edited := snapshot(child, panes->FetchSource, "", nil);
        (project, rows) := vector->librarycommit(doc, 2, edited.transfer);
        marker := "K|4\n";
        found := 0;
        for (i := 1; i+len marker <= len rows; i++) {
            if (rows[i-1] == '\n' && rows[i:i+len marker] == marker) {
                found++;
            }
        }
        if (applied.status != Idecore->Ok || applied.revision != rev+1 || project == "" || found != 1) {
            raise "fail: placed bitmap in a new child key";
        }
        control(child, 5, rev+1, 0, "");
        if (snapshot(child, panes->FetchSource, "", nil).transfer != draft) {
            raise "fail: bitmap placement Undo";
        }
    }
    snapshot(child, panes->Shutdown, "", nil);
}

# EN: A slow AS3 client may ask for the first snapshot several ticks after
# Play. It must still receive the chosen exposure with onion skin suppressed.
# RU: Медленный клиент AS3 может запросить снимок спустя несколько тактов
# после запуска. Первый ответ должен показать выбранный кадр без кальки.
checkplaystart(panes: Idedeskpane, doc: ref Idevector->Document)
{
    sys := load Sys Sys->PATH;
    codec := load Uibridge Uibridge->PATH;
    root := panes->start(panes->Vector, "", doc.project);
    rev := snapshot(root, panes->Snapshot, "paired-as3", nil).revision;
    control(root, panes->SceneNext, rev, 0, "");
    control(root, panes->SceneOnion, rev, 0, "");
    control(root, panes->ScenePlay, rev, 0, "");
    control(root, panes->ScenePlay, rev, 0, "");
    control(root, panes->ScenePlay, rev, 0, "");
    sys->sleep(850);
    first := snapshot(root, panes->Snapshot, "paired-as3", nil);
    (ok, catalog) := codec->parseword(array of byte first.colors, 1);
    at := 9 + catalog;
    if (!ok || len first.colors < at+9 || first.colors[at:at+9] != "T00000002") {
        raise "fail: skipped the starting exposure before first snapshot";
    }
    snapshot(root, panes->Shutdown, "", nil);
}


# EN: Apply an editor draft against its original document, frame and source.
# RU: Применить черновик с проверкой исходного документа, кадра и кода.
applyframe(owner: chan of Idedeskpane->Request, epoch, frame: int, text: string): Idedeskpane->Reply
{
    return snapshot(owner, Idedeskpane->VectorControl, "", ref Uibridge->Message(
        Uibridge->Request, 0, Idedeskpane->ApplyFrameSource, epoch, 0, frame, text));
}


# EN: Moving the playhead must not retarget a draft. Only the bound frame in
# clip 2 may change and Undo must restore the exact script before publication.
# RU: Перемотка не меняет адрес черновика. Меняется только нужный кадр клипа 2.
# Отмена перед публикацией обязана вернуть точный исходник.
checkframesource(vector: Idevector, panes: Idedeskpane, doc: ref Idevector->Document, draft: string)
{
    child := panes->startlibrary(draft, 1, nil, 0);
    rev := snapshot(child, panes->Snapshot, "paired-as3", nil).revision;
    info := control(child, panes->ReadFrameSource, rev, 0, "");
    epoch := int info.transfer;
    if (info.status != Idecore->Ok || info.transfer != string epoch + "|0|1|Frame 1|~") {
        raise "fail: detached frame descriptor";
    }
    control(child, panes->SceneNext, rev, 0, "");
    stop := "73746f7028293b";
    add := "2|~|" + stop;
    wrong := applyframe(child, epoch+1, 1, add);
    malformed := applyframe(child, epoch, 1, "2|~|1z");
    if (wrong.status != Idecore->Conflict || malformed.status != Idecore->Invalid || malformed.revision != rev) {
        raise "fail: stale document or malformed frame source";
    }
    applied := applyframe(child, epoch, 1, add);
    current := control(child, panes->ReadFrameSource, rev+1, 0, "");
    if (applied.status != Idecore->Ok || applied.revision != rev+1 ||
        current.transfer != string epoch + "|0|2|Frame 2|~") {
        raise "fail: script followed the playhead";
    }
    stale := applyframe(child, epoch, 1, add);
    same := applyframe(child, epoch, 1, "2|" + stop + "|" + stop);
    if (stale.status != Idecore->Conflict || same.status != Idecore->Ok || same.revision != rev+1) {
        raise "fail: stale or unchanged frame publication";
    }
    control(child, panes->SceneFirst, rev+1, 0, "");
    removed := control(child, panes->ClearFrameSource, rev+1, 0, "");
    missing := control(child, panes->ExportFrameSource, rev+2, 0, "");
    if (removed.revision != rev+2 || missing.status != Idecore->Invalid) {
        raise "fail: removed frame still available";
    }
    control(child, 5, rev+2, 0, "");
    edited := snapshot(child, panes->FetchSource, "", nil);
    (project, rows) := vector->librarycommit(doc, 2, edited.transfer);
    marker := "M|12|4\nL|PulseArt";
    at := 0;
    while (at+len marker <= len doc.scene && doc.scene[at:at+len marker] != marker) {
        at++;
    }
    if (project == "" || at+len marker > len doc.scene ||
        rows != doc.scene[:at] + "M|12|4\nS|1|" + stop + "\nL|PulseArt" + doc.scene[at+len marker:]) {
        raise "fail: frame publication changed another row";
    }
    snapshot(child, panes->Shutdown, "", nil);
}



# EN: Round-trip two frame dialects through a detached clip and its parent.
# RU: Сохранить два диалекта кадров через отдельный клип и его родителя.
checkframedialects(vector: Idevector, panes: Idedeskpane, doc: ref Idevector->Document, draft: string)
{
    child := panes->startlibrary(draft, 1, nil, 0);
    revision := snapshot(child, panes->Snapshot, "paired-as3", nil).revision;
    info := control(child, panes->ReadFrameSource, revision, 0, "");
    epoch := int info.transfer;
    code := "7472616365283432293b";
    for (profile := 1; profile <= 3; profile += 2) {
        event := ref Uibridge->Message(Uibridge->Request, 0, panes->ApplyFrameSource, epoch, profile,
            profile+1, string profile + "|~|" + code);
        applied := snapshot(child, panes->VectorControl, "", event);
        if (applied.status != Idecore->Ok || applied.revision != ++revision) {
            raise "fail: detached clip dialect apply";
        }
    }
    saved := snapshot(child, panes->FetchSource, "", nil);
    snapshot(child, panes->Shutdown, "", nil);
    (project, nil) := vector->librarycommit(doc, 2, saved.transfer);
    (status, parent) := vector->parse(project);
    if (status != vector->Ok) {
        raise "fail: detached script publication";
    }
    (nil, opened, nil) := vector->librarydraft(parent, 2);
    (nil, page) := vector->parse(opened);
    (one, nil, nil) := vector->moviefield(page, 2, vector->FrameScriptAS1, 0, "");
    (three, nil, nil) := vector->moviefield(page, 4, vector->FrameScriptAS3, 0, "");
    if (one != code || three != code) {
        raise "fail: detached script round trip";
    }
}


# EN: Exercise scene and detached clip owners from the same checked SVG. Compare
# exact rows after applying the clip and reject stale edits without moving history.
# RU: Проверить владельцев сцены и клипа из одного SVG. Сверить точные строки
# после применения клипа и отклонить устаревшие правки без сдвига истории.
checktiming(vector: Idevector, panes: Idedeskpane, doc: ref Idevector->Document, draft: string)
{
    root := panes->start(panes->Vector, "", doc.project);
    initial := snapshot(root, panes->Snapshot, "paired-as3", nil);
    rev := initial.revision;
    label := control(root, panes->ReadFrameLabel, rev, 0, "");
    if (label.status != Idecore->Ok || label.rangefirst != 1 || label.transfer != "") {
        raise "fail: root label target";
    }
    bad := array[] of {"Green", "2x", "A|B", "x\nM", "а", "_xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"};
    for (i := 0; i < len bad; i++) {
        rejected := control(root, panes->ApplyFrameLabel, rev, 1, bad[i]);
        if (rejected.status != Idecore->Invalid || rejected.revision != rev) {
            raise "fail: invalid or duplicate label";
        }
    }
    numbers := array[] of {"", "0", "61", "01", "aaa", "-1", "1.5", " 4", "99999999999"};
    for (i = 0; i < len numbers; i++) {
        rejected := control(root, panes->ApplyFrameRate, rev, 1, numbers[i]);
        if (rejected.status != Idecore->Invalid || rejected.revision != rev) {
            raise "fail: invalid rate";
        }
    }
    tooLong := control(root, panes->ApplyFrameMinimum, rev, 1, "121");
    same := control(root, panes->ApplyFrameRate, rev, 1, "4");
    if (tooLong.status != Idecore->Invalid || same.status != Idecore->Ok || same.revision != rev) {
        raise "fail: length limit or no-op";
    }
    control(root, panes->SceneNext, rev, 0, "");
    stale := control(root, panes->ApplyFrameLabel, rev, 1, "Wrong");
    current := control(root, panes->ReadFrameLabel, rev, 0, "");
    if (stale.status != Idecore->Conflict || current.rangefirst != 2 || current.transfer != "Green") {
        raise "fail: label followed stale selection";
    }
    removed := control(root, panes->ApplyFrameLabel, rev, 2, "");
    stale = control(root, panes->ApplyFrameLabel, rev, 2, "Wrong");
    current = control(root, panes->ReadFrameLabel, rev+1, 0, "");
    if (removed.revision != rev+1 || stale.status != Idecore->Conflict || current.transfer != "") {
        raise "fail: remove label or reject stale revision";
    }
    control(root, 5, rev+1, 0, "");
    original := snapshot(root, panes->FetchSource, "", nil);
    if (original.transfer != doc.project) {
        raise "fail: undo label deletion";
    }
    extended := control(root, panes->ApplyFrameMinimum, original.revision, 2, "120");
    control(root, panes->SceneLast, extended.revision, 0, "");
    automatic := control(root, panes->ApplyFrameMinimum, extended.revision, 120, "0");
    current = control(root, panes->ReadFrameMinimum, automatic.revision, 0, "");
    if (automatic.status != Idecore->Ok || current.rangefirst >= 120 || current.rangefirst < 2 ||
        current.transfer != "0") {
        raise "fail: automatic extent did not clamp the frame";
    }
    snapshot(root, panes->Shutdown, "", nil);
    child := panes->startlibrary(draft, 1, nil, 0);
    rev = snapshot(child, panes->Snapshot, "paired-as3", nil).revision;
    (nil, page) := vector->parse(draft);
    (rate, nil, nil) := vector->moviefield(page, 1, vector->FrameRate, 0, "");
    denied := control(child, panes->ApplyFrameRate, rev, 1, "60");
    if (rate != "4" || denied.status != Idecore->Conflict) {
        raise "fail: inherited movie rate";
    }
    named := control(child, panes->ApplyFrameLabel, rev, 1, "Green");
    longer := control(child, panes->ApplyFrameMinimum, rev+1, 1, "9");
    hidden := control(child, panes->SceneLayerVisibility, rev+2, 0, "");
    if (named.revision != rev+1 || longer.revision != rev+2 || hidden.revision != rev+3) {
        raise "fail: child field and layer history";
    }
    control(child, 5, rev+3, 0, "");
    control(child, 5, rev+4, 0, "");
    control(child, 6, rev+5, 0, "");
    edited := snapshot(child, panes->FetchSource, "", nil);
    (project, rows) := vector->librarycommit(doc, 2, edited.transfer);
    marker := "M|12|4\nL|PulseArt";
    at := 0;
    while (at+len marker <= len doc.scene && doc.scene[at:at+len marker] != marker) {
        at++;
    }
    if (project == "" || at+len marker > len doc.scene ||
        rows != doc.scene[:at] + "M|12|9\nN|1|Green\nL|PulseArt" + doc.scene[at+len marker:]) {
        raise "fail: clip timing merge changed another row";
    }
    (nil, altered, nil) := vector->moviefield(page, 1, vector->FrameRate, 1, "60");
    (unexpected, nil) := vector->librarycommit(doc, 2, altered);
    if (altered == "" || unexpected != "") {
        raise "fail: accepted forged clip rate";
    }
    snapshot(child, panes->Shutdown, "", nil);
}


# EN: Rewrite a bound script while preserving a comment containing identical metadata.
# RU: Заменить код клипа, сохранив комментарий с точной копией метаданных.
checkscriptcover(vector: Idevector)
{
    opening := "  <metadata id=\"flashvm-scene-v1\">\n";
    closing := "</metadata>\n";
    geometry := "M 10 10 L 90 10 L 90 50 L 10 50 Z \n";
    definition := "G|1|Art|1\nA|0|2581959|1|0|~|" + geometry;
    stage := "L|Main|1\nK|1\nP|badge|1|2581959|1|0|~|" + geometry;
    declaration := "C|1|1|Badge|80|40|";
    rows := definition + declaration + "~\n" + stage;
    prefix := "<svg>\n<!-- Копия\n" + opening + rows + closing + "-->\n";
    suffix := closing + "</svg>";
    (status, doc) := vector->parse(prefix + opening + rows + suffix);
    if (status != vector->Ok) {
        raise "fail: script cover fixture";
    }
    script := "73746f7028293b";
    (project, changed) := vector->sceneclipreplace(doc, 1, 1, 2, "~", script);
    (read, updated) := vector->parse(project);
    if (changed != definition + declaration + script + "\n" + stage ||
        project != prefix + opening + changed + suffix || read != vector->Ok || updated.scene != changed) {
        raise "fail: script edit must retain the SVG cover and comment";
    }
}


# EN: Promote only the front visible path, including order within a layer and locked blockers.
# RU: Преобразовать только передний видимый контур с учётом порядка и блокировки слоя.
checkpromotionorder(vector: Idevector)
{
    prefix := "<svg>\n  <metadata id=\"flashvm-scene-v1\">\n";
    suffix := "</metadata>\n</svg>";
    shape := "M 10 10 L 90 10 L 90 50 L 10 50 Z \n";
    lower := "L|Bottom|1\nK|1\nP|bottom|0|65280|0|1|~|" + shape;
    front := "K|1\nP|sameLayerBelow|0|255|0|1|~|" + shape + "P|front|0|16711680|0|1|~|" + shape;
    hidden := "L|Hidden|0\nK|1\nP|hidden|0|0|0|1|~|" + shape;
    (status, doc) := vector->parse(prefix + lower + "L|Top|1\n" + front + hidden + suffix);
    if (status != vector->Ok) {
        raise "fail: overlapping paths fixture";
    }
    (extent, nil, visible) := vector->sceneexposure(doc, 1);
    if (!extent || len visible != 3) {
        raise "fail: overlapping paths projection";
    }
    visible[2].nodes[0].x = 0;
    (revisited, nil, again) := vector->sceneexposure(doc, 1);
    if (!revisited || len again != 3 || visible[1].nodes[0].x != 10 || again[2].nodes[0].x != 10) {
        raise "fail: an exposed contour must not change another placement or the path cache";
    }
    (project, rows, slot) := vector->scenenestclip(doc, 1, 50, 30, 0, 1);
    (read, wrapped) := vector->parse(project);
    newfront := "K|1\nP|sameLayerBelow|0|255|0|1|~|" + shape +
        "P|front|1|0|0|1|~|M 10 10 L 90 10 L 90 50 L 10 50 Z\n";
    remainder := lower + "L|Top|1\n" + newfront + hidden;
    if (slot != 1 || read != vector->Ok || wrapped.scene != rows ||
        len rows < len remainder || rows[len rows-len remainder:] != remainder) {
        raise "fail: promote just the last visible contour in paint order";
    }
    (status, doc) = vector->parse(prefix + lower + "L|Top|1|1\n" + front + hidden + suffix);
    if (status != vector->Ok) {
        raise "fail: locked upper layer fixture";
    }
    (project, rows, slot) = vector->scenenestclip(doc, 1, 50, 30, 0, 1);
    if (slot || project != "" || rows != "") {
        raise "fail: locked contour must block promotion of covered artwork";
    }
    wide := "L|Artwork|1\nK|1\nP|wide|0|16711680|0|1|~|M -20 10 L 990 10 L 990 50 L -20 50 Z \n";
    (status, doc) = vector->parse(prefix + wide + suffix);
    if (status != vector->Ok) {
        raise "fail: contour extending outside the page fixture";
    }
    (project, rows, slot) = vector->scenenestclip(doc, 1, 50, 30, 0, 0);
    if (slot || project != "" || rows != "") {
        raise "fail: rejected clip must not return a newly reserved slot";
    }
}


# EN: Repeatedly promote the exact brush row on the second root layer. A new
# ClipHit can reuse memory occupied during an earlier promotion.
# RU: Повторно обернуть точную строку мазка на втором корневом слое. Новый
# ClipHit может занять память, использованную при предыдущем преобразовании.
checkbrushpromotion(vector: Idevector)
{
    path := "M 414 495 L 504 501 L 544 497 C 544 497 544 497 545 497 L 575 503 " +
        "C 577 504 578 506 578 508 C 577 510 575 511 573 511 L 573 511 L 544 505 L 504 509 " +
        "C 504 509 504 509 504 509 L 414 503 C 412 503 410 501 410 499 C 410 497 412 495 414 495 Z";
    background := "L|Back|1\nK|1\nP|back|0|65280|0|1|~|M 40 60 L 940 60 L 940 520 L 40 520 Z\n";
    actor := "L|Actor|1\nK|1\nP|actor|0|16711680|0|1|~|M 160 160 L 280 160 L 280 280 L 160 280 Z\n";
    nextkey := "K|2\nP|next|0|255|0|1|~|M 160 160 L 280 160 L 280 280 L 160 280 Z\n";
    before := background + actor;
    (status, doc) := vector->parse("<svg>\n  <metadata id=\"flashvm-scene-v1\">\n" +
        before + nextkey + "</metadata>\n</svg>");
    if (status != vector->Ok) {
        raise "fail: brush promotion fixture";
    }
    placed := "P|~|1|0|0|1|~|M 410 495 L 578 495 L 578 511 L 410 511 Z\n";
    expected := before + placed + nextkey;
    for (i := 0; i < 32; i++) {
        draft := vector->create();
        if (vector->brushoutline(draft, path, 0, 1, 1) != vector->Ok) {
            raise "fail: saved brush path";
        }
        stroke := vector->flatrows(draft);
        (rows, slot, location) := vector->scenebrushclip(doc, before + stroke[4:] + nextkey,
            len before, draft.shapes[0]);
        if (slot != 1 || location != "Actor|1|1|1|~|M 410 495 L 578 495 L 578 511 L 410 511 Z\n" ||
            len rows < len expected || rows[len rows-len expected:] != expected) {
            raise "fail: brush promotion on the second root layer";
        }
    }
}


# EN: Compare independent owners, artwork admission, and two stale writes.
# RU: Проверить независимых владельцев, правку графики и две устаревшие записи.
init()
{
    sys := load Sys Sys->PATH;
    vector := load Idevector Idevector->PATH;
    panes := load Idedeskpane Idedeskpane->PATH;
    checkpromotionorder(vector);
    checkbrushpromotion(vector);
    file := sys->open("library.svg", Sys->OREAD);
    bytes := array[65536] of byte;
    count := sys->read(file, bytes, len bytes);
    if (count < 1 || count == len bytes) {
        raise "fail: library fixture";
    }
    source := string bytes[:count];
    (status, doc) := vector->parse(source);
    catalog := vector->scenelibrary(doc);
    normal := "T|2|pulse_link\nT|3|holder_link\nT|4|unused_link\nC|5|static_link\n";
    if (status != vector->Ok || (catalog != normal && catalog != normal + "B|6|Pixels\n")) {
        raise "fail: placed and unplaced definitions";
    }
    (name, preview, kind) := vector->librarydraft(doc, 5);
    if (name != "static_link" || preview == "" || kind != 3) {
        raise "fail: static preview";
    }
    (still, artdraft) := vector->staticartdraft(doc, 5);
    (artstatus, stilldoc) := vector->parse(artdraft);
    if (still != "static_link" || artstatus != vector->Ok || len stilldoc.shapes != 1) {
        raise "fail: editable static clip";
    }
    stilldoc.shapes[0].color = 2382532;
    (stable, revised) := vector->staticartcommit(doc, 5, vector->svg(stilldoc));
    expected := ">\n" + doc.scene;
    old := "A|0|2267477|0|1|";
    new := "A|0|2382532|0|1|";
    for (i := 1; i + len old <= len expected; i++) {
        if (expected[i-1] == '\n' && expected[i:i+len old] == old) {
            expected = expected[:i] + new + expected[i+len old:];
            break;
        }
    }
    if (stable == "" || expected[2:] != revised) {
        raise "fail: static clip artwork changed an unrelated record";
    }
    stillviewer := panes->startlibrary(preview, 3, nil, 0);
    (nil, stillscene) := vector->parse(stable);
    (nil, newpreview, nil) := vector->librarydraft(stillscene, 5);
    oldpreview := snapshot(stillviewer, panes->FetchSource, "", nil);
    refreshed := snapshot(stillviewer, panes->SyncSource, newpreview, ref Uibridge->Message(
        Uibridge->Request, 0, 2, oldpreview.revision, 0, 0, ""));
    now := snapshot(stillviewer, panes->FetchSource, "", nil);
    if (refreshed.status != Idecore->Ok || now.revision != now.saved ||
        now.transfer != newpreview || now.transfer == oldpreview.transfer) {
        raise "fail: reopening a static clip reused stale artwork";
    }
    snapshot(stillviewer, panes->Shutdown, "", nil);
    (nil, draft, nil) := vector->librarydraft(doc, 2);
    checkplaystart(panes, doc);
    checkscriptcover(vector);
    checktiming(vector, panes, doc, draft);
    checkframesource(vector, panes, doc, draft);
    checkframedialects(vector, panes, doc, draft);
    checkplacement(vector, panes, doc, draft);
    owner := panes->start(panes->Vector, "", source);
    timeline := panes->startlibrary(draft, 1, nil, 0);
    if (owner == nil || timeline == nil) {
        raise "fail: independent clip and scene";
    }
    initial := snapshot(timeline, panes->FetchSource, "", nil);
    art := snapshot(timeline, panes->VectorControl, "", ref Uibridge->Message(
        Uibridge->Request, 0, panes->ReadKeyArt, initial.revision, 1, 0, "PulseArt"));
    if (art.status != Idecore->Ok || art.transfer[:11] != "0|PulseArt\n") {
        raise "fail: current explicit key";
    }
    (parsed, flat) := vector->parse(art.transfer[11:]);
    if (parsed != vector->Ok || len flat.shapes != 1 || len flat.shapes[0].joins != 5) {
        raise "fail: editable art and joins";
    }
    flat.shapes[0].color = 2382532;
    applied := snapshot(timeline, panes->VectorControl, vector->svg(flat), ref Uibridge->Message(
        Uibridge->Request, 0, panes->ApplyKeyArt, initial.revision, 1, 0, ""));
    if (applied.status != Idecore->Ok || applied.revision != initial.revision+1) {
        raise "fail: apply art exactly once";
    }
    stale := snapshot(timeline, panes->VectorControl, vector->svg(flat), ref Uibridge->Message(
        Uibridge->Request, 0, panes->ApplyKeyArt, initial.revision, 1, 0, ""));
    if (stale.status != Idecore->Conflict) {
        raise "fail: stale key draft";
    }
    result := snapshot(timeline, panes->FetchSource, "", nil);
    (nil, rows) := vector->librarycommit(doc, 2, result.transfer);
    if (rows == "" || rows == doc.scene) {
        raise "fail: changed library transaction";
    }
    scene := snapshot(owner, panes->FetchSource, "", nil);
    applied = snapshot(owner, panes->VectorControl, result.transfer, ref Uibridge->Message(
        Uibridge->Request, 0, panes->ApplyLibraryClip, scene.revision, 2, 0, ""));
    stale = snapshot(owner, panes->VectorControl, result.transfer, ref Uibridge->Message(
        Uibridge->Request, 0, panes->ApplyLibraryClip, scene.revision, 2, 0, ""));
    if (applied.status != Idecore->Ok || stale.status != Idecore->Conflict ||
        applied.revision != scene.revision+1) {
        raise "fail: parent revision fence";
    }
    snapshot(timeline, panes->Shutdown, "", nil);
    snapshot(owner, panes->Shutdown, "", nil);
    sys->print("PASS library catalog, clip timing, labels, static preview, independent drafts and stale revision fences\n");
}
