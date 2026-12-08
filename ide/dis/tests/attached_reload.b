# Copyright (c) 2026 bhgv
# EN: Exercise the same session owner used by the desktop against a real attached VM.
# RU: Проверить штатный владелец сессии рабочего стола с подключённой VM.
implement ReloadCheck;
include "sys.m";
include "idedebug.m";
include "idefileops.m";

ReloadCheck: module {init: fn();};
sys: Sys;
replies: chan of Idedebug->Reply;
owner: chan of Idedebug->Request;

send(operation: int, target: ref Idedebug->Target, point: string,
    edits: list of ref Idedebug->Edit): Idedebug->Reply
{
    owner <-= Idedebug->Request(1, 1, operation, target, point, edits, replies);
    return <-replies;
}

require(accepted: int, diagnostic: string)
{
    if (!accepted) {
        sys->print("FAIL %s\n", diagnostic);
        raise "fail: attached debugger check";
    }
}

upload(files: Idefileops)
{
    (status, image) := files->readbytes(sys, "/initial.swf", 8192);
    require(status == Idefileops->Ok, "initial Flash fixture");
    data := array[len image+4] of byte;
    data[0] = byte (len image >> 24);
    data[1] = byte (len image >> 16);
    data[2] = byte (len image >> 8);
    data[3] = byte len image;
    data[4:] = image;
    fd := sys->open("/rpc/.upload", Sys->OWRITE);
    require(fd != nil && sys->write(fd, data, len data) == len data, "initial Flash upload");
}


init()
{
    sys = load Sys Sys->PATH;
    debug := load Idedebug Idedebug->PATH;
    files := load Idefileops Idefileops->PATH;
    Target: import debug;
    owner = debug->start(1);
    replies = chan of Idedebug->Reply;
    flash := sys->open("/rpc/.state", Sys->OREAD) != nil;
    target: ref Target;
    path := "/reload_target.b";
    if (flash) {
        upload(files);
        target = ref Target.Flash("/rpc/.state");
        path = "/frame-1.as";
    } else {
        target = ref Target.Dis(sys->open("/.fd/8", Sys->OWRITE), sys->open("/.fd/9", Sys->OREAD), 0);
    }
    answer := send(Idedebug->Attach, target, nil, nil);
    require(answer.attached && answer.status == Idedebug->Ok, "attach: " + answer.source);
    if (flash) {
        require(answer.catalog != nil, "attached Flash catalog before Start");
        answer = send(Idedebug->Break, nil, "if 2 " + path + "\t1 == 1", nil);
        require(answer.status == Idedebug->Ok, answer.source);
        answer = send(Idedebug->Continue, nil, nil, nil);
    } else {
        answer = send(Idedebug->Pause, nil, nil, nil);
    }
    for (i := 0; i < 100 && answer.watch == nil; ++i) {
        sys->sleep(20);
        answer = send(Idedebug->Snapshot, nil, nil, nil);
    }
    require(answer.watch != nil, "original stop: " + answer.source);
    if (!flash) {
        answer = send(Idedebug->Break, nil, nil, nil);
        require(answer.status == Idedebug->Ok && answer.watch.symbols != nil, "Dis breakpoint: " + answer.source);
    }
    (status, before) := files->read(sys, path, 8192);
    require(status == Idefileops->Ok, "fixture read");
    edits := ref Idedebug->Edit(path, before) :: nil;
    require(files->write(sys, path, "var invalid = (\n") == Idefileops->Ok, "write invalid source");
    answer = send(Idedebug->Step, nil, nil, edits);
    require(answer.status == Idedebug->Refused && !answer.reloaded && answer.watch != nil, "invalid build lost the stop");
    comment := "# ";
    if (flash) {
        comment = "// ";
    }
    after := comment + "inserted before the original source\n" + before;
    require(files->write(sys, path, after) == Idefileops->Ok, "write changed source");
    answer = send(Idedebug->Step, nil, nil, edits);
    require(answer.status == Idedebug->Ok && answer.reloaded && answer.watch != nil &&
        answer.watch.symbols != nil && answer.diagnostic == nil, sys->sprint("reload Step status=%d reloaded=%d source=%s diagnostic=%s",
        answer.status, answer.reloaded, answer.source, answer.diagnostic));
    if (flash) {
        (count, nil) := sys->tokenize(answer.points, "\n");
        (fields, columns) := sys->tokenize(answer.points, " \n");
        require(count == 1 && fields == 4 && hd columns == "3" && hd tl tl tl columns == "31203d3d2031",
            "moved Flash condition: " + answer.points);
    }
    if (flash && sys->open("/project.swlp", Sys->OREAD) != nil) {
        (status, data) := files->readbytes(sys, "/rpc/.debug-sources", 32768);
        catalog := string data;
        (nil, names) := sys->tokenize(catalog, " \n");
        found := 0;
        for (; names != nil; names = tl names) {
            if (hd names == "2f636c69702e6173" || hd names == "2f6f746865722e6173") {
                ++found;
            }
        }
        require(status == Idefileops->Ok && found == 2, "nested scene source catalog");
        answer = send(Idedebug->Break, nil, "line 1 /other.as", nil);
        require(answer.status == Idedebug->Ok, "break in second clip frame");
        (clipstatus, clipbefore) := files->read(sys, "/other.as", 8192);
        require(clipstatus == Idefileops->Ok &&
            files->write(sys, "/other.as", "// edit the second clip frame\n" + clipbefore) == Idefileops->Ok,
            "apply nested source change");
        edits = ref Idedebug->Edit("/other.as", clipbefore) :: nil;
    } else {
        edits = nil;
    }
    require(files->write(sys, path, comment + "continued rebuild\n" + after) == Idefileops->Ok, "write second source");
    edits = ref Idedebug->Edit(path, after) :: edits;
    answer = send(Idedebug->Continue, nil, nil, edits);
    require(answer.status == Idedebug->Ok && answer.reloaded && answer.diagnostic == nil,
        "reload Continue: " + answer.source);
    if (flash && sys->open("/project.swlp", Sys->OREAD) != nil) {
        (nil, points) := sys->tokenize(answer.points, "\n");
        relocated := 0;
        for (; points != nil; points = tl points) {
            (nil, tokens) := sys->tokenize(hd points, " ");
            if (hd tokens == "2" && hd tl tl tokens == "2f6f746865722e6173") {
                relocated = 1;
            }
        }
        require(relocated, "second clip frame breakpoint did not move with its source");
    }
    sawpoint := 0;
    for (i = 0; i < 100; ++i) {
        answer = send(Idedebug->Snapshot, nil, nil, nil);
        if (answer.watch != nil) {
            sawpoint = 1;
            break;
        }
        sys->sleep(20);
    }
    require(sawpoint, "replacement breakpoint stop: " + answer.source);
    send(Idedebug->Shutdown, nil, nil, nil);
    engine := "DisVM";
    if (flash) {
        engine = "FlashVM";
    }
    sys->print("PASS attached %s Apply, Step and Continue retained relocated breakpoints\n", engine);
}
