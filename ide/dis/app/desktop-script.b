# Copyright (c) 2026 bhgv
# EN: Receive shell errors and reveal them through the ordinary source pane.
# RU: Получение ошибок shell и переход к ним через штатное окно исходника.


# EN: Copied diagnostic from the shell's native scope.
# RU: Копия диагностики области оболочки.
Scriptfault: adt
{
    path: string; # Logical source path in the workspace.
    line: int; # One-based physical line, zero if unknown.
    offset: int; # Compiler byte position or -1.
    length: int; # Compiler byte span.
    column: int; # Runtime scalar column or -1.
    endcolumn: int; # Runtime exclusive column or -1.
    note: string; # The actual compiler or exception message.
    trace: string; # Optional multi-line backtrace.
    kind: int; # Limboscript Diagnostic or Edit.
};


# EN: Start a dedicated receiver after this desktop establishes its inherited
# scope. Borrow output until process shutdown. Return its real PID or zero.
# RU: Запустить отдельного читателя после назначения области рабочего стола.
# output заимствуется до конца работы. Вернуть настоящий PID либо ноль.
startscriptfaults(control: Processctl, output: chan of ref Scriptfault): int
{
    scripts := load Limboscript Limboscript->PATH;
    if (scripts == nil || control == nil || !scripts->listen()) {
        return 0;
    }
    ready := chan of int;
    spawn readscriptfaults(scripts, control, output, ready);
    return <-ready;
}


# EN: Await native copies and forward them in order. Shutdown uses the existing
# Processctl cancellation, including when output or the native receiver is idle.
# RU: Ждать нативные копии и пересылать по порядку. Processctl отменяет задачу
# как при ожидании нативного события, так и при записи в output.
readscriptfaults(scripts: Limboscript, control: Processctl, output: chan of ref Scriptfault, ready: chan of int)
{
    ready <-= control->pid();
    for (;;) {
        (path, line, offset, length, column, endcolumn, note, trace, kind) := scripts->recv();
        if (kind == Limboscript->Transfer) {
            continue;
        }
        if (path == "") {
            return;
        }
        output <-= ref Scriptfault(path, line, offset, length, column, endcolumn, note, trace, kind);
    }
}


# EN: Open the error through the same revision-checked source operation as
# Build. Return the destination slot and any newly opened path for registration.
# RU: Открыть ошибку штатной операцией Build с проверкой ревизии. Вернуть
# номер окна и путь вновь открытого файла для регистрации.
revealscript(sys: Sys, panes: Idedeskpane, files: Idefileops, windows: array of chan of Idedeskpane->Request,
    shown: array of Idedeskpane->Reply, notices: chan of int, fault: ref Scriptfault): (int, string)
{
    location: ref Uibridge->Message;
    if (fault.kind == Limboscript->Diagnostic) {
        location = ref Uibridge->Message(Uibridge->Request, 2, fault.line, 0,
            fault.offset, fault.length, "");
        if (fault.column >= 0) {
            location.id = 3;
            location.first = fault.column;
            location.second = fault.endcolumn;
        }
    }
    (selected, opened, problem) := openbuilderror(sys, panes, files, windows, shown, notices,
        fault.path, fault.note, location, nil);
    if (!selected) {
        panecall(windows[1], panes->SetText, fault.note + "\n" + fault.trace + "\n" + problem, nil);
        return (2, "");
    }
    return (selected, opened);
}
