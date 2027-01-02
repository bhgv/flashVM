# Copyright (c) 2026 bhgv
# EN: Exercise the same session owner used by the desktop against a real attached VM.
# RU: Проверить штатный владелец сессии рабочего стола с подключённой VM.
implement ReloadCheck;
include "sys.m";
include "idedebug.m";
include "idefileops.m";
include "attached_reload_diagnostic.b";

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


# EN: Wait briefly for a second resident in the fixture and return its exact ID.
# RU: Дождаться второй задачи в примере и вернуть её точный ID.
disworker(root: Idedebug->Reply): string
{
    worker: string;
    snapshot := root;
    for (i := 0; i < 30 && worker == nil; ++i) {
        (nil, fields) := sys->tokenize(snapshot.tasks, " \n");
        for (; fields != nil && tl fields != nil; fields = tl tl fields) {
            if (hd fields != root.taskid) {
                worker = hd fields;
                break;
            }
        }
        if (worker == nil) {
            sys->sleep(20);
            snapshot = send(Idedebug->Snapshot, nil, nil, nil);
        }
    }
    require(root.taskid != nil && (snapshot.taskflags & 1) != 0 && worker != nil, "Dis task registry");
    return worker;
}


# EN: Select two independent locals snapshots while the paused worker owns the display hold.
# RU: Выбирать два независимых снимка локальных данных при остановленной фоновой задаче.
checkdisresidents(root: Idedebug->Reply)
{
    worker := disworker(root);
    selected := send(Idedebug->SelectTask, nil, worker, nil);
    require(selected.taskid == worker && selected.status == Idedebug->Ok, "select worker");
    selected = send(Idedebug->Pause, nil, nil, nil);
    require(selected.watch != nil && selected.watch.stop != root.watch.stop &&
        selected.watch.rows != root.watch.rows, "independent worker locals");
    parked := displayticks("paused");
    answer := send(Idedebug->SelectTask, nil, root.taskid, nil);
    require(answer.watch != nil && answer.watch.stop == root.watch.stop, "root stop restored");
    answer = send(Idedebug->Continue, nil, nil, nil);
    require(answer.status == Idedebug->Ok && answer.watch == nil, "root alone resumed");
    sys->sleep(115);
    require(displayticks("paused") == parked, "running selection woke a display held by another resident");
    answer = send(Idedebug->SelectTask, nil, worker, nil);
    require(answer.watch != nil && answer.watch.stop == selected.watch.stop &&
        answer.watch.rows == selected.watch.rows, "worker retained exact locals across selection");
    answer = send(Idedebug->Continue, nil, nil, nil);
    require(answer.status == Idedebug->Ok, "continue worker");
    sys->sleep(115);
    require(displayticks("running") > parked, "display did not resume after the last task continued");
    answer = send(Idedebug->SelectTask, nil, root.taskid, nil);
    require(answer.taskid == root.taskid && answer.status == Idedebug->Ok, "select root for source test");
    answer = send(Idedebug->Pause, nil, nil, nil);
    require(answer.watch != nil, "pause root for source test");
    sys->print("PASS Dis resident selection, independent locals and shared display clock\n");
}


# EN: Require the expected value of samples[36] in a copied page or replay.
# RU: Проверить значение samples[36] в скопированной странице или повторном снимке.
dispagevalue(page: string): int
{
    (nil, fields) := sys->tokenize(page, " ;\t\n");
    for (; fields != nil && tl fields != nil; fields = tl fields) {
        if (hd fields == "5b33365d" && hd tl fields == "30783239") {
            return 1;
        }
    }
    return 0;
}


# EN: Check source control and return the exact Watch page request from the original generation.
# RU: Проверить управление по исходнику и вернуть точный запрос страницы исходного поколения.
checkdisdisplay(events: ref Sys->FD): string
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
    query := answer.taskid + " " + answer.watch.stop + "/0 1 32 73616d706c6573";
    page := send(Idedebug->WatchPage, nil, query, nil);
    require(page.status == Idedebug->Ok && page.watch != nil && dispagevalue(page.watch.page), "attached Dis array page");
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
    stop := answer.watch.stop;
    answer = send(Idedebug->SelectFrame, nil, stop + " 1", nil);
    (nil, graph) := sys->tokenize(answer.watch.rows, " ;");
    require(answer.status == Idedebug->Ok && answer.watch.stop == stop && len answer.watch.frames >= 2 &&
        answer.watch.frames[:2] == "1 " && graph != nil && hd graph == "f1" &&
        len answer.watch.symbols >= 2 && answer.watch.symbols[:2] == "9 ", "caller source and locals");
    answer = send(Idedebug->Clear, nil, inner, nil);
    require(answer.status == Idedebug->Ok, "clear Dis source breakpoint in callee");
    parked = displayticks("paused");
    answer = send(Idedebug->Finish, nil, nil, nil);
    require(answer.status == Idedebug->Ok && answer.watch != nil &&
        len answer.watch.symbols >= 3 && answer.watch.symbols[:3] != "15 ", "Limbo step out: " + answer.source);
    answer = send(Idedebug->SelectFrame, nil, stop + " 1", nil);
    require(answer.status == Idedebug->Stale && answer.watch != nil && answer.watch.frames[:2] == "0 ",
        "stale frame selection survived a native step");
    require(displayticks("paused") == parked, "display advanced during Dis step out");
    answer = send(Idedebug->Continue, nil, nil, nil);
    require(answer.status == Idedebug->Ok, "resume Dis target");
    sys->sleep(115);
    require(displayticks("running") > parked, "display did not advance after Continue");
    sys->print("PASS Dis source breakpoint, single-step and synchronized SWF display\n");
    return query;
}


# EN: Verify clock acknowledgements through the target's own paired player.
# RU: Проверить подтверждения тактирования через собственный плеер цели.
checklinkeddisplay(answer: Idedebug->Reply)
{
    root := answer.taskid;
    worker := disworker(answer);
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
            answer = send(Idedebug->SelectTask, nil, worker, nil);
            require(answer.taskid == worker && answer.watch == nil, "linked display selected running worker");
        } else if (phase == 1) {
            answer = send(Idedebug->SelectTask, nil, root, nil);
            require(answer.taskid == root && answer.watch != nil, "linked display selected retained root");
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
        commands := sys->open("/.fd/8", Sys->OWRITE);
        repliesfd := sys->open("/.fd/9", Sys->OREAD);
        # A command pair without notifications must not establish an IDE session.
        # Без уведомлений пара командных дескрипторов не создаёт сессию IDE.
        rejected := send(Idedebug->Attach, ref Target.Dis(commands, repliesfd, 0, nil, "", nil),
            display, nil);
        require(!rejected.attached && rejected.status == Idedebug->Refused &&
            rejected.diagnostic != nil, "external attach without event stream");
        target = ref Target.Dis(commands, repliesfd, 0, sys->open("/.fd/10", Sys->OREAD), "", nil);
    }
    answer := send(Idedebug->Attach, target, display, nil);
    require(answer.attached && answer.status == Idedebug->Ok, "attach: " + answer.source);
    events := answer.events;
    mounted := !flash && sys->open("/mounted-target", Sys->OREAD) != nil;
    original := answer.taskid;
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
    oldworker := "";
    oldpage := "";
    if (!flash) {
        oldworker = disworker(answer);
    }
    if (!flash) {
        checkdisresidents(answer);
        oldpage = checkdisdisplay(events);
        answer = send(Idedebug->Pause, nil, nil, nil);
        require(answer.watch != nil, "pause again before editing");
        answer = send(Idedebug->Break, nil, nil, nil);
        require(answer.status == Idedebug->Ok && answer.watch.symbols != nil, "Dis breakpoint: " + answer.source);
        answer = send(Idedebug->Break, nil, "if 9 /reload_target.b\tcount >= 0", nil);
        require(answer.status == Idedebug->Ok, "Dis conditional point before Apply: " + answer.source);
    }
    (status, before) := files->read(sys, path, 8192);
    require(status == Idefileops->Ok, "fixture read");
    stop := answer.watch.stop;
    invalid := "var invalid = (\n";
    edits := ref Idedebug->Edit(path, before, invalid, 1) :: nil;
    answer = send(Idedebug->Step, nil, nil, edits);
    checkbuilderror(answer, path, invalid, stop);
    if (!flash) {
        (includeok, baseline) := files->read(sys, "/values.m", 8192);
        require(includeok == Idefileops->Ok, "read Dis include");
        broken := "Seed: con ;\n";
        draft := ref Idedebug->Edit("/values.m", baseline, broken, 1) :: nil;
        answer = send(Idedebug->Continue, nil, nil, draft);
        checkbuilderror(answer, "/values.m", broken, stop);
    }
    comment := "# ";
    if (flash) {
        comment = "// ";
    }
    after := comment + "inserted before the original source\n" + before;
    edits = ref Idedebug->Edit(path, before, after, 1) :: nil;
    answer = send(Idedebug->Step, nil, nil, edits);
    require(answer.status == Idedebug->Ok && answer.reloaded && answer.watch != nil &&
        answer.watch.symbols != nil && answer.diagnostic == nil, sys->sprint("reload Step status=%d reloaded=%d source=%s diagnostic=%s",
        answer.status, answer.reloaded, answer.source, answer.diagnostic));
    first := answer.taskid;
    require(flash || (first != original && first != nil), "Dis Step did not replace the original root in place");
    if (!flash) {
        displayticks("paused");
        (nil, points) := sys->tokenize(answer.points, "\n");
        moved := 0;
        for (; points != nil; points = tl points) {
            if (hd points == "L 10 2f72656c6f61645f7461726765742e62 636f756e74203e3d2030") {
                moved = 1;
            }
        }
        require(moved, "Dis conditional point did not relocate with its authored expression: " + answer.points);
        answer = awaitdisstop(events, send(Idedebug->Continue, nil, nil, nil));
        require(answer.watch != nil && answer.taskid == first && dispagevalue(answer.watch.replay),
            "Dis Watch page missing after Step rebuild: " + answer.source);
        stale := send(Idedebug->WatchPage, nil, oldpage, nil);
        require(stale.status == Idedebug->Stale, "old Watch page query admitted after replacement");
        (nil, fields) := sys->tokenize(answer.tasks, " \n");
        for (; fields != nil && tl fields != nil; fields = tl tl fields) {
            require(hd fields != original && hd fields != oldworker,
                "the previous Dis job survived its replacement");
        }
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
        require(clipstatus == Idefileops->Ok, "read nested source");
        edits = ref Idedebug->Edit("/other.as", clipbefore, "// edit the second clip frame\n" + clipbefore, 1) :: nil;
        answer = send(Idedebug->Break, nil, "if 3 /external.as\texternalMarker == 42", nil);
        require(answer.status == Idedebug->Ok, "external source point before loadMovie");
        (childstatus, childbefore) := files->read(sys, "/external.as", 8192);
        require(childstatus == Idefileops->Ok, "read external source");
        childedit := ref Idedebug->Edit("/external.as", childbefore, "var broken = (\n", 1);
        edits = childedit :: edits;
        held := send(Idedebug->Snapshot, nil, nil, nil);
        require(held.watch != nil, "child reload setup lost the stop");
        answer = send(Idedebug->Step, nil, nil, edits);
        checkbuilderror(answer, childedit.path, childedit.after, held.watch.stop);
        childedit.after = "// insert a line\nvar externalMarker = 42;" +
            childbefore[len "var externalMarker = 1;":];
    } else {
        edits = nil;
    }
    edits = ref Idedebug->Edit(path, after, comment + "continued rebuild\n" + after, 1) :: edits;
    answer = send(Idedebug->Continue, nil, nil, edits);
    require(answer.status == Idedebug->Ok && answer.reloaded && answer.diagnostic == nil,
        "reload Continue: " + answer.source);
    (persistedstatus, persisted) := files->read(sys, path, 8192);
    require(persistedstatus == Idefileops->Ok && persisted == before, "Apply changed the workspace file");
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
    if (!flash) {
        require(dispagevalue(answer.watch.replay), "Dis Watch page missing after Continue rebuild: " + answer.source);
        sys->print("PASS attached Dis Watch restored its array range under the replacement session\n");
    }
    require(flash || (answer.taskid != nil && answer.taskid != first && answer.taskid != original),
        "Dis Continue did not replace the previous root in place");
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
