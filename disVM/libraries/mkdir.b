# Copyright (c) 2026 bhgv
# EN: Create directories through Sys in the invoking shell's namespace.
# RU: Создавать каталоги через Sys в пространстве имён вызвавшего shell.
implement Mkdir;
include "sys.m";
include "draw.m";


# EN: Executable shell module, owns no persistent state.
# RU: Исполняемый модуль shell без постоянного состояния.
Mkdir: module {
    init: fn(nil: ref Draw->Context, arguments: list of string); # Shell entry point / вход из shell.
};


# EN: Create path with the default mode. With parents, create missing ancestors
# and accept a directory that already exists. Return a shell diagnostic on failure.
# RU: Создать path с правами по умолчанию. При parents создать отсутствующих
# предков и принять существующий каталог. При сбое вернуть диагностику shell.
create(sys: Sys, path: string, parents: int): string
{
    if (path == "") {
        return "empty directory name";
    }
    if (parents) {
        while (len path > 1 && path[len path - 1] == '/') {
            path = path[:len path - 1];
        }
        (status, info) := sys->stat(path);
        if (status == 0) {
            if (info.mode & Sys->DMDIR) {
                return "";
            }
            return "exists and is not a directory";
        }
        split := len path - 1;
        while (split > 0 && path[split] != '/') {
            split--;
        }
        if (split > 0) {
            failure := create(sys, path[:split], parents);
            if (failure != "") {
                return failure;
            }
        }
    }
    fd := sys->create(path, Sys->OREAD, Sys->DMDIR | 8r777);
    if (fd != nil) {
        return "";
    }
    failure := sys->sprint("%r");
    if (parents) {
        (status, info) := sys->stat(path);
        if (status == 0 && (info.mode & Sys->DMDIR)) {
            return "";
        }
    }
    return failure;
}


# EN: Parse mkdir [-p] [--] directory ... and report per-path errors to stderr.
# RU: Разобрать mkdir [-p] [--] каталог ... и вывести ошибки путей в stderr.
init(nil: ref Draw->Context, arguments: list of string)
{
    sys := load Sys Sys->PATH;
    paths := tl arguments;
    parents := 0;
    while (paths != nil && len hd paths > 0 && (hd paths)[0] == '-') {
        option := hd paths;
        paths = tl paths;
        if (option == "--") {
            break;
        }
        if (option != "-p") {
            raise "fail: usage: mkdir [-p] [--] directory ...";
        }
        parents = 1;
    }
    if (paths == nil) {
        raise "fail: usage: mkdir [-p] [--] directory ...";
    }
    failed := 0;
    for (; paths != nil; paths = tl paths) {
        path := hd paths;
        message := create(sys, path, parents);
        if (message != "") {
            sys->fprint(sys->fildes(2), "mkdir: %s: %s\n", path, message);
            failed = 1;
        }
    }
    if (failed) {
        raise "fail: mkdir";
    }
}
