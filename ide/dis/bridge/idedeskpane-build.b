# Copyright (c) 2026 bhgv
# EN: Compile checked editor revisions and hand off immutable launch artifacts.
# RU: Собирать проверенные ревизии редактора и передавать неизменяемые образы запуска.


# EN: Explain a Limbo include in a failed ActionScript build without changing the selected language.
# RU: Объяснить директиву Limbo после ошибки сборки ActionScript, сохранив выбранный язык.
limboincludehint(label, source: string): string
{
    kind := language(label);
    if (kind != Fircompiler->AS1 && kind != Fircompiler->AS2 && kind != Fircompiler->AS3) {
        return "";
    }
    start := 0;
    while (start < len source && (source[start] == ' ' || source[start] == '\t' ||
        source[start] == '\r' || source[start] == '\n')) {
        ++start;
    }
    if (start + 8 >= len source || source[start:start+7] != "include" ||
        (source[start+7] != ' ' && source[start+7] != '\t')) {
        return "";
    }
    start += 8;
    while (start < len source && (source[start] == ' ' || source[start] == '\t')) {
        ++start;
    }
    if (start >= len source || source[start] != '"') {
        return "";
    }
    end := start + 1;
    while (end < len source && source[end] != '"' && source[end] != '\n' && source[end] != '\r') {
        ++end;
    }
    if (end < len source && source[end] == '"' && end - start > 3 && source[end-2:end] == ".m") {
        return "This source begins with a Limbo include. For a draft, choose Build → Use Limbo.";
    }
    return "";
}


# EN: Build or retrieve the diagnostic for revision in this borrowed build owner.
# Return status, diagnostic, location, optional image/map and diagnostic selection.
# RU: Собрать revision или получить диагностику у владельца сборки. Вернуть
# статус, сообщение, координаты, образ и карту запуска и выделение ошибки.
compilepane(panel: Idebuildpanel, builds: chan of Idebuildpanel->Request,
            revision: int, label: string, operation: int, intent: string, includes: array of (string, array of byte)):
    (int, string, ref Failure, array of byte, array of byte, Idecore->Reply)
{
    empty: Idecore->Reply;
    if (builds == nil) {
        return (Idecore->Invalid, "Compiler unavailable", nil, nil, nil, empty);
    }
    sourcekind := language(label);
    diagnostic := operation == Diagnostic;
    launching := !diagnostic && (intent == "run" || intent == "debug");
    if (launching && sourcekind == Fircompiler->Limbo && len label >= 3 && label[len label-3:] == ".bs") {
        return (Idecore->Invalid, "Select a Limbo .b program with an entry point.", nil, nil, nil, empty);
    }
    if (sourcekind == 0 && !diagnostic) {
        return (Idecore->Invalid, "Choose .b, .bs, .as, .as1, .as2 or .as3 before Build.", nil, nil, nil, empty);
    }
    command := panel->Build;
    target := Fircompiler->Swf;
    optimize := 1;
    if (sourcekind == Fircompiler->Limbo) {
        target = Fircompiler->Dis;
    } else if (sourcekind == Fircompiler->AS3) {
        target = Fircompiler->Swf9;
    }
    if (intent == "compile") {
        if (sourcekind != Fircompiler->Limbo && sourcekind != Fircompiler->AS3) {
            target = Fircompiler->Fir;
        }
        optimize = 0;
    } else if (intent == "debug") {
        optimize = 0;
        if (sourcekind != Fircompiler->Limbo) {
            target = Fircompiler->DebugSwf;
        }
    }
    if (diagnostic) {
        command = panel->Diagnostic;
    }
    answers := chan of Idebuildpanel->Reply;
    builds <-= Idebuildpanel->Request(1, command, revision, sourcekind, target, optimize, label, includes, answers);
    built := <-answers;
    failure: ref Failure;
    if (built.location != nil) {
        point := built.location;
        failure = ref Failure(point.file, point.note, point.line, point.offset, point.length, built.includesource);
    }
    message := "Build status=" + string built.status + " stage=" + string built.compiler + " " + built.diagnostic;
    if (built.status == panel->NoDiagnostic && failure == nil) {
        message = "No selectable source error for this revision. " + built.diagnostic;
    }
    if (built.status == panel->Conflict) {
        return (Idecore->Conflict, message, failure, nil, nil, empty);
    }
    if (built.status != panel->Ok) {
        return (Idecore->Invalid, message, failure, nil, nil, empty);
    }
    if (!launching) {
        if (sourcekind == Fircompiler->AS3) {
            return (Idecore->Ok, message, nil, nil, built.debug, built.document);
        }
        return (Idecore->Ok, message, nil, nil, nil, built.document);
    }
    builds <-= Idebuildpanel->Request(1, panel->Artifact, revision, 0, 0, 0, "", nil, answers);
    image := <-answers;
    if (image.status != panel->Ok || len image.artifact == 0) {
        return (Idecore->Invalid, "Could not read the compiled buffer.", nil, nil, nil, empty);
    }
    symbols: array of byte;
    if (intent == "debug" || sourcekind == Fircompiler->AS3) {
        symbols = image.debug;
    }
    return (Idecore->Ok, "Compiled " + label + " from the editor buffer.", nil, image.artifact, symbols, image.document);
}
