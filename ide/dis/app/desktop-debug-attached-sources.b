# Copyright (c) 2026 bhgv
# EN: Stage attached-source revisions in the debugger's virtual workspace.
# RU: Хранить применённые исходники подключения в виртуальной области отладчика.


# EN: Admit exactly the acknowledged editor revision, keeping the executing baseline.
# RU: Принять точно подтверждённую ревизию редактора и сохранить исходный текст программы.
applyattachedsource(desktop: ref DesktopState, owner: chan of Idedeskpane->Request, revision: int): Idedeskpane->Reply
{
    event := ref Uibridge->Message(Uibridge->Request, 0, 0, revision, 0, 0, "");
    result := panecall(owner, Idedeskpane->CheckRevision, "", event);
    if (result.status != Idecore->Ok) {
        return result;
    }
    path := result.path;
    if (path[0] != '/') {
        path = "/" + path;
    }
    before := result.launchsource;
    accepted := desktop.attachedsources;
    for (; accepted != nil && (hd accepted).path != path; accepted = tl accepted) {
    }
    if (accepted != nil) {
        before = (hd accepted).after;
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
    result.transfer = nil;
    return result;
}


# EN: Supply the paused application with pending edits and its previously built buffers.
# RU: Передать остановленной программе правки и ранее собранные буферы.
attachedbuildrevisions(desktop: ref DesktopState): list of ref Idedebug->Edit
{
    edits := desktop.debugedits;
    for (old := desktop.attachedsources; old != nil; old = tl old) {
        edit := hd old;
        if (!localeditcontains(desktop.debugedits, edit.path)) {
            edits = ref Idedebug->Edit(edit.path, edit.after, edit.after, 1) :: edits;
        }
    }
    return edits;
}


# EN: Deliver admitted copies before the associated stop refreshes open source tabs.
# RU: Передать принятый текст до обновления открытых вкладок по новой остановке.
sendattachedsources(desktop: ref DesktopState)
{
    desktop.attachedpublish = 0;
    sendrun(desktop, 5, "\n\n\n");
    for (sources := desktop.attachedsources; sources != nil; sources = tl sources) {
        source := hd sources;
        sendrun(desktop, 5, runhex(array of byte source.path) + "\n" +
            runhex(array of byte source.after) + "\n\n");
    }
}
