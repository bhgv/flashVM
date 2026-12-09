# Copyright (c) 2026 bhgv
# EN: Own local Dis source identity and accept applied editor revisions in memory.
# RU: Хранить исходник локального Dis и принимать ревизии редактора в памяти.


# EN: Retire the desktop's associations for this local run. The console owns the actual task.
# RU: Удалить связи локального прогона на столе. Самой задачей владеет консоль.
clearlocaldebug(desktop: ref DesktopState)
{
    desktop.localdebug = nil;
    desktop.localconsole = nil;
    desktop.localeditor = nil;
    desktop.localpath = nil;
    desktop.localsource = nil;
}


# EN: Deliver the admitted source and its ordinary editor slot to the paired view.
# RU: Передать принятый исходник и номер штатного редактора парному представлению.
publishlocaldebug(desktop: ref DesktopState)
{
    if (!desktop.paired) {
        return;
    }
    slot := 0;
    for (index := 0; index < len desktop.windows && desktop.localeditor != nil; index++) {
        if (desktop.windows[index] == desktop.localeditor) {
            slot = index + 1;
            break;
        }
    }
    sendrun(desktop, 1, runhex(array of byte desktop.localpath) + "\n" +
        runhex(array of byte desktop.localsource) + "\n" + string slot + "\n");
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
    if (desktop.debugedits != nil) {
        source = (hd desktop.debugedits).after;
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
applylocaldebug(desktop: ref DesktopState, revision: int): Idedeskpane->Reply
{
    result := panecall(desktop.localeditor, Idedeskpane->FetchSource, "", nil);
    if (result.status == Idecore->Ok && result.revision == revision) {
        desktop.debugedits = nil;
        if (result.transfer != desktop.localsource) {
            desktop.debugedits = ref Idedebug->Edit(desktop.localpath, desktop.localsource, result.transfer) :: nil;
        }
    } else {
        result.status = Idecore->Conflict;
        result.diagnostic = "The editor revision changed before Apply.";
    }
    result.transfer = nil;
    return result;
}
