# Copyright (c) 2026 bhgv
# EN: Compile candidate sources through the same native compiler as the IDE.
# RU: Компилировать кандидатов тем же нативным компилятором, что и IDE.
implement HelpPreflight;
include "sys.m";
include "fircompiler.m";
include "idefileops.m";

HelpPreflight: module
{
    init: fn(); # Compile the staged manifest, without executing any candidate.
};


# EN: Compile one immutable entry with its staged dependencies in VFS.
# RU: Собрать неизменяемую точку входа с подготовленными зависимостями VFS.
compile(native: Fircompiler, language: int, code: array of byte, path: string): (int, string)
{
    if (language == Fircompiler->AS1 || language == Fircompiler->AS2) {
        (stage, nil, nil, message, nil, nil, nil, nil, nil, nil) :=
            native->compilelegacy(language, Fircompiler->Swf, 0, code, path, nil);
        return (stage, message);
    }
    if (language == Fircompiler->AS3) {
        (stage, nil, nil, message, nil, nil, nil, nil, nil, nil) :=
            native->compileproject(0, 0, code, path, nil);
        return (stage, message);
    }
    (stage, nil, nil, message, nil, nil, nil, nil, nil, nil) :=
        native->compile(Fircompiler->Limbo, Fircompiler->Dis, 0, code, path);
    return (stage, message);
}


# EN: Read one candidate per manifest row, report actual compiler results.
# RU: Прочитать кандидата из каждой строки манифеста и вывести результат компилятора.
init()
{
    sys := load Sys Sys->PATH;
    file := load Idefileops Idefileops->PATH;
    native := load Fircompiler Fircompiler->PATH;
    if (sys == nil || file == nil || native == nil) {
        raise "help preflight: services unavailable";
    }
    (status, manifest) := file->read(sys, "candidates.tsv", Idefileops->MaxBytes);
    if (status != Idefileops->Ok) {
        raise "help preflight: manifest unavailable";
    }
    (nil, rows) := sys->tokenize(manifest, "\n");
    for (; rows != nil; rows = tl rows) {
        (size, fields) := sys->tokenize(hd rows, "\t");
        if (size != 3) {
            raise "help preflight: invalid row";
        }
        key := hd fields;
        language := int hd tl fields;
        path := hd tl tl fields;
        (found, info) := sys->stat(path);
        result := Idefileops->Io;
        code: array of byte;
        if (found >= 0 && info.length >= big 0 && info.length <= big Idefileops->MaxBytes) {
            limit := int info.length;
            if (limit == 0) {
                limit = 1;
            }
            (result, code) = file->readbytes(sys, path, limit);
        }
        stage := Fircompiler->Resource;
        message := "could not read staged source";
        if (result == Idefileops->Ok) {
            (stage, message) = compile(native, language, code, path);
        }
        (nil, lines) := sys->tokenize(message, "\n\r\t");
        note := "";
        if (lines != nil) {
            note = hd lines;
        }
        sys->print("HELP-PREFLIGHT\t%s\t%d\t%s\n", key, stage, note);
    }
}
