# Copyright (c) 2026 bhgv
# EN: Schedule debugger commands and publish copied Watch snapshots to the paired view.
# RU: Планировать команды отладчика и публиковать снимки Watch в парное представление.

WatchPanel: con 2; # Debugger pane registry index.


# EN: Publish bounded, copied status and locals for an acknowledged tool or changed stop.
# RU: Передать ограниченную копию состояния и локальных значений после команды или смены остановки.
publishdebugstatus(desktop: ref DesktopState, slot: int, snapshot: ref Idedebug->Reply)
{
    flags := snapshot.attached | ((desktop.localdebug != nil) << 1) | ((snapshot.watch != nil) << 2);
    label := snapshot.source;
    (lines, location) := desktop.sys->tokenize(label, "\n");
    if (lines >= 3 && (flags & 6)) {
        label = hd location + "  " + hd tl tl location;
    }
    values := snapshot.data;
    if (len label > 100) {
        label = label[:100];
    }
    if (len values > 150) {
        values = values[:150];
    }
    if (snapshot.status != Idedebug->Ok && snapshot.id != 0) {
        label = "Debugger command failed (" + string snapshot.status + ").";
    }
    separator := string (array[] of {byte 31});
    status := label + separator + values;
    if (snapshot.watch != nil && snapshot.watch.symbols != "" &&
        len (array of byte status) + 1 + len snapshot.watch.symbols <= Uibridge->MaxText) {
        status += separator + snapshot.watch.symbols;
    }
    send(desktop.codec, desktop.output, Idedesktop->DebugStatusView, flags, snapshot.id, slot, status);
}


# EN: Submit one desktop command, with the exact existing attachment capability.
# RU: Передать команду стола с выбранным разрешением на подключение.
requestdebug(sys: Sys, debugger: Idedebug, session: chan of Idedebug->Request,
             answers: chan of Idedebug->Reply, action: int, point: string, edits: list of ref Idedebug->Edit,
             localdebug: ref Idedebug->Target)
{
    Target: import debugger;
    target: ref Idedebug->Target;
    operation := Idedebug->Snapshot;
    case action {
    0 =>
        operation = Idedebug->Poll;
    Idetools->DebugFlash =>
        target = ref Target.Flash("/debug-target/.state");
        operation = Idedebug->Attach;
    Idetools->DebugDis =>
        display := "/debug-display/.state";
        (available, nil) := sys->stat(display);
        screen := "";
        if (available == 0) {
            screen = display;
        }
        (count, parts) := sys->tokenize(point, " ");
        if (count == 3 && hd parts == "local") {
            if (localdebug != nil) {
                pick route := localdebug {
                Dis =>
                    if (string route.pid == hd tl parts && route.localkey == hd tl tl parts) {
                        target = localdebug;
                    }
                }
            }
            session <-= Idedebug->Request(action, 1, Idedebug->Attach, target, screen, nil, answers);
            return;
        }
        commands := sys->open("/.fd/8", Sys->OWRITE);
        replies := sys->open("/.fd/9", Sys->OREAD);
        events: ref Sys->FD;
        if (commands == nil || replies == nil) {
            commands = sys->open("/debug-target/commands", Sys->OWRITE);
            replies = sys->open("/debug-target/replies", Sys->OREAD);
            events = sys->open("/debug-target/events", Sys->OREAD);
        } else {
            events = sys->open("/.fd/10", Sys->OREAD);
        }
        target = ref Target.Dis(commands, replies, 0, events, "", nil);
        point = screen;
        operation = Idedebug->Attach;
    Idetools->DebugPause =>
        operation = Idedebug->Pause;
    Idetools->DebugContinue =>
        operation = Idedebug->Continue;
    Idetools->DebugStep =>
        operation = Idedebug->Step;
    Idetools->DebugNext =>
        operation = Idedebug->Next;
    Idetools->DebugDisOpIn =>
        operation = Idedebug->Step;
        point = "instruction";
    Idetools->DebugDisOpOver =>
        operation = Idedebug->Next;
        point = "instruction";
    Idetools->DebugSymbols =>
        operation = Idedebug->Symbols;
    Idetools->DebugWatchPage =>
        operation = Idedebug->WatchPage;
    Idetools->DebugWatchEdit =>
        operation = Idedebug->WatchEdit;
    Idetools->DebugPauseAll =>
        operation = Idedebug->PauseAll;
    Idetools->DebugContinueAll =>
        operation = Idedebug->ContinueAll;
    Idetools->DebugFinish =>
        operation = Idedebug->Finish;
    Idetools->DebugBreak =>
        operation = Idedebug->Break;
    Idetools->DebugClear =>
        operation = Idedebug->Clear;
    Idetools->DebugDetach or Idetools->DebugRestart or Idetools->DebugStop =>
        operation = Idedebug->Detach;
    Idetools->DebugTaskSelect =>
        operation = Idedebug->SelectTask;
    Idetools->DebugFrameSelect =>
        operation = Idedebug->SelectFrame;
    }
    session <-= Idedebug->Request(action, 1, operation, target, point, edits, answers);
}


# EN: Admit a positive line and resolved VFS path from the read-only source tab.
# The attached debugger still resolves the path against its own source map.
# RU: Принять положительную строку и разрешённый путь VFS из вкладки исходника.
# Подключённый отладчик сопоставляет путь со своей картой исходников.
debugtabpoint(text: string): string
{
    end := 5;
    while (end < len text && text[end] >= '0' && text[end] <= '9') {
        end++;
    }
    if (end == 5 || end + 2 >= len text || text[end] != ' ' || text[end + 1] != '/') {
        return nil;
    }
    number := text[5:end];
    line := int number;
    path := text[end+1:];
    if (line <= 0 || number != string line || len (array of byte path) > 256) {
        return nil;
    }
    for (at := 0; at < len path; ++at) {
        if (path[at] < ' ') {
            return nil;
        }
    }
    return text;
}


# EN: Wait between polls. A disconnected or busy desktop need not take a tick.
# RU: Выдержать паузу между опросами. Отключённый или занятый стол может не брать такт.
debugtimer(sys: Sys, tick, stop: chan of int)
{
    for (;;) {
        sys->sleep(250);
        alt {
        tick <-= 1 =>
            continue;
        <-stop =>
            return;
        }
    }
}


# EN: Start a temporary observation worker only for current providers without events.
# RU: Запустить временного наблюдателя только для текущих реализаций без событий.
startdebugtimer(desktop: ref DesktopState)
{
    if (desktop.debugtick == nil) {
        desktop.debugtick = chan of int;
        desktop.debugclockstop = chan[1] of int;
        spawn debugtimer(desktop.sys, desktop.debugtick, desktop.debugclockstop);
    }
}


# EN: Signal the temporary worker, then discard its private channels.
# RU: Остановить временного наблюдателя и больше не использовать его каналы.
stopdebugtimer(desktop: ref DesktopState)
{
    if (desktop.debugclockstop != nil) {
        desktop.debugclockstop <-= 1;
        desktop.debugclockstop = nil;
        desktop.debugtick = nil;
    }
}


# EN: Forward stream readiness without interpreting it as a stopped snapshot.
# This child waits on the delegated file or on the desktop, and can be cancelled in both places.
# RU: Передать готовность потока, не считая её снимком остановки.
# Дочерняя задача ждёт файл или рабочий стол. Оба ожидания отменяемы.
debugmonitor(sys: Sys, control: Processctl, fd: ref Sys->FD, changed, ready: chan of int)
{
    ready <-= control->pid();
    bytes := array[256] of byte;
    for (;;) {
        count := sys->read(fd, bytes, len bytes);
        changed <-= count;
        if (count <= 0) {
            return;
        }
    }
}


# EN: Watch the stream explicitly issued alongside the debugger's descriptor pair.
# RU: Читать поток, выданный вместе с парой дескрипторов отладчика.
startdebugmonitor(desktop: ref DesktopState, fd: ref Sys->FD)
{
    changed := chan of int;
    ready := chan of int;
    spawn debugmonitor(desktop.sys, desktop.scriptcontrol, fd, changed, ready);
    desktop.debugeventpid = <-ready;
    desktop.debugevents = changed;
}


# EN: Wait for private local launch revisions, copying only a ready/closed indication.
# RU: Ждать ревизии локального запуска, передавая только готовность/закрытие.
localdebugmonitor(control: Processctl, key: string, changed, ready: chan of int)
{
    ready <-= control->pid();
    runner := load Limboscript Limboscript->PATH;
    if (runner == nil) {
        changed <-= 0;
        return;
    }
    cursor := big 0;
    for (;;) {
        cursor = runner->debugrecv(key, cursor, -1);
        changed <-= cursor > big 0;
        if (cursor <= big 0) {
            return;
        }
    }
}


# EN: Start a cancellable scoped reader; no timer or foreign target status reads.
# RU: Запустить отменяемого читателя области без таймера и чтения чужих задач.
startlocaldebugmonitor(desktop: ref DesktopState, key: string)
{
    changed := chan of int;
    ready := chan of int;
    spawn localdebugmonitor(desktop.scriptcontrol, key, changed, ready);
    desktop.debugeventpid = <-ready;
    desktop.debugevents = changed;
}


# EN: Retire the exact reader before reusing its debugger route.
# RU: Завершить этот читатель до повторного использования отладочного маршрута.
stopdebugmonitor(desktop: ref DesktopState)
{
    if (desktop.debugeventpid > 0) {
        desktop.scriptcontrol->killwait(desktop.debugeventpid);
        desktop.debugeventpid = 0;
        desktop.debugevents = nil;
    }
}


# EN: Read idle stopped targets at one second, and running or pending ones at 250 ms.
# RU: Опросить бездействующую остановку раз в секунду, активную цель раз в 250 мс.
debugpollstride(sys: Sys, sample: Idedebug->Reply): int
{
    if (!sample.attached || sample.watch == nil) {
        return 0;
    }
    (nil, fields) := sys->tokenize(sample.tasks, " \n");
    for (; fields != nil; fields = tl fields) {
        if (hd fields == "r" || hd fields == "p" || hd fields == "t") {
            return 0;
        }
    }
    return 3;
}


# EN: Update the three pane owners. A status poll updates visible panes only.
# RU: Обновить владельцев трёх панелей. Опрос меняет только открытые панели.
debugwindows(panes: Idedeskpane, windows: array of chan of Idedeskpane->Request,
             slots: array of int, snapshot: ref Idedebug->Reply, paired: int)
{
    titles := array[] of {"Debug: source", "Debug: stack", "Debug: Watch"};
    bodies := array[] of {snapshot.source, snapshot.stack, snapshot.data};
    if (paired && snapshot.watch != nil) {
        bodies[WatchPanel] = "";
    } else if (snapshot.watch == nil && snapshot.data == "") {
        bodies[WatchPanel] = "Pause an attached target to inspect its variables.";
    }
    for (index := 0; index < len titles; ++index) {
        panel := index;
        if (paired && (snapshot.taskflags & 1)) {
            # The paired Dis view also depends on Watch for the source tabs and stack.
            # В парном режиме вкладки исходников и стек Dis тоже зависят от Watch.
            panel = (WatchPanel + index) % len titles;
        }
        slot := slots[panel];
        if (slot != 0 && windows[slot - 1] != nil) {
            panecall(windows[slot - 1], panes->SetText, bodies[panel], nil);
            continue;
        }
        if (!snapshot.attached || snapshot.id == 0 || (snapshot.id == Idetools->DebugWatch && panel != WatchPanel)) {
            continue;
        }
        for (free := 0; free < len windows; ++free) {
            if (windows[free] == nil) {
                owner := panes->start(panes->Debugger, titles[panel], bodies[panel]);
                if (owner != nil) {
                    windows[free] = owner;
                    slots[panel] = free + 1;
                }
                break;
            }
        }
    }
}


# EN: Ship a copied ASCII Watch graph in ordered fragments on the existing view stream.
# RU: Передать копию графа Watch последовательными частями существующего потока представления.
debugwatch(codec: Uibridge, output: chan of array of byte, slot, reset, reloaded, writeack: int,
    watch: ref Idedebug->Watch)
{
    flags := slot | (reset << 6) | (reloaded << 8) | (writeack << 12);
    rows := "";
    if (watch != nil) {
        rows = watch.rows;
        if (watch.page != nil) {
            flags |= 512;
            rows = watch.page;
        } else {
            flags |= 32 | (watch.writable << 14);
            if (watch.partial) {
                flags |= 16;
            }
            if (watch.symbols != "") {
                flags |= 128;
                rows = watch.symbols + "\n" + rows;
            }
            if (watch.stop != nil) {
                flags |= 1024;
                rows = watch.stop + "\n" + rows;
            }
            if (watch.frames != nil) {
                flags |= 2048;
                rows = watch.frames + "\n" + rows;
            }
            if (watch.replay != nil && len rows + len watch.replay + 2 <= 12288) {
                flags |= 32768;
                rows = watch.replay + "\n\n" + rows;
            }
        }
    }
    offset := 0;
    for (;;) {
        end := offset + Uibridge->MaxText;
        if (end > len rows) {
            end = len rows;
        }
        send(codec, output, Idedesktop->WatchView, flags, offset, len rows, rows[offset:end]);
        if (end == len rows) {
            return;
        }
        offset = end;
    }
}
