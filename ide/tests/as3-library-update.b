# Copyright (c) 2026 bhgv
# EN: Check MovieClip Update, dependency ordering and history.
# RU: Проверить обновление MovieClip, порядок зависимостей и историю.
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

# EN: Replace one root MovieClip from the Source layer at a bound exposure.
# RU: Заменить рисунок корневого MovieClip из слоя Source привязанной экспозицией.
updateasset(owner: chan of Idedeskpane->Request, revision, slot, frame: int): Idedeskpane->Reply
{
    return snapshot(owner, Idedeskpane->VectorControl, "", ref Uibridge->Message(Uibridge->Request, 0,
        Idedeskpane->ApplyLibraryUpdate, revision, slot, frame, "Source"));
}


# EN: Verify forward dependency ordering, direct and indirect refusal, and one Undo.
# RU: Проверить переупорядочение зависимостей, отказ при циклах и одну отмену.
checkupdate(vector: Idevector, panes: Idedeskpane)
{
    quad := "M 0 0 L 64 0 L 64 64 L 0 64 Z";
    green := "2267477|0|1|~|" + quad + "\n";
    blue := "2113728|0|1|~|" + quad + "\n";
    viafour := "P|~|4|0|0|1|~|" + quad + "\n";
    viathree := "P|~|3|0|0|1|~|" + quad + "\n";
    viafive := "P|~|5|0|0|1|~|" + quad + "\n";
    viaseven := "P|~|7|0|0|1|~|" + quad + "\n";
    original := "G|3|Original|1\n\nA|0|" + green + "C|3|3|Target|64|64|73746f7028293b\n";
    dependency := "V|4|Blue|" + blue;
    wrapper := "G|5|Wrapper|1\n\nA|3|0|0|1|~|" + quad + "\n";
    animated := "T|7|Animated|7|animated|64|64\nM|12|3\nN|1|Start\nL|Art|1\nK|1|2\n";
    rest := "K|3\n" + viathree + "E|7\n";
    variant := "U|3|3|73746f7028293b\n";
    layers := "L|Source|1\nK|1\n" + viafour + "K|2\n" + viafive + "K|3\n" + viathree +
        "L|Instances|1\nK|1\n" + viathree + viafive + viaseven;
    source := vector->scenewithcover(original + variant + dependency + wrapper +
        animated + "\nP|~|0|" + green + rest + layers, vector->svg(vector->create()));
    owner := panes->start(panes->Vector, "", source);
    if (source == "" || owner == nil) {
        raise "fail: update fixture";
    }
    rev := snapshot(owner, panes->Snapshot, "paired-as3", nil).revision;
    applied := updateasset(owner, rev, 3, 1);
    committed := snapshot(owner, panes->FetchSource, "", nil).transfer;
    (valid, doc) := vector->parse(committed);
    if (applied.status != Idecore->Ok || applied.revision != rev+1 || valid != vector->Ok ||
        doc.scene != dependency + "T|3|Original|3|Target|64|64\nS|1|73746f7028293b\nL|Layer_1|1\nK|1\n" +
            viafour + "E|3\n" + variant + wrapper + animated + "\nP|~|0|" + green + rest + layers ||
        updateasset(owner, rev, 3, 1).status != Idecore->Conflict) {
        raise "fail: update definition, artwork, code or revision";
    }
    (nil, nil, art) := vector->mixedexposure(doc, 1);
    if (len art != 4 || art[1].color != 2113728 || art[2].color != 2113728 || art[3].color != 2267477) {
        raise "fail: update shared exposures";
    }
    for (frame := 2; frame <= 3; frame++) {
        control(owner, panes->SceneNext, rev+1, 0, "");
        refused := updateasset(owner, rev+1, 3, frame);
        if (refused.status != Idecore->Invalid || refused.transfer != "cycle" || refused.revision != rev+1 ||
            snapshot(owner, panes->FetchSource, "", nil).transfer != committed) {
            raise "fail: circular update changed scene";
        }
    }
    control(owner, 5, rev+1, 0, "");
    if (snapshot(owner, panes->FetchSource, "", nil).transfer != source) {
        raise "fail: one Undo after refused updates";
    }
    control(owner, 6, rev+2, 0, "");
    if (snapshot(owner, panes->FetchSource, "", nil).transfer != committed) {
        raise "fail: Update Redo";
    }
    control(owner, panes->SceneFirst, rev+3, 0, "");
    changed := updateasset(owner, rev+3, 7, 1);
    (valid, doc) = vector->parse(snapshot(owner, panes->FetchSource, "", nil).transfer);
    if (changed.status != Idecore->Ok || valid != vector->Ok ||
        doc.scene != dependency + "T|3|Original|3|Target|64|64\nS|1|73746f7028293b\nL|Layer_1|1\nK|1\n" +
            viafour + "E|3\n" + variant + wrapper + animated + viafour + rest + layers) {
        raise "fail: timeline Update lost data outside frame one";
    }
    snapshot(owner, panes->Shutdown, "", nil);
}


# EN: Sample a moving instance without resolving or losing its library slot.
# RU: Вычислить положение движущегося экземпляра, сохранив ссылку на библиотеку.
checkupdatesample(vector: Idevector)
{
    key := "K|1|1\n";
    first := "P|copy|4|0|0|1|~|M 0 0 L 64 0 L 64 64 L 0 64 Z|2|R\n";
    second := "K|3\n\nP|copy|4|0|0|1|~|M 20 0 L 84 0 L 84 64 L 20 64 Z|2|R\n";
    sampled := vector->samplelibrarykey(key + first + second, 0, len key, len key + len first, 2);
    sys := load Sys Sys->PATH;
    (n, fields) := sys->tokenize(sampled, "|\n");
    if (n != 10 || hd tl tl fields != "4" || hd tl tl tl tl tl tl tl fields != "M 10 0 L 74 0 L 74 64 L 10 64 Z" ||
        hd tl tl tl tl tl tl tl tl fields != "2" || hd tl tl tl tl tl tl tl tl tl fields != "R") {
        raise "fail: Update lost a sampled placement or its timing";
    }
}


# EN: Run the Update transaction tests against the installed pane modules.
# RU: Проверить обновление через установленные модули окон.
init()
{
    sys := load Sys Sys->PATH;
    vector := load Idevector Idevector->PATH;
    panes := load Idedeskpane Idedeskpane->PATH;
    if (vector == nil || panes == nil) {
        raise "fail: load Update pane modules";
    }
    checkupdate(vector, panes);
    checkupdatesample(vector);
    sys->print("PASS MovieClip Update, shared instances, direct and indirect cycles, Undo and Redo\n");
}
