# Copyright (c) 2026 bhgv
# EN: Dispatch build toolbar commands through the existing desktop pane owners.
# RU: Передача команд тулбара сборки владельцам окон рабочего стола.


# EN: Select the Limbo compiler and editor metadata for the active unsaved document.
# RU: Выбрать компилятор Limbo и метаданные редактора для активного черновика.
uselimbodraft(desktop: ref DesktopState)
{
    panes := desktop.panes;
    slot := desktop.active;
    if (slot == 2 && desktop.buildsource != 0) {
        slot = desktop.buildsource;
    }
    index := slot - 1;
    owner := desktop.windows[index];
    snapshot := panecall(owner, panes->Snapshot, "", nil);
    if (snapshot.kind != panes->Editor || snapshot.path != "") {
        panecall(desktop.windows[1], panes->SetText, "Select an unsaved source editor to switch it to Limbo.", nil);
        return;
    }
    name := desktop.draftnames[index];
    suffix := domains->suffix(name);
    if (suffix == ".b") {
        return;
    }
    name = name[:len name - len suffix];
    if (name == "") {
        name = "Untitled" + string slot;
    }
    name += ".b";
    family := sourcefamily(panes->Editor, name);
    if (desktop.families[index] != family) {
        classified := mdicall(desktop.membership, desktop.mdirevision, desktop.mdi->Reclassify, slot, family);
        if (classified.status != desktop.mdi->Ok) {
            panecall(desktop.windows[1], panes->SetText, "Could not switch the selected source to Limbo.", nil);
            return;
        }
        desktop.mdirevision = classified.revision;
        desktop.families[index] = family;
        desktop.request.operation = desktop.desk->SetContainer;
        desktop.request.window = slot;
        desktop.request.phase = classified.containers[index];
        desktop.request.x = family;
        desktop.view = deskcall(desktop.layout, desktop.request);
    }
    desktop.draftnames[index] = name;
    desktop.buildsource = slot;
    if (desktop.active != slot) {
        panefocuslost(desktop.windows[desktop.active - 1], panes, desktop.codec);
        desktop.active = slot;
        desktop.control = 0;
        desktop.shift = 0;
    }
    panecall(owner, panes->MarkDiagnostic, "", nil);
    panecall(desktop.windows[1], panes->SetText, "Limbo draft " + name + " is ready to build.", nil);
}


# EN: Build or revisit the error from source. Wait for the borrowed pane and
# file services. Return the slot to reveal (zero keeps focus) and the path of a
# newly opened include, whose owner is added to windows.
# RU: Собрать source или повторить переход к ошибке. Дождаться служб окна и
# файлов. Вернуть окно (ноль сохраняет фокус) и путь нового include,
# владелец которого добавлен в windows.
buildcommand(desktop: ref DesktopState, source, action: int): (int, string)
{
    panes := desktop.panes;
    debugger := desktop.debugger;
    Target: import debugger;
    windows := desktop.windows;
    shown := desktop.shown;
    drafts := desktop.draftnames;
    console := windows[1];
    if (action == Idetools->BuildLog) {
        return (2, "");
    }
    if (!source) {
        panecall(console, panes->SetText, "Select a source editor to build or show its error.", nil);
        return (2, "");
    }
    source = sourcetabentry(desktop, source);
    # EN: Keep the scene binding even when a tool window has focus.
    # RU: Сохранять привязку к сцене, пока активно окно инструментов.
    if (objectdraft(desktop, source) != nil) {
        if (action == Idetools->BuildDiagnostic) {
            return (source, "");
        }
        mode := 2;
        if (action == Idetools->RunBuffer) {
            mode = 1;
        } else if (action == Idetools->DebugBuffer) {
            mode = 3;
        }
        current := panecall(windows[source-1], panes->Snapshot, "", nil);
        if (saveobjectscript(desktop, source, current.revision, mode)) {
            return (source, "");
        }
        return (0, "");
    }
    operation := panes->Build;
    intent := "";
    if (action == Idetools->RunBuffer) {
        intent = "run";
    } else if (action == Idetools->DebugBuffer) {
        intent = "debug";
    } else if (action == Idetools->CompileBuffer) {
        intent = "compile";
    }
    if (action == Idetools->BuildDiagnostic) {
        operation = panes->Diagnostic;
    } else {
        for (slot := 0; slot < len windows; slot++) {
            if (windows[slot] != nil && shown[slot].annotation != nil) {
                panecall(windows[slot], panes->MarkDiagnostic, "", nil);
            }
        }
    }
    label := ref Uibridge->Message(Uibridge->Request, 0, 0, 0, 0, 0, drafts[source - 1]);
    includes: array of (string, array of byte);
    if (operation == panes->Build && desktop.shown[source - 1].kind == panes->Editor) {
        path := shown[source - 1].path;
        if (path == "") {
            path = drafts[source - 1];
        }
        includes = workspacebuffers(desktop, windows[source - 1], path, domains->suffix(path) == ".as3");
    }
    results := chan of Idedeskpane->Reply;
    windows[source - 1] <-= Idedeskpane->Request(1, operation, intent, label, includes, results);
    result := <-results;
    panecall(console, panes->SetText, result.diagnostic, nil);
    failure := result.failure;
    if (failure == nil) {
        if (result.status == Idecore->Ok) {
            rememberprojecttabs(desktop, source, result.symbols);
            if (intent == "run" || intent == "debug") {
                name := result.path;
                if (name == "") {
                    name = drafts[source - 1];
                }
                if (name != "" && name[0] != '/') {
                    name = "/" + name;
                }
                if (len name >= 2 && name[len name-2:] != ".b") {
                    if (desktop.paired) {
                        mode := 2;
                        session := 0;
                        if (intent == "debug") {
                            mode = 3;
                            if (domains->suffix(name) == ".as3") {
                                session = rememberas3movie(desktop, result.symbols, includes);
                            }
                        }
                        symbols := result.symbols;
                        if (mode == 2) {
                            symbols = nil;
                        }
                        if (mode == 3 && desktop.snapshotmode == "paired-as3" && domains->suffix(name) != ".as3") {
                            publishstandalonedebug(desktop, source, name, result.launchsource, symbols, result.artifact);
                        } else {
                            publishrun(desktop, mode, session, name, result.launchsource, symbols, result.artifact);
                        }
                        return (0, "");
                    }
                    panecall(console, panes->SetText, "ActionScript playback needs the paired graphical player.", nil);
                    return (2, "");
                }
                if (intent == "debug" && (desktop.debugattached || desktop.localdebug != nil)) {
                    panecall(console, panes->SetText, "Detach the current debugger before starting a local Dis run.", nil);
                    return (2, "");
                }
                (slot, pid, key, replacement) := runconsole(panes, windows, desktop.terminalnotices,
                    name, result.artifact, result.symbols, intent == "debug");
                if (key != "") {
                    desktop.localdebug = ref Target.Dis(nil, nil, pid, nil, key, replacement);
                    desktop.localconsole = windows[slot - 1];
                    desktop.localconsoleview = desktop.desk->Docked;
                    desktop.localeditor = windows[source - 1];
                    desktop.localpath = name;
                    desktop.localsource = result.launchsource;
                    desktop.localincludes = includes;
                    point := "local " + string pid + " " + key;
                    if (desktop.debugqueued == 0) {
                        desktop.debugqueued = Idetools->DebugDis;
                        desktop.debugqueuedpoint = point;
                        desktop.debugqueuedorigin = windows[slot - 1];
                    } else if (desktop.debugcount < len desktop.debugpending) {
                        tail := (desktop.debughead + desktop.debugcount) % len desktop.debugpending;
                        desktop.debugpending[tail] = DeferredDebug(Idetools->DebugDis, point, windows[slot - 1]);
                        desktop.debugcount++;
                    } else {
                        panecall(windows[slot - 1], panes->Shutdown, "", nil);
                        windows[slot - 1] = nil;
                        clearlocaldebug(desktop);
                        panecall(console, panes->SetText, "Wait for the current debugger commands to finish.", nil);
                        return (2, "");
                    }
                    return (0, "");
                }
                return (slot, "");
            }
            return (0, "");
        }
        return (2, "");
    }
    location := ref Uibridge->Message(Uibridge->Request, 1, failure.line, result.revision,
        failure.offset, failure.length, "");
    if (failure.file == "") {
        marked := panecall(windows[source - 1], panes->MarkDiagnostic, failure.note, location);
        if (marked.status == Idecore->Ok) {
            return (source, "");
        }
        return (2, "");
    }
    (selected, opened, problem) := openbuilderror(desktop.sys, panes, desktop.files, windows, shown, desktop.notices,
        failure.file, failure.note, location, failure.includesource);
    if (selected == 0) {
        panecall(console, panes->SetText, result.diagnostic + "\n" + problem, nil);
        return (2, "");
    }
    return (selected, opened);
}


# EN: Encode borrowed byte data as one ASCII fragment sequence payload.
# RU: Кодировать заимствованные байты в ASCII для передачи частями.
runhex(bytes: array of byte): string
{
    digits := array of byte "0123456789abcdef";
    encoded := array[2 * len bytes] of byte;
    for (index := 0; index < len bytes; index++) {
        octet := int bytes[index];
        encoded[2 * index] = digits[octet >> 4];
        encoded[2 * index + 1] = digits[octet & 15];
    }
    return string encoded;
}


RunBoundDebug: con 6; # Debug launch with an explicit source index / запуск с явным индексом исходников.


# EN: Hand the ordinary AVM1 editor the same source index used for scene scripts.
# Its captured slot identifies an untitled draft until the view admits the launch.
# RU: Передать обычному редактору AVM1 тот же индекс, что используется для сцен.
# Скопированный номер окна связывает безымянный черновик до приёма запуска.
publishstandalonedebug(desktop: ref DesktopState, slot: int, path, source: string, symbols, image: array of byte)
{
    pathname := runhex(array of byte path);
    compiled := swdstandalonesource(symbols, source);
    index := "ABC1\n" + pathname + " " + runhex(array of byte compiled) + "\n";
    metadata := "E|" + string slot + "|" + pathname + "\n";
    data := pathname + "\n" + runhex(array of byte index) + "\n" + runhex(symbols) + "\n" +
        runhex(image) + "\n" + runhex(array of byte metadata);
    sendrun(desktop, RunBoundDebug, data);
}


# EN: Read the exact standalone source embedded by the SWD linker. Expanded
# includes must display this snapshot instead of the original editor buffer.
# RU: Прочитать исходник, вложенный линкером SWD. При include показать
# развёрнутый снимок, а не первоначальный буфер редактора.
swdstandalonesource(symbols: array of byte, original: string): string
{
    if (len symbols < 38 || string symbols[:3] != "FWD" ||
        int symbols[4] != 3 || int symbols[24] != 0 || int symbols[28] != 1) {
        return original;
    }
    start := 36;
    while (start < len symbols && symbols[start] != byte 0) {
        start++;
    }
    start++;
    if (start >= len symbols) {
        return original;
    }
    end := start;
    while (end < len symbols && symbols[end] != byte 0) {
        end++;
    }
    if (end == len symbols) {
        return original;
    }
    return string symbols[start:end];
}


# EN: Send the linked movie and symbols. For standalone launches the AS3
# desktop consumes the movie and symbols without the extra source copy.
# RU: Передать собранный ролик и символы. При запуске отдельного файла
# рабочий стол AS3 использует ролик и символы без дополнительной копии кода.
publishrun(desktop: ref DesktopState, mode, session: int, path, source: string, symbols, image: array of byte)
{
    if (mode == 3 && domains->suffix(path) != ".as3") {
        source = swdstandalonesource(symbols, source);
    }
    if (desktop.snapshotmode == "paired-as3" && (mode == 2 || mode == 3)) {
        source = "";
    }
    data := runhex(array of byte path) + "\n" + runhex(array of byte source) + "\n" +
        runhex(symbols) + "\n" + runhex(image);
    if (session) {
        data += "\n" + desktop.codec->hexword(session);
    }
    sendrun(desktop, mode, data);
}


# EN: Deliver a complete build record as ordered bounded presentation fragments.
# RU: Передать запись сборки упорядоченными ограниченными фрагментами.
sendrun(desktop: ref DesktopState, mode: int, data: string)
{
    for (offset := 0; offset < len data; offset += Uibridge->MaxText) {
        stop := offset + Uibridge->MaxText;
        if (stop > len data) {
            stop = len data;
        }
        send(desktop.codec, desktop.output, desktop.desk->RunAsset, mode, offset, len data, data[offset:stop]);
    }
}


# EN: Reuse the matching editor and compare its content to the compiled overlay,
# or to the VFS source when the compiler used the workspace file.
# With no existing editor, admit the mark before publishing a new owner.
# Returns (slot, opened path, problem) and drains all private replies.
# RU: Сверить текст открытого редактора со снимком компилятора либо с исходником
# из VFS, если сборка читала файл. Для нового окна принять отметку до передачи
# владельца. Вернуть (окно, открытый путь, причина) после ответов.
openbuilderror(sys: Sys, panes: Idedeskpane, files: Idefileops, windows: array of chan of Idedeskpane->Request,
    shown: array of Idedeskpane->Reply, notices: chan of int, path, note: string,
    location: ref Uibridge->Message, includesource: array of byte): (int, string, string)
{
    text := string includesource;
    if (includesource == nil) {
        readstatus: int;
        (readstatus, text) = files->read(sys, path, Fircompiler->MaxWorkspaceSource);
        if (readstatus != files->Ok) {
            return (0, "", "Cannot open source file: " + path);
        }
    }
    free := -1;
    for (slot := 0; slot < len windows; slot++) {
        if (windows[slot] == nil) {
            if (free < 0) {
                free = slot;
            }
        } else if (shown[slot].kind == panes->Editor && shown[slot].path != "") {
            existing := shown[slot].path;
            if (existing != path) {
                fd := sys->open(existing, Sys->OREAD);
                if (fd != nil) {
                    existing = sys->fd2path(fd);
                }
            }
            if (existing == path) {
                if (location == nil) {
                    return (slot + 1, "", "");
                }
                if (location.id < 2) {
                    location.id = 2;
                }
                current := panecall(windows[slot], panes->Snapshot, "", nil);
                location.flags = current.revision;
                location.text = text;
                marked := panecall(windows[slot], panes->MarkDiagnostic, note, location);
                if (marked.status != Idecore->Ok) {
                    return (0, "", "The open source differs from the compiled revision or its error location is stale: " + path);
                }
                return (slot + 1, "", "");
            }
        }
    }
    if (includesource != nil) {
        return (0, "", "The editor used for this include has closed. Build again for a current diagnostic: " + path);
    }
    if (free < 0) {
        return (0, "", "Close a window to open the source of the error: " + path);
    }
    owner := panes->startnotified(panes->Editor, path, text, notices, free + 1);
    if (owner == nil) {
        return (0, "", "Cannot start an editor for " + path);
    }
    if (location != nil) {
        snapshot := panecall(owner, panes->Snapshot, "", nil);
        if (location.id < 2) {
            location.id = 2;
        }
        location.flags = snapshot.revision;
        location.text = text;
        marked := panecall(owner, panes->MarkDiagnostic, note, location);
        if (marked.status != Idecore->Ok) {
            panecall(owner, panes->Shutdown, "", nil);
            return (0, "", "The error location is no longer available in " + path);
        }
    }
    windows[free] = owner;
    return (free + 1, path, "");
}


# EN: Register a newly opened editor in the borrowed membership
# owner and its local metadata. Return the accepted registry revision.
# RU: Зарегистрировать открытый редактор у владельца группировки и в локальных
# данных. Вернуть новую принятую ревизию реестра.
registersource(membership: chan of Idemdi->Request, revision, slot, kind: int,
    families: array of int, draftnames: array of string, path: string): int
{
    family := sourcefamily(kind, path);
    registered := mdicall(membership, revision, Idemdi->Register, slot, family);
    if (registered.status != Idemdi->Ok) {
        raise "fail: opened source MDI registration";
    }
    families[slot - 1] = family;
    draftnames[slot - 1] = "";
    return registered.revision;
}


# EN: Reuse an existing terminal, or occupy the first free window slot.
# windows/shown are the desktop's owner channels and last copied snapshots.
# notices wakes the desktop for output. Return the terminal or console slot.
# RU: Показать существующий терминал или занять первое свободное окно.
# windows/shown содержат каналы владельцев и последние снимки. notices
# будит рабочий стол при выводе. Вернуть позицию терминала либо консоли.
shellwindow(panes: Idedeskpane, windows: array of chan of Idedeskpane->Request,
            shown: array of Idedeskpane->Reply, notices: chan of int): int
{
    free := -1;
    for (slot := 0; slot < len windows; slot++) {
        if (windows[slot] != nil && shown[slot].kind == panes->Terminal && shown[slot].path == "Terminal") {
            return slot + 1;
        }
        if (windows[slot] == nil && free < 0) {
            free = slot;
        }
    }
    if (free < 0) {
        panecall(windows[1], panes->SetText, "Close a window to open the terminal.", nil);
        return 2;
    }
    terminal := load Ideterminal Ideterminal->PATH;
    if (terminal != nil) {
        owner := terminal->start(notices, free + 1);
        if (owner != nil) {
            windows[free] = owner;
            return free + 1;
        }
    }
    panecall(windows[1], panes->SetText, "Cannot start the Inferno shell terminal.", nil);
    return 2;
}


# EN: Launch one image in a free terminal window and return its slot. Report
# failure in the build console; publish a new owner only after successful launch.
# RU: Запустить образ в свободном окне терминала и вернуть его номер. При
# ошибке показать журнал сборки. Публиковать владельца только после запуска.
runconsole(panes: Idedeskpane, windows: array of chan of Idedeskpane->Request,
           notices: chan of int, path: string, image, symbols: array of byte, debug: int):
    (int, int, string, chan of Idedebug->LocalRequest)
{
    free := -1;
    for (slot := 0; slot < len windows; slot++) {
        if (windows[slot] == nil) {
            free = slot;
            break;
        }
    }
    if (free < 0) {
        panecall(windows[1], panes->SetText, "Close a window to run the buffer.", nil);
        return (2, 0, "", nil);
    }
    terminal := load Ideterminal Ideterminal->PATH;
    if (terminal != nil) {
        start := len path;
        while (start > 0 && path[start - 1] != '/') {
            start--;
        }
        name := path[start:];
        if (len name > 22) {
            name = "…" + name[len name - 21:];
        }
        owner: chan of Idedeskpane->Request;
        pid := 0;
        key := "";
        replacement: chan of Idedebug->LocalRequest;
        if (debug) {
            if (len name > 12) {
                name = "…" + name[len name - 11:];
            }
            (owner, pid, key, replacement) = terminal->startdebug(notices, free + 1, "Debug console · " + name, image, symbols);
        } else {
            owner = terminal->startbuffer(notices, free + 1, "Run · " + name, image);
        }
        if (owner != nil) {
            windows[free] = owner;
            return (free + 1, pid, key, replacement);
        }
    }
    panecall(windows[1], panes->SetText, "Could not start the compiled buffer in a run console.", nil);
    return (2, 0, "", nil);
}
