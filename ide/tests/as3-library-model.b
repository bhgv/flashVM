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

# EN: Compare independent owners, artwork admission, and two stale writes.
# RU: Проверить независимых владельцев, правку графики и две устаревшие записи.
init()
{
    sys := load Sys Sys->PATH;
    vector := load Idevector Idevector->PATH;
    panes := load Idedeskpane Idedeskpane->PATH;
    file := sys->open("library.svg", Sys->OREAD);
    bytes := array[65536] of byte;
    count := sys->read(file, bytes, len bytes);
    if (count < 1 || count == len bytes) {
        raise "fail: library fixture";
    }
    source := string bytes[:count];
    (status, doc) := vector->parse(source);
    if (status != vector->Ok || vector->scenelibrary(doc) !=
        "T|2|pulse_link\nT|3|holder_link\nT|4|unused_link\nC|5|static_link\n") {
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
    sys->print("PASS library catalog, static preview, independent drafts and stale revision fences\n");
}
