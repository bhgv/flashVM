# Copyright (c) 2026 bhgv
# EN: Check exact nested instance selection in the vector owner.
# RU: Проверить точное выделение вложенного экземпляра у владельца графики.
implement SourceNavigation;
include "sys.m";
include "idevector.m";
include "fircompiler.m";
include "idecore.m";
include "uibridge.m";
include "idedeskpane.m";

SourceNavigation: module {
    init: fn();
};


# EN: Open the right instance of one shared nested symbol and restore that exposure.
# RU: Открыть правый экземпляр общего вложенного символа и восстановить этот кадр.
init()
{
    sys := load Sys Sys->PATH;
    vector := load Idevector Idevector->PATH;
    source := "<svg>\n  <metadata id=\"flashvm-scene-v1\">\nM|1|8\n" +
        "I|2|706c617928293b\nS|2|73746f7028293b\nS|6|706c617928293b\nJ|2|73746f7028293b\nN|2|Marker\n" +
        "G|1|Badge|1\nA|0|14697540|0|1|~|M 0 0 L 40 0 L 40 40 L 0 40 Z\n" +
        "C|1|1|Badge|40|40|~\nT|2|Holder|2|Holder|80|60\nL|BadgeLayer|1\nK|1\n" +
        "P|badge|1|0|0|1|~|M 0 0 L 40 0 L 40 40 L 0 40 Z\nE|2\n" +
        "L|Actor|1\nK|1\nK|2\n" +
        "P|left|2|0|0|1|~|M 100 100 L 180 100 L 180 160 L 100 160 Z\n" +
        "P|right|2|0|0|1|~|M 240 100 L 320 100 L 320 160 L 240 160 Z\n" +
        "</metadata>\n</svg>";
    (status, doc) := vector->parse(source);
    if (status != vector->Ok) {
        raise "fail: nested source navigation fixture";
    }
    (nil, nil, slot, route) := vector->openclipplacement(doc, 2, 255, 115, 1, 1);
    if (slot != 1 || route == "") {
        raise "fail: the source belongs to the nested Badge instance";
    }
    (nil, nil, doc.shapes) = vector->mixedexposure(doc, 1);
    revision := doc.revision;
    (extent, nil, layer) := vector->showboundplacement(doc, 2, 1, route);
    selected := doc.selection;
    if (extent != 8 || layer != 1 || len doc.shapes != 2 || selected == nil ||
        selected.chosen[0] || selected.chosen[1] != 1 || selected.source != doc.shapes ||
        doc.revision != revision || doc.project != source) {
        raise "fail: tab navigation selected the wrong copy or modified the SVG";
    }
    sys->print("PASS source navigation selected only the right nested instance\n");
    projectpaths(sys);
    checkretime(sys, vector, source);
}

# EN: Require only the actual imported source in a normal AS3 build's small path list.
# RU: Сверить краткий список исходников обычной сборки AS3 с фактическим импортом.
projectpaths(sys: Sys)
{
    native := load Fircompiler Fircompiler->PATH;
    entry := "package { import flash.display.Sprite; import tools.scale; " +
        "public class Entry extends Sprite { public function Entry() { super(); trace(scale(21)); } } }";
    files := array[] of {
        ("/tools/scale.as3", array of byte "package tools { public function scale(x:Number):Number { return x * 2; } }"),
        ("/unused.as3", array of byte "package { public function unused():Number { return 0; } }")};
    (status, movie, paths, note, nil, nil, nil, nil, file, nil) :=
        native->compileproject(1, Fircompiler->ListSources, array of byte entry, "/Entry.as3", files);
    expected := "PATHS1\n2f456e7472792e617333\n2f746f6f6c732f7363616c652e617333\n";
    if (status != Fircompiler->Ok || movie == nil || string paths != expected) {
        sys->print("%s %s\n", file, note);
        raise "fail: normal SWF build reported an incorrect source set";
    }
    sys->print("PASS compiled SWF selected only its entry and imported source\n");
}

# EN: Send the same synchronous control request used by the desktop to its
# borrowed scene owner. Return the admitted reply without bypassing the pane.
# RU: Передать владельцу сцены тот же синхронный запрос, что посылает
# рабочий стол. Вернуть подтверждённый ответ штатного окна.
panerequest(owner: chan of Idedeskpane->Request, operation: int, format: string,
    event: ref Uibridge->Message): Idedeskpane->Reply
{
    reply := chan of Idedeskpane->Reply;
    owner <-= Idedeskpane->Request(1, operation, format, event, nil, reply);
    return <-reply;
}


# EN: Dispatch a scalar scene event, with either a revision or a source epoch.
# RU: Отправить событие сцены с ревизией либо поколением привязки исходника.
control(owner: chan of Idedeskpane->Request, id, operation, flags, first, second: int,
    body: string): Idedeskpane->Reply
{
    return panerequest(owner, Idedeskpane->VectorControl, "",
        ref Uibridge->Message(Uibridge->Request, id, operation, flags, first, second, body));
}


# EN: Decode the owner-issued clip descriptor and build the tab's reveal event.
# RU: Прочитать исходный дескриптор клипа и собрать запрос перехода вкладки.
objecttarget(sys: Sys, descriptor: string): ref Uibridge->Message
{
    (count, rows) := sys->tokenize(descriptor, "\n");
    if (count != 4) {
        raise "fail: expected one held root placement and a nested instance";
    }
    (nil, fields) := sys->tokenize(hd rows, "|");
    route := hd tl tl rows + "\n" + hd tl tl tl rows;
    return ref Uibridge->Message(Uibridge->Request, int hd tl tl fields, Idedeskpane->RevealBoundSource,
        int hd fields, int hd tl rows, int hd tl fields, route);
}


# EN: Verify that the resolved frame and selected instance match the owner's
# projected overlay. A different copy of the same symbol has different bytes.
# RU: Сверить кадр и экземпляр с обводкой владельца. У другой копии того же
# символа получаются другие байты выделения.
checktarget(owner: chan of Idedeskpane->Request, target: ref Uibridge->Message, frame: int, overlay: string): string
{
    result := panerequest(owner, Idedeskpane->VectorControl, "", target);
    snapshot := panerequest(owner, Idedeskpane->Snapshot, "paired-as3", nil);
    if (result.status != Idecore->Ok || result.rangefirst != frame || len snapshot.parts != 4 ||
        snapshot.parts[3] == "" || (overlay != "" && snapshot.parts[3] != overlay)) {
        raise "fail: moved object tab did not restore its held exposure and selected instance";
    }
    return snapshot.parts[3];
}


# EN: Read each saved script at a frame through the scene serializer.
# RU: Прочитать сохранённые скрипты кадра через штатную сериализацию сцены.
checkscripts(vector: Idevector, owner: chan of Idedeskpane->Request, frame: int, expected: array of string)
{
    saved := panerequest(owner, Idedeskpane->FetchSource, "", nil);
    (status, doc) := vector->parse(saved.transfer);
    if (status != vector->Ok) {
        raise "fail: retimed scene did not serialize";
    }
    fields := array[] of {vector->FrameScriptAS1, vector->FrameScript, vector->FrameScriptAS3};
    for (i := 0; i < len fields; i++) {
        (code, nil, nil) := vector->moviefield(doc, frame, fields[i], 0, "");
        if (code != expected[i]) {
            raise "fail: retimed source bytes differ on frame " + string frame + " dialect " + string (i+1);
        }
    }
    (label, nil, nil) := vector->moviefield(doc, 2, vector->FrameLabel, 0, "");
    if (label != "Marker") {
        raise "fail: key retiming moved a frame label";
    }
}


# EN: Move, copy and replay a checked key with all three frame dialects and a
# held nested instance. A draft can apply only to its current live frame.
# RU: Перенести, скопировать и отменить ключ с тремя диалектами и вложенным
# экземпляром. Черновик применяется только к своему текущему кадру.
checkretime(sys: Sys, vector: Idevector, source: string)
{
    panes := load Idedeskpane Idedeskpane->PATH;
    owner := panes->start(panes->Vector, "", source);
    initial := panerequest(owner, panes->Snapshot, "paired-as3", nil);
    rev := initial.revision;
    control(owner, 0, panes->SceneSeek, rev, 0, 2, "");
    script := control(owner, 0, panes->ReadFrameSource, rev, 2, 0, "");
    (nil, fields) := sys->tokenize(script.transfer, "|");
    epoch := int hd fields;
    token := int hd tl tl fields;
    if (script.status != Idecore->Ok || token != 2 || script.rangefirst != 2) {
        raise "fail: original frame tab identity";
    }
    control(owner, 0, panes->SceneSeek, rev, 0, 3, "");
    left := control(owner, 1, panes->ReadObjectScript, rev, 115, 115, "2");
    right := control(owner, 1, panes->ReadObjectScript, rev, 255, 115, "2");
    chosen := objecttarget(sys, right.transfer);
    overlay := checktarget(owner, chosen, 3, "");
    if (overlay == checktarget(owner, objecttarget(sys, left.transfer), 3, "")) {
        raise "fail: fixture cannot distinguish the two placements";
    }
    moved := control(owner, 0, panes->SceneKeyMove, rev, 2, 4, "");
    if (moved.status != Idecore->Ok || moved.revision != rev+1) {
        raise "fail: key move was not one scene transaction";
    }
    rev = moved.revision;
    blank := array[] of {"", "", ""};
    original := array[] of {"706c617928293b", "73746f7028293b", "73746f7028293b"};
    checkscripts(vector, owner, 2, blank);
    checkscripts(vector, owner, 4, original);
    control(owner, 0, panes->SceneSeek, rev, 0, 2, "");
    vacated := control(owner, 0, panes->ReadFrameSource, rev, 2, 0, "");
    (nil, fresh) := sys->tokenize(vacated.transfer, "|");
    newtoken := int hd tl tl fresh;
    if (vacated.status != Idecore->Ok || newtoken <= Idevector->MaxSceneFrames) {
        raise "fail: reused the moved tab's identity at its old frame";
    }
    checktarget(owner, chosen, 5, overlay);
    if (control(owner, 0, panes->SceneKeyMove, rev, 4, 6, "").status != Idecore->Conflict) {
        raise "fail: retime overwrote the destination dialect";
    }
    frame := control(owner, 2, panes->RevealBoundSource, epoch, token, 0, "");
    if (frame.status != Idecore->Ok || frame.rangefirst != 4 || frame.revision != rev) {
        raise "fail: original frame tab did not follow the move";
    }
    copied := control(owner, 0, panes->SceneKeyCopy, rev, 4, 2, "");
    if (copied.status != Idecore->Ok || copied.revision != rev+1) {
        raise "fail: copy into vacated frame";
    }
    checkscripts(vector, owner, 2, blank);
    checktarget(owner, chosen, 5, overlay);
    undone := control(owner, 0, 5, copied.revision, 0, 0, "");
    undone = control(owner, 0, 5, undone.revision, 0, 0, "");
    checktarget(owner, chosen, 3, overlay);
    checkscripts(vector, owner, 2, original);
    if (control(owner, 2, panes->RevealBoundSource, epoch, token, 0, "").rangefirst != 2) {
        raise "fail: Undo lost the frame tab";
    }
    if (control(owner, 1, panes->ApplyFrameSource, epoch, 2, newtoken, "2|~|706c617928293b").status !=
        Idecore->Conflict) {
        raise "fail: a draft from the vacated frame could apply after Undo";
    }
    redone := control(owner, 0, 6, undone.revision, 0, 0, "");
    checktarget(owner, chosen, 5, overlay);
    saved := control(owner, 1, panes->ApplyFrameSource, epoch, 2, token, "2|73746f7028293b|706c617928293b");
    if (saved.status != Idecore->Ok || saved.rangefirst != 4 || saved.revision != redone.revision+1) {
        raise "fail: apply from old tab did not use the redone frame";
    }
    checkscripts(vector, owner, 4, array[] of {"706c617928293b", "706c617928293b", "73746f7028293b"});
    checkscripts(vector, owner, 6, array[] of {"", "706c617928293b", ""});
    panerequest(owner, panes->Shutdown, "", nil);
    sys->print("PASS source tabs followed a moved key and the same nested instance through Undo and Redo\n");
}
