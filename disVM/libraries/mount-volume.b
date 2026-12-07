# Copyright (c) 2026 bhgv
# EN: Mount a file-backed volume from the Inferno shell's existing namespace.
# RU: Смонтировать файловый том из текущего пространства имён оболочки Inferno.
implement Mountvolume;
include "sys.m";
include "draw.m";
include "vfsnative.m";

Mountvolume: module {
    init: fn(context: ref Draw->Context, arguments: list of string);
};


# EN: Parse borrowed shell arguments. Mount a readable archive or an SQLite
# volume in the shared shell namespace; report native errors through sh.
# RU: Разобрать аргументы. Подключить архив или том SQLite в пространстве
# имён оболочки; вернуть нативную ошибку через sh.
init(context: ref Draw->Context, arguments: list of string)
{
    sys := load Sys Sys->PATH;
    args := tl arguments;
    usage := "fail:usage: mount [-t archive|sqlite|sqlite-ro] SOURCE TARGET or mount -u TARGET";
    kind := 0;
    if (args != nil && hd args == "-u") {
        args = tl args;
        if (len args != 1)
            raise usage;
        if (sys->unmount(nil, hd args) < 0)
            raise sys->sprint("fail:mount: %r");
        return;
    }
    if (args != nil && hd args == "-t") {
        args = tl args;
        if (args == nil)
            raise usage;
        case hd args {
            "archive" =>
                kind = 0;
            "sqlite" =>
                kind = 1;
            "sqlite-ro" =>
                kind = 2;
            * =>
                raise usage;
        }
        args = tl args;
    }
    if (len args != 2)
        raise usage;
    vfs := load Vfsnative Vfsnative->PATH;
    if (vfs == nil)
        raise sys->sprint("fail:mount: %r");
    if (vfs->mountvolume(hd args, hd tl args, kind) < 0)
        raise sys->sprint("fail:mount: %r");
}
