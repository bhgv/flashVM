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

upload(files: Idefileops, path: string)
{
    (status, image) := files->readbytes(sys, "/initial.swf", 8192);
    require(status == Idefileops->Ok, "initial Flash fixture");
    data := array[len image+4] of byte;
    data[0] = byte (len image >> 24);
    data[1] = byte (len image >> 16);
    data[2] = byte (len image >> 8);
    data[3] = byte len image;
    data[4:] = image;
    fd := sys->open(path, Sys->OWRITE);
    require(fd != nil && sys->write(fd, data, len data) == len data, "initial Flash upload");
}


# EN: Read ordinary player ticks, checking the presentation clock and unattached debugger.
# RU: Прочитать такты плеера, проверив режим отображения и отсутствие отладки Flash.
displayticks(mode: string): int
{
    fd := sys->open("/debug-display/.state", Sys->OREAD);
    bytes := array[8192] of byte;
    require(fd != nil, "missing display state");
    size := sys->readn(fd, bytes, len bytes);
    require(size > 0, "empty display state");
    (nil, rows) := sys->tokenize(string bytes[:size], "\n");
    state := "";
    ticks := -1;
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (len row > 6 && row[:6] == "state=") {
            state = row[6:];
        }
        if (len row > 6 && row[:6] == "ticks=") {
            ticks = int row[6:];
        }
        require(len row < 12 || row[:12] != "debug.state=", "Flash debugger was attached to the display");
    }
    require(state == mode && ticks >= 0, "display expected " + mode + ", got " + state);
    return ticks;
}


# EN: Wait without a timer. The stream invalidates snapshots, so wait for an acknowledged stop.
# RU: Ждать без таймера. Поток сообщает об изменении снимка. Повторять до подтверждения остановки.
awaitdisstop(events: ref Sys->FD, answer: Idedebug->Reply): Idedebug->Reply
{
    notices := array[256] of byte;
    for (i := 0; i < 12 && answer.watch == nil; ++i) {
        require(sys->read(events, notices, len notices) > 0, "Dis stop notification lost");
        answer = send(Idedebug->Poll, nil, nil, nil);
    }
    return answer;
}


# EN: Check line markers, automatic breakpoint pauses, and ordinary resumed display ticks.
# RU: Проверить метки строк, паузу по точке останова и возобновление тактов плеера.
checkdisdisplay(events: ref Sys->FD)
{
    parked := displayticks("paused");
    sys->sleep(110);
    require(displayticks("paused") == parked, "display advanced during Dis pause");
    point := "line 8 /reload_target.b";
    answer := send(Idedebug->Break, nil, point, nil);
    (nil, rows) := sys->tokenize(answer.points, "\n");
    marked := 0;
    for (; rows != nil; rows = tl rows) {
        if (hd rows == "L 8 2f72656c6f61645f7461726765742e62") {
            marked = 1;
        }
    }
    require(answer.status == Idedebug->Ok && marked, "Limbo source point was not confirmed: " + answer.points);
    answer = send(Idedebug->Continue, nil, nil, nil);
    answer = awaitdisstop(events, answer);
    require(answer.watch != nil, "Limbo source breakpoint was not hit");
    parked = displayticks("paused");
    answer = send(Idedebug->Clear, nil, point, nil);
    require(answer.status == Idedebug->Ok && answer.points == "", "Limbo source point was not cleared");
    answer = send(Idedebug->Next, nil, "instruction", nil);
    require(answer.status == Idedebug->Ok && answer.watch != nil &&
        len answer.watch.symbols >= 2 && answer.watch.symbols[:2] == "8 ", "raw Dis next must stay on line 8");
    answer = send(Idedebug->Next, nil, nil, nil);
    require(answer.status == Idedebug->Ok && answer.watch != nil &&
        len answer.watch.symbols >= 2 && answer.watch.symbols[:2] == "9 ", "Limbo Next must reach line 9");
    require(displayticks("paused") == parked, "display advanced during a Dis step");
    inner := "line 15 /reload_target.b";
    answer = send(Idedebug->Break, nil, inner, nil);
    require(answer.status == Idedebug->Ok, "Dis source breakpoint in callee");
    answer = send(Idedebug->Continue, nil, nil, nil);
    answer = awaitdisstop(events, answer);
    require(answer.watch != nil && len answer.watch.symbols >= 3 && answer.watch.symbols[:3] == "15 ",
        "did not stop inside the callee: " + answer.source);
    answer = send(Idedebug->Clear, nil, inner, nil);
    require(answer.status == Idedebug->Ok, "clear Dis source breakpoint in callee");
    parked = displayticks("paused");
    answer = send(Idedebug->Finish, nil, nil, nil);
    require(answer.status == Idedebug->Ok && answer.watch != nil &&
        len answer.watch.symbols >= 3 && answer.watch.symbols[:3] != "15 ", "Limbo step out: " + answer.source);
    require(displayticks("paused") == parked, "display advanced during Dis step out");
    answer = send(Idedebug->Continue, nil, nil, nil);
    require(answer.status == Idedebug->Ok, "resume Dis target");
    sys->sleep(115);
    require(displayticks("running") > parked, "display did not advance after Continue");
    sys->print("PASS Dis source breakpoint, single-step and synchronized SWF display\n");
}


# EN: Verify clock acknowledgements through the target's own paired player.
# RU: Проверить подтверждения тактирования через собственный плеер цели.
checklinkeddisplay(answer: Idedebug->Reply)
{
    for (phase := 0; phase < 3; ++phase) {
        expected := "Display: running";
        if (phase == 1) {
            expected = "Display: paused";
        }
        (nil, rows) := sys->tokenize(answer.source, "\n");
        found := 0;
        for (; rows != nil; rows = tl rows) {
            found = found || hd rows == expected;
        }
        require(answer.status == Idedebug->Ok && found, "linked display: " + answer.source);
        if (phase == 0) {
            answer = send(Idedebug->Pause, nil, nil, nil);
        } else if (phase == 1) {
            answer = send(Idedebug->Continue, nil, nil, nil);
        }
    }
    send(Idedebug->Shutdown, nil, nil, nil);
    sys->print("PASS Dis controlled its own paired SWF display\n");
}


# EN: Follow the copied Array's cursors beyond the initial graph in the typed Flash service.
# RU: Прочитать страницы массива за пределами исходного графа через сервис Flash.
externalpage(answer: Idedebug->Reply)
{
    (nil, rows) := sys->tokenize(answer.watch.rows, ";");
    object := "";
    for (; rows != nil; rows = tl rows) {
        (count, columns) := sys->tokenize(hd rows, " ");
        if (count == 5 && hd tl tl columns == "object" && hd tl tl tl columns == "73616d706c6573") {
            object = (hd tl columns)[1:];
        }
        require(count != 5 || hd tl tl tl columns != "5b36335d", "tail was already in the initial graph");
    }
    require(object != "" && answer.watch.stop != nil,
        "missing external Array or stop identity in " + answer.watch.stop + ": " + answer.watch.rows);
    prefix := answer.taskid + " " + answer.watch.stop + " " + object + " ";
    cursor := "0";
    found := 0;
    for (i := 0; i < 16 && !found; ++i) {
        page := send(Idedebug->WatchPage, nil, prefix + cursor, nil);
        require(page.status == Idedebug->Ok && page.watch != nil, "typed watch page refused");
        (count, fields) := sys->tokenize(page.watch.page, " \t;");
        require(count >= 6, "invalid Watch page metadata");
        cursor = hd tl tl tl tl fields;
        for (; fields != nil; fields = tl fields) {
            if (hd fields == "5b36335d" && tl fields != nil && hd tl fields == "31303633") {
                found = 1;
            }
        }
        if (cursor == "0") {
            break;
        }
    }
    require(found, "typed Watch page omitted the uncopied tail");
    stale := send(Idedebug->WatchPage, nil, "0 1 " + object + " 0", nil);
    require(stale.status == Idedebug->Stale, "typed Watch reused an earlier stop");
    sys->print("PASS attached Watch pages and stale stop rejection\n");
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
    linked := sys->open("/linked-display", Sys->OREAD) != nil;
    target: ref Target;
    display := "";
    path := "/reload_target.b";
    if (flash) {
        upload(files, "/rpc/.upload");
        target = ref Target.Flash("/rpc/.state");
        path = "/frame-1.as";
    } else {
        if (!linked) {
            upload(files, "/debug-display/.upload");
            display = "/debug-display/.state";
        }
        target = ref Target.Dis(sys->open("/.fd/8", Sys->OWRITE), sys->open("/.fd/9", Sys->OREAD), 0,
            sys->open("/.fd/10", Sys->OREAD));
    }
    answer := send(Idedebug->Attach, target, display, nil);
    require(answer.attached && answer.status == Idedebug->Ok, "attach: " + answer.source);
    events := answer.events;
    require(flash || events != nil, "missing Dis event stream");
    if (linked) {
        checklinkeddisplay(answer);
        return;
    }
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
        checkdisdisplay(events);
        answer = send(Idedebug->Pause, nil, nil, nil);
        require(answer.watch != nil, "pause again before editing");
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
    if (!flash) {
        displayticks("paused");
    }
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
        answer = send(Idedebug->Break, nil, "if 3 /external.as\texternalMarker == 42", nil);
        require(answer.status == Idedebug->Ok, "external source point before loadMovie");
        (childstatus, childbefore) := files->read(sys, "/external.as", 8192);
        require(childstatus == Idefileops->Ok &&
            files->write(sys, "/external.as", "var broken = (\n") == Idefileops->Ok, "write invalid child source");
        edits = ref Idedebug->Edit("/external.as", childbefore) :: edits;
        answer = send(Idedebug->Step, nil, nil, edits);
        require(answer.status == Idedebug->Refused && !answer.reloaded && answer.watch != nil,
            "invalid external source lost the original stop");
        require(files->write(sys, "/external.as", "// insert a line\nvar externalMarker = 42;" +
            childbefore[len "var externalMarker = 1;":]) == Idefileops->Ok, "apply the external source");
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
    if (flash && sys->open("/child.swlp", Sys->OREAD) != nil) {
        found := 0;
        for (i := 0; i < 120 && !found; ++i) {
            if (answer.watch != nil) {
                (count, columns) := sys->tokenize(answer.watch.symbols, " ");
                found = count >= 3 && hd columns == "4" && hd tl tl columns == "2f65787465726e616c2e6173";
                if (!found) {
                    send(Idedebug->Continue, nil, nil, nil);
                }
            }
            if (!found) {
                sys->sleep(20);
                answer = send(Idedebug->Snapshot, nil, nil, nil);
            }
        }
        require(found, "loadMovie did not run the rebuilt child or hit its relocated condition: " + answer.source);
        require(sys->open("/assets/child.swf", Sys->OREAD) == nil, "reload wrote into the target asset namespace");
        sys->print("PASS rebuilt external SWF and its conditional breakpoint\n");
        externalpage(answer);
    }
    send(Idedebug->Shutdown, nil, nil, nil);
    engine := "DisVM";
    if (flash) {
        engine = "FlashVM";
    }
    sys->print("PASS attached %s Apply, Step and Continue retained relocated breakpoints\n", engine);
}
