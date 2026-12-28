# Copyright (c) 2026 bhgv
# EN: Check that a held MovieClip keeps its descendants' sampled elapsed time.
# RU: Проверить сохранение времени потомков клипа на удерживаемом ключе.

implement Check;
include "sys.m";
include "idecore.m";
include "uibridge.m";
include "idevector.m";
include "idedeskpane.m";

Check: module { init: fn(); };

reply(owner: chan of Idedeskpane->Request, operation: int, event: ref Uibridge->Message): Idedeskpane->Reply
{
    result := chan of Idedeskpane->Reply;
    owner <-= Idedeskpane->Request(1, operation, "paired-as3", event, nil, result);
    return <-result;
}

init()
{
    sys := load Sys Sys->PATH;
    vector := load Idevector Idevector->PATH;
    panes := load Idedeskpane Idedeskpane->PATH;
    shape := "M 0 0 L 50 0 L 50 40 L 0 40 Z";
    source := "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1000\" height=\"600\" viewBox=\"0 0 1000 600\">\n" +
        "  <metadata id=\"flashvm-scene-v1\">\nM|12|3\n" +
        "T|1|Pulse|1|pulse_link|50|40\nL|PulseArt|1\nK|1\nP|start|0|14697540|0|1|~|" + shape + "\n" +
        "K|3\nP|end|0|2267477|0|1|~|" + shape + "\nE|1\n" +
        "T|2|Holder|2|holder_link|50|40\nL|HolderArt|1\nK|1\nP|nested|1|0|0|1|~|" + shape + "\nE|2\n" +
        "L|Back|1\nK|1\nP|base|0|2382532|0|1|~|" + shape + "\n" +
        "L|Front|1\nK|1\nP|holder|2|0|0|1|~|M 200 100 L 300 100 L 300 180 L 200 180 Z\n" +
        "</metadata>\n  <path id=\"base\" fill=\"#245ac4\" d=\"" + shape + "\"/>\n</svg>\n";
    (status, doc) := vector->parse(source);
    if (status != vector->Ok) {
        raise "fail: held scope fixture";
    }
    (slot, frame, age, affine, exterior) := vector->scopeprojection(doc, 3, 2, 220, 120, 1);
    if (slot != 2 || frame != 1 || age != 2 || len affine != 6 ||
        affine[0] != 2.0 || affine[3] != 2.0 || affine[4] != 200.0 || affine[5] != 100.0 ||
        len exterior != 1 || exterior[0].objectid != "base") {
        raise "fail: held scope pose or excluded placement";
    }
    (nil, source, nil) = vector->librarydraft(doc, slot);
    owner := panes->startlibraryat(source, 1, frame, age, nil, 0);
    if (owner == nil) {
        raise "fail: held scope owner";
    }
    snapshot := reply(owner, panes->Snapshot, nil);
    picked := reply(owner, panes->VectorControl, ref Uibridge->Message(Uibridge->Request, 1,
        panes->ReadPlacedClip, snapshot.revision, 20, 20, ""));
    if (picked.status != Idecore->Ok || picked.rangefirst != 1 || picked.rangelast != 3 || picked.first != 2) {
        raise "fail: held parent restarted nested MovieClip";
    }
    (parsed, draft) := vector->parse(source);
    (extent, nil, artwork) := vector->mixedexposureat(draft, 1, age);
    if (parsed != vector->Ok || extent != 1 || len artwork != 1 || artwork[0].color != 2267477) {
        raise "fail: incorrect nested artwork at the sampled placement time";
    }
    reply(owner, panes->Shutdown, nil);
    sys->print("PASS held scope retains its independently timed nested MovieClip\n");
}
