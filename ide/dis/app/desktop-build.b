# Copyright (c) 2026 bhgv
# EN: Dispatch build toolbar commands through the existing desktop pane owners.
# RU: Передача команд тулбара сборки владельцам окон рабочего стола.


# EN: Build or revisit the error from source. Wait for the borrowed pane and
# file services. Return the slot to reveal (zero keeps focus) and the path of a
# newly opened include, whose owner is added to windows.
# RU: Собрать source или повторить переход к ошибке. Дождаться служб окна и
# файлов. Вернуть окно (ноль сохраняет фокус) и путь нового include,
# владелец которого добавлен в windows.
buildcommand(sys: Sys, panes: Idedeskpane, files: Idefileops, windows: array of chan of Idedeskpane->Request,
    shown: array of Idedeskpane->Reply, notices: chan of int, drafts: array of string, source, action: int): (int, string)
{
    console := windows[1];
    if (action == Idetools->BuildLog) {
        return (2, "");
    }
    if (!source) {
        panecall(console, panes->SetText, "Select a source editor to build or show its error.", nil);
        return (2, "");
    }
    operation := panes->Build;
    intent := "";
    if (action == Idetools->RunBuffer) {
        intent = "run";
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
    result := panecall(windows[source - 1], operation, intent, label);
    panecall(console, panes->SetText, result.diagnostic, nil);
    failure := result.failure;
    if (failure == nil) {
        if (result.status == Idecore->Ok && intent != "run") {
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
    (selected, opened, problem) := openbuilderror(sys, panes, files, windows, shown, notices,
        failure.file, failure.note, location);
    if (selected == 0) {
        panecall(console, panes->SetText, result.diagnostic + "\n" + problem, nil);
        return (2, "");
    }
    return (selected, opened);
}


# EN: Resolve an included source within the same namespace as the compiler.
# Reuse the matching editor and compare its content before moving its selection.
# With no existing editor, admit the mark before publishing a new owner.
# Returns (slot, opened path, problem) and drains all private replies.
# RU: Найти include в пространстве имён компилятора. У открытого редактора
# сравнить текст перед выделением. Для нового окна принять отметку до передачи
# владельца. Вернуть (окно, открытый путь, причина) после ответов.
openbuilderror(sys: Sys, panes: Idedeskpane, files: Idefileops, windows: array of chan of Idedeskpane->Request,
    shown: array of Idedeskpane->Reply, notices: chan of int, path, note: string,
    location: ref Uibridge->Message): (int, string, string)
{
    (readstatus, text) := files->read(sys, path, 2097152);
    if (readstatus != files->Ok) {
        return (0, "", "Cannot open source file: " + path);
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
                location.flags = shown[slot].revision;
                location.text = text;
                marked := panecall(windows[slot], panes->MarkDiagnostic, note, location);
                if (marked.status != Idecore->Ok) {
                    return (0, "", "The open source differs from the compiled file or its error location is stale: " + path);
                }
                return (slot + 1, "", "");
            }
        }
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
        if (windows[slot] != nil && shown[slot].kind == panes->Terminal) {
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
