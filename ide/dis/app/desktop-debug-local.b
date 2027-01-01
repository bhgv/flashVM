# Copyright (c) 2026 bhgv
# EN: Own local Dis source identity and accept applied editor revisions in memory.
# RU: Хранить исходник локального Dis и принимать ревизии редактора в памяти.


# EN: Retire the desktop's associations for this local run. The console owns the actual task.
# RU: Удалить связи локального прогона на столе. Самой задачей владеет консоль.
clearlocaldebug(desktop: ref DesktopState)
{
    desktop.localdebug = nil;
    desktop.localconsole = nil;
    desktop.localconsoleview = 0;
    desktop.localeditor = nil;
    desktop.localpath = nil;
    desktop.localsource = nil;
    desktop.localincludes = nil;
    desktop.localrevisions = nil;
    desktop.localpublish = 0;
}


# EN: Capture named language buffers and the AS3 entry's matching scene snapshot.
# RU: Скопировать именованные буферы языка и соответствующий план сцены AS3.
workspacebuffers(desktop: ref DesktopState, entry: chan of Idedeskpane->Request, entrypath: string,
    as3: int): array of (string, array of byte)
{
    files := array[len desktop.windows] of (string, array of byte);
    count := 0;
    extension := domains->suffix(entrypath);
    avm1 := extension == ".as" || extension == ".as1" || extension == ".as2";
    scene := "";
    if (as3 && len entrypath > 4) {
        scene = entrypath[:len entrypath - 4] + ".swlp";
        if (scene[0] != '/') {
            scene = "/" + scene;
        }
    }
    for (slot := 0; slot < len desktop.windows; ++slot) {
        editor := desktop.windows[slot];
        path := desktop.shown[slot].path;
        if (editor == nil || editor == entry || desktop.shown[slot].kind != Idedeskpane->Editor || len path < 3) {
            continue;
        }
        suffix := domains->suffix(path);
        logical := path;
        if (logical[0] != '/') {
            logical = "/" + logical;
        }
        if ((as3 && suffix != ".as3" && logical != scene) ||
            (avm1 && suffix != ".as" && suffix != ".as1" && suffix != ".as2") ||
            (!as3 && !avm1 && suffix != ".m" && suffix != ".b" && suffix != ".bs")) {
            continue;
        }
        source := panecall(editor, Idedeskpane->FetchSource, "", nil);
        if (source.status == Idecore->Ok && source.path == path) {
            files[count++] = (logical, array of byte source.transfer);
        }
    }
    return files[:count];
}


# EN: Read the named Limbo buffers for a build or a debug rebuild.
# RU: Прочитать именованные буферы Limbo для сборки или пересборки отладчика.
workspaceincludes(desktop: ref DesktopState, entry: chan of Idedeskpane->Request): array of (string, array of byte)
{
    return workspacebuffers(desktop, entry, "", 0);
}


# EN: Queue admitted sources for publication next to the corresponding task snapshot.
# RU: Отложить принятые исходники до публикации соответствующего снимка задач.
publishlocaldebug(desktop: ref DesktopState)
{
    desktop.localpublish = desktop.paired;
}


# EN: Deliver the admitted source copies and ordinary entry editor slot to the paired view.
# RU: Передать копии принятых исходников и номер редактора точки входа парному представлению.
sendlocaldebug(desktop: ref DesktopState)
{
    desktop.localpublish = 0;
    slot := 0;
    for (index := 0; index < len desktop.windows && desktop.localeditor != nil; index++) {
        if (desktop.windows[index] == desktop.localeditor) {
            slot = index + 1;
            break;
        }
    }
    sendrun(desktop, 1, runhex(array of byte desktop.localpath) + "\n" +
        runhex(array of byte desktop.localsource) + "\n" + string slot + "\n");
    for (index = 0; index < len desktop.localincludes; ++index) {
        (path, data) := desktop.localincludes[index];
        sendrun(desktop, 4, runhex(array of byte path) + "\n" + runhex(data) + "\n\n");
    }
}


# EN: Focus the exact live editor or reopen its accepted snapshot in a draft pane.
# RU: Поднять точный живой редактор или открыть принятый снимок в черновике.
openlocaldebug(desktop: ref DesktopState, path: string): (int, string)
{
    if (desktop.localdebug == nil || !desktop.debugattached || path != desktop.localpath) {
        return (0, "The local Dis source is no longer active.");
    }
    free := -1;
    for (index := 0; index < len desktop.windows; index++) {
        owner := desktop.windows[index];
        if (owner == nil && free < 0) {
            free = index;
        } else if (owner != nil && owner == desktop.localeditor) {
            publishlocaldebug(desktop);
            return (index + 1, "");
        }
    }
    if (free < 0) {
        return (0, "Close a window to reopen this Dis source.");
    }
    source := desktop.localsource;
    for (edits := desktop.debugedits; edits != nil; edits = tl edits) {
        if ((hd edits).path == path) {
            source = (hd edits).after;
            break;
        }
    }
    owner := desktop.panes->startnotified(Idedeskpane->Editor, nil, source, desktop.notices, free + 1);
    if (owner == nil) {
        return (0, "Could not reopen the Dis source buffer.");
    }
    desktop.windows[free] = owner;
    desktop.localeditor = owner;
    desktop.mdirevision = registersource(desktop.membership, desktop.mdirevision, free + 1, Idedeskpane->Editor,
        desktop.families, desktop.draftnames, path);
    at := len path - 1;
    for (; at >= 0 && path[at] != '/'; at--) {
    }
    desktop.draftnames[free] = path[at+1:];
    publishlocaldebug(desktop);
    return (free + 1, "");
}


# EN: Keep the exact accepted revision for the next run command without marking the file saved.
# RU: Сохранить принятую ревизию до команды исполнения без отметки записи файла.
applylocaldebug(desktop: ref DesktopState, owner: chan of Idedeskpane->Request, revision: int): Idedeskpane->Reply
{
    result := panecall(owner, Idedeskpane->FetchSource, "", nil);
    if (result.status == Idecore->Ok && result.revision == revision) {
        path := result.path;
        before := "";
        if (owner == desktop.localeditor) {
            path = desktop.localpath;
            before = desktop.localsource;
        } else {
            if (path != "" && path[0] != '/') {
                path = "/" + path;
            }
            before = localincludebefore(desktop, path);
        }
        edits: list of ref Idedebug->Edit;
        for (old := desktop.debugedits; old != nil; old = tl old) {
            if ((hd old).path != path) {
                edits = hd old :: edits;
            }
        }
        if (result.transfer != before) {
            edits = ref Idedebug->Edit(path, before, result.transfer, 1) :: edits;
        }
        desktop.debugedits = edits;
    } else {
        result.status = Idecore->Conflict;
        result.diagnostic = "The editor revision changed before Apply.";
    }
    result.transfer = nil;
    return result;
}


# EN: Return the include text in the executing image, or borrow the original workspace file.
# RU: Вернуть исходный текст include исполняемого образа либо прочитать исходный файл.
localincludebefore(desktop: ref DesktopState, path: string): string
{
    for (index := 0; index < len desktop.localincludes; ++index) {
        (name, data) := desktop.localincludes[index];
        if (name == path) {
            return string data;
        }
    }
    (status, before) := desktop.files->read(desktop.sys, path, Idefileops->WholeFile);
    if (status == Idefileops->Ok) {
        return before;
    }
    return "";
}


# EN: Give the debugger the entry first, then current includes and retained closed buffers.
# RU: Передать отладчику сначала точку входа, затем открытые include и закрытые буферы.
localbuildrevisions(desktop: ref DesktopState): list of ref Idedebug->Edit
{
    includes := workspaceincludes(desktop, desktop.localeditor);
    changes := desktop.debugedits;
    for (index := 0; index < len includes; ++index) {
        (path, data) := includes[index];
        if (!localeditcontains(changes, path) && path != desktop.localpath) {
            changes = ref Idedebug->Edit(path, localincludebefore(desktop, path), string data, 1) :: changes;
        }
    }
    for (index = 0; index < len desktop.localincludes; ++index) {
        (path, data) := desktop.localincludes[index];
        if (!localeditcontains(changes, path)) {
            changes = ref Idedebug->Edit(path, string data, string data, 1) :: changes;
        }
    }
    entry := ref Idedebug->Edit(desktop.localpath, desktop.localsource, desktop.localsource, 1);
    overlays: list of ref Idedebug->Edit;
    for (; changes != nil; changes = tl changes) {
        edit := hd changes;
        if (edit.path == entry.path) {
            entry = edit;
        } else {
            overlays = edit :: overlays;
        }
    }
    return entry :: overlays;
}


# EN: Check whether edits already carry the exact logical path.
# RU: Проверить, есть ли точный логический путь в списке правок.
localeditcontains(edits: list of ref Idedebug->Edit, path: string): int
{
    for (; edits != nil; edits = tl edits) {
        if ((hd edits).path == path) {
            return 1;
        }
    }
    return 0;
}


# EN: Accept only acknowledged local source copies and publish them to the read-only tabs.
# RU: Принять только подтверждённые копии исходников и передать их во вкладки просмотра.
commitlocalrevisions(desktop: ref DesktopState)
{
    revisions := desktop.localrevisions;
    if (revisions == nil) {
        return;
    }
    desktop.localsource = (hd revisions).after;
    count := len tl revisions;
    desktop.localincludes = array[count] of (string, array of byte);
    for (index := 0; index < count; ++index) {
        revisions = tl revisions;
        edit := hd revisions;
        desktop.localincludes[index] = (edit.path, array of byte edit.after);
    }
    desktop.localrevisions = nil;
    publishlocaldebug(desktop);
}


# EN: Retire the detached local task through its console before optionally rebuilding its editor.
# RU: Завершить отсоединённую локальную задачу через консоль и при необходимости пересобрать исходник.
finishlocaldebug(desktop: ref DesktopState, restart: int)
{
    owner := desktop.localeditor;
    console := desktop.localconsole;
    source := 0;
    for (slot := 0; slot < len desktop.windows; slot++) {
        pane := desktop.windows[slot];
        if (pane != nil && pane == owner) {
            source = slot + 1;
        }
        if (pane != nil && pane == console) {
            panecall(pane, Idedeskpane->Shutdown, "", nil);
            desktop.windows[slot] = nil;
            desktop.shown[slot].kind = 0;
            desktop.request.operation = Idedesktop->Remove;
            desktop.request.window = slot + 1;
            desktop.view = deskcall(desktop.layout, desktop.request);
            desktop.active = desktop.view.focus;
            desktop.refresh = 1;
        }
    }
    clearlocaldebug(desktop);
    if (restart) {
        buildcommand(desktop, source, Idetools->DebugBuffer);
    }
}
