# Copyright (c) 2026 bhgv
# EN: Show rejected replacement diagnostics through the ordinary source pane.
# RU: Показывать ошибки отклонённой пересборки в штатном редакторе исходника.


# EN: Verify the compiled source before selecting the error. Leave the debugger's
# retained stop alone. Return a console explanation if no editor can mark it.
# RU: Сверить снимок компилятора перед выделением ошибки. Остановка отладчика
# сохраняется. При недоступной отметке вернуть пояснение для консоли.
revealdebugfailure(desktop: ref DesktopState, failure: ref Idedebug->BuildError): string
{
    panes := desktop.panes;
    windows := desktop.windows;
    location := ref Uibridge->Message(Uibridge->Request, 2, failure.line, 0,
        failure.offset, failure.length, "");
    slot := 0;
    opened, problem: string;
    if (desktop.localdebug != nil && failure.path == desktop.localpath) {
        (slot, problem) = openlocaldebug(desktop, failure.path);
        if (slot != 0) {
            editor := windows[slot - 1];
            current := panecall(editor, panes->Snapshot, "", nil);
            location.flags = current.revision;
            location.text = string failure.source;
            marked := panecall(editor, panes->MarkDiagnostic, failure.note, location);
            if (marked.status != Idecore->Ok) {
                return "The open draft differs from the compiled revision or its error location is stale: " + failure.path;
            }
        }
    } else {
        (slot, opened, problem) = openbuilderror(desktop.sys, panes, desktop.files, windows, desktop.shown,
            desktop.notices, failure.path, failure.note, location, failure.source);
    }
    if (slot == 0) {
        return problem;
    }
    if (opened != "") {
        desktop.mdirevision = registersource(desktop.membership, desktop.mdirevision, slot, panes->Editor,
            desktop.families, desktop.draftnames, opened);
    }
    if (desktop.active != slot && desktop.modal == 0 && !desktop.closing) {
        panefocuslost(windows[desktop.active - 1], panes, desktop.codec);
        desktop.active = slot;
        desktop.control = 0;
        desktop.shift = 0;
        if (desktop.shown[slot - 1].kind != 0) {
            desktop.request.operation = desktop.desk->Select;
            desktop.request.window = slot;
            desktop.view = deskcall(desktop.layout, desktop.request);
        }
    }
    return "";
}
