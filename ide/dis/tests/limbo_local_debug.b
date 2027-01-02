# Copyright (c) 2026 bhgv
# EN: Run a native debugger client and two stopped targets in the same DisVM.
# RU: Запустить клиент отладчика и две остановленные задачи в одной DisVM.
implement LocalDebug;
include "sys.m";
include "uibridge.m";
include "idecore.m";
include "idedeskpane.m";
include "idedebug.m";
include "ideterminal.m";
include "limboscript.m";

LocalDebug: module { init: fn(); };


# EN: Exchange a command with the real IDE debugger owner.
# RU: Обменяться командой со штатным владельцем отладчика IDE.
send(owner: chan of Idedebug->Request, operation: int, target: ref Idedebug->Target, point: string):
    Idedebug->Reply
{
    reply := chan of Idedebug->Reply;
    owner <-= Idedebug->Request(1, 1, operation, target, point, nil, reply);
    return <-reply;
}


# EN: Ask the debugger to apply a copied unnamed buffer before the execution command.
# RU: Передать отладчику копию неназванного буфера перед командой исполнения.
replace(owner: chan of Idedebug->Request, operation: int, before, after: string): Idedebug->Reply
{
    reply := chan of Idedebug->Reply;
    edits := ref Idedebug->Edit("/Untitled1.b", before, after, 1) :: nil;
    owner <-= Idedebug->Request(1, 1, operation, nil, "", edits, reply);
    return <-reply;
}


# EN: Exchange a command with the borrowed editor or terminal owner.
# RU: Обменяться командой с заимствованным редактором или терминалом.
request(pane: chan of Idedeskpane->Request, operation: int, intent: string, event: ref Uibridge->Message): Idedeskpane->Reply
{
    answer := chan of Idedeskpane->Reply;
    pane <-= Idedeskpane->Request(1, operation, intent, event, nil, answer);
    return <-answer;
}


# EN: Require an authored line-five diagnostic for a bad untitled draft.
# RU: Проверить диагностику пятой строки несохранённого черновика.
badsource(panes: Idedeskpane, label: ref Uibridge->Message, source, note: string)
{
    editor := panes->start(Idedeskpane->Editor, nil, source);
    answer := request(editor, Idedeskpane->Build, "compile", label);
    request(editor, Idedeskpane->Shutdown, nil, nil);
    if (answer.status == Idecore->Ok || answer.artifact != nil || answer.failure == nil ||
        answer.failure.file != nil || answer.failure.line != 5 || answer.failure.note != note) {
        raise "fail: wrong source diagnostic: " + answer.diagnostic;
    }
}


# EN: Read the mapped source line from an acknowledged stop.
# RU: Прочитать исходную строку подтверждённой остановки.
sourceline(answer: Idedebug->Reply): int
{
    if (answer.watch == nil) {
        return 0;
    }
    return int answer.watch.symbols;
}


# EN: Read a source stop only on revision changes with one overall deadline.
# RU: Читать остановку исходника по изменению ревизии и одному общему сроку.
awaitline(sys: Sys, runner: Limboscript, owner: chan of Idedebug->Request,
    answer: Idedebug->Reply, line: int): Idedebug->Reply
{
    key := answer.eventkey;
    cursor := runner->debugrecv(key, big 0, 0);
    started := sys->millisec();
    while (cursor > big 0 && sourceline(answer) != line) {
        answer = send(owner, Idedebug->Snapshot, nil, "");
        if (sourceline(answer) == line) {
            break;
        }
        remaining := 2000 - (sys->millisec() - started);
        if (remaining <= 0) {
            break;
        }
        cursor = runner->debugrecv(key, cursor, remaining);
    }
    return answer;
}


# EN: Compile a draft and exercise local attach, source breakpoints, stepping,
# frozen inspection and scope isolation while the supervising client keeps running.
# RU: Собрать черновик, проверить подключение, точки останова, шаг, снимок и
# изоляцию локальных сеансов при продолжающей работу управляющей задаче.
init()
{
    sys := load Sys Sys->PATH;
    panes := load Idedeskpane Idedeskpane->PATH;
    terminal := load Ideterminal Ideterminal->PATH;
    debugger := load Idedebug Idedebug->PATH;
    Target: import debugger;
    runner := load Limboscript Limboscript->PATH;
    prefix := "include \"sys.m\";\n\nsys := load Sys Sys->PATH;\ncount := 41;\n";
    draft := prefix + "sys->print(\"ab12\\n\");\ncount++;\nsys->sleep(2000);\n";
    label := ref Uibridge->Message;
    label.text = "Untitled1.b";
    badsource(panes, label, prefix + "sys.print(\"ab12\\n\");\n", "'sys' of type Sys cannot be qualified with .");
    badsource(panes, label, prefix + "sys->print(\"ab12\\n\";\n", "\")\" expected");
    editor := panes->start(Idedeskpane->Editor, nil, draft);
    built := request(editor, Idedeskpane->Build, "debug", label);
    if (built.status != Idecore->Ok || built.artifact == nil || built.symbols == nil || built.launchsource != draft) {
        raise "fail: " + built.diagnostic;
    }
    (first, pid, key, run) := terminal->startdebug(nil, 1, "Debug · Draft", built.artifact, built.symbols);
    (second, other, otherkey, nil) := terminal->startdebug(nil, 2, "Debug · Other", built.artifact, built.symbols);
    if (first == nil || second == nil || pid == other || key == otherkey) {
        raise "fail: two independent local targets";
    }
    owner := debugger->start(1);
    target := ref Target.Dis(nil, nil, pid, nil, key, run);
    answer := send(owner, Idedebug->Attach, target, "");
    if (answer.status != Idedebug->Ok || answer.watch == nil || answer.eventkey != key) {
        raise "fail: local attach: " + answer.source;
    }
    observer := debugger->start(1);
    observed := send(observer, Idedebug->Attach, ref Target.Dis(nil, nil, other, nil, otherkey, nil), "");
    if (observed.status != Idedebug->Ok || observed.eventkey != otherkey) {
        raise "fail: other scoped entry";
    }
    othercursor := runner->debugrecv(otherkey, big 0, 0);
    if (othercursor <= big 0 || runner->debugrecv(otherkey, othercursor, 40) != big -1) {
        raise "fail: idle debugger produced notifications";
    }
    refused := send(owner, Idedebug->SelectTask, nil, string other);
    if (refused.status == Idedebug->Ok) {
        raise "fail: another local session was selectable";
    }
    point := send(owner, Idedebug->Break, nil, "if 5 /Untitled1.b\tcount == 41");
    if (point.status != Idedebug->Ok) {
        raise "fail: local source point: " + point.diagnostic;
    }
    answer = send(owner, Idedebug->Continue, nil, "");
    answer = awaitline(sys, runner, owner, answer, 5);
    if (sourceline(answer) != 5) {
        raise "fail: local breakpoint: " + answer.source;
    }
    if (runner->debugrecv(otherkey, othercursor, 40) != big -1) {
        raise "fail: unrelated target woke a stopped scope";
    }
    edit := answer.watch.stop + " 0 636f756e74 30783239 3939";
    answer = send(owner, Idedebug->WatchEdit, nil, edit);
    if (answer.status != Idedebug->Ok || answer.watch == nil || !answer.watch.writable) {
        raise "fail: edit unsaved source local: " + answer.source;
    }
    (nil, values) := sys->tokenize(answer.watch.rows, " ;");
    changed := 0;
    for (; values != nil; values = tl values) {
        changed = changed || hd values == "30783633";
    }
    if (!changed) {
        raise "fail: edited value missing on the same stop";
    }
    answer = send(owner, Idedebug->Step, nil, "instruction");
    if (answer.status != Idedebug->Ok || sys->open("/Untitled1.b", Sys->OREAD) != nil) {
        raise "fail: step unsaved source";
    }
    beforefail := answer.watch.stop;
    invalid := prefix + "sys->print(\"ab12\\n\";\n";
    answer = replace(owner, Idedebug->Continue, draft, invalid);
    failed := answer.builderror;
    if (answer.status != Idedebug->Refused || answer.reloaded || answer.watch == nil ||
        answer.watch.stop != beforefail || answer.taskid != string pid || failed == nil ||
        failed.path != "/Untitled1.b" || failed.line != 5 || failed.offset < 0 || string failed.source != invalid) {
        raise "fail: invalid draft did not preserve the stop and expose its source error: " + answer.source;
    }
    newer := "# first edit\n" + draft;
    answer = replace(owner, Idedebug->Step, draft, newer);
    if (answer.status != Idedebug->Ok || !answer.reloaded || answer.taskid == string pid || answer.watch == nil ||
        answer.catalog == nil) {
        raise "fail: replace and stop at new entry: " + answer.source;
    }
    if (answer.eventkey == key || runner->debugrecv(key, big 0, 0) != big 0) {
        raise "fail: reload did not retire the old notification scope";
    }
    fresh := answer.taskid;
    answer = send(owner, Idedebug->Continue, nil, "");
    answer = awaitline(sys, runner, owner, answer, 6);
    if (sourceline(answer) != 6) {
        raise "fail: relocated conditional breakpoint: " + answer.source;
    }
    answer = replace(owner, Idedebug->Continue, newer, "include ;\n");
    if (answer.status == Idedebug->Ok || answer.reloaded || answer.taskid != fresh || sourceline(answer) != 6) {
        raise "fail: invalid build displaced the stopped image";
    }
    answer = replace(owner, Idedebug->Continue, newer, "# second edit\n" + newer);
    if (answer.status != Idedebug->Ok || !answer.reloaded || answer.taskid == fresh) {
        raise "fail: replace and continue: " + answer.source;
    }
    answer = awaitline(sys, runner, owner, answer, 7);
    transcript := request(first, Idedeskpane->FetchSource, nil, nil).transfer;
    if (sourceline(answer) != 7 || transcript != "\n[Program restarted]\n\n[Program restarted]\n" ||
        sys->open("/Untitled1.b", Sys->OREAD) != nil) {
        raise "fail: reload did not preserve the console and source points: " + answer.source + transcript;
    }
    send(owner, Idedebug->Shutdown, nil, "");
    request(first, Idedeskpane->Shutdown, nil, nil);
    send(observer, Idedebug->Shutdown, nil, "");
    request(second, Idedeskpane->Shutdown, nil, nil);
    if (runner->debugrecv(otherkey, othercursor, 0) != big 0) {
        raise "fail: closed scope remained available";
    }
    request(editor, Idedeskpane->Shutdown, nil, nil);
    sys->print("PASS in-process Limbo debugger: source point, stack, edit, step, isolated tasks and shutdown\n");
}
