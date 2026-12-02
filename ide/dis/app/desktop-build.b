# Copyright (c) 2026 bhgv
# EN: Dispatch build toolbar commands through the existing desktop pane owners.
# RU: Передача команд тулбара сборки владельцам окон рабочего стола.


# EN: Use source slot for Build or Error. Reveal the console for Log, or the
# source after a successful Error. A return of zero keeps the focus as it is.
# panes and windows are borrowed; the callbacks wait for pane acknowledgements.
# RU: Обработать Build или Error в окне source. Для Log открыть консоль.
# После успешного Error показать окно исходника. Ноль оставляет фокус прежним.
# panes и windows заимствуются; вызовы ожидают ответов владельцев окон.
buildcommand(panes: Idedeskpane, windows: array of chan of Idedeskpane->Request, source, action: int): int
{
    console := windows[1];
    if (action == Idetools->BuildLog) {
        return 2;
    }
    if (!source) {
        panecall(console, panes->SetText, "Select a source editor to build or show its error.", nil);
        return 2;
    }
    if (action == Idetools->BuildDiagnostic) {
        result := panecall(windows[source - 1], panes->Diagnostic, "", nil);
        if (result.status == Idecore->Ok) {
            return source;
        }
        panecall(console, panes->SetText, result.diagnostic, nil);
        return 2;
    }
    result := panecall(windows[source - 1], panes->Build, "", nil);
    panecall(console, panes->SetText, result.diagnostic, nil);
    return 0;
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
