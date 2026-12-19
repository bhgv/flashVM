# Copyright (c) 2026 bhgv
# EN: Stage attached-source revisions and read exact compiled source snapshots.
# RU: Хранить редакции исходников и читать снимки собранного кода подключённой VM.

# EN: Read the compiled bytes from the same fid that supplied the advertised image epoch.
# RU: Прочитать собранные байты из того же fid, который сообщил поколение образа.
readdebugarchive(sys: Sys, epoch: string, offset, length: int): (int, string)
{
    if (sys == nil || epoch == "" || len epoch > 31 || length > 262144 ||
        offset < len epoch + 2 || offset > 20971520 - length) {
        return (0, "");
    }
    for (i := 0; i < len epoch; ++i) {
        if (epoch[i] < '0' || epoch[i] > '9') {
            return (0, "");
        }
    }
    fd := sys->open("/debug-target/.debug-sources", Sys->OREAD);
    if (fd == nil) {
        return (0, "");
    }
    header := array[len epoch + 1] of byte;
    if (sys->readn(fd, header, len header) != len header || string header != epoch + "\n" ||
        sys->seek(fd, big offset, Sys->SEEKSTART) != big offset) {
        return (0, "");
    }
    data := array[length] of byte;
    if (length != 0 && sys->readn(fd, data, length) != length) {
        return (0, "");
    }
    return (1, string data);
}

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
