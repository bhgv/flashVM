# Copyright (c) 2026 bhgv
# EN: Compile installed help examples in a writable staging directory.
# RU: Собрать запускаемые примеры справки в отдельном каталоге для записи.
implement HelpExampleBuild;
include "sys.m";
include "fircompiler.m";
include "idefileops.m";

HelpExampleBuild: module { init: fn(); };


# EN: Compile the manifest-selected sources with the ordinary desktop compiler.
# RU: Собрать исходники из указателя штатным компилятором рабочего стола.
init()
{
    sys := load Sys Sys->PATH;
    compiler := load Fircompiler Fircompiler->PATH;
    files := load Idefileops Idefileops->PATH;
    if (compiler == nil || files == nil) {
        raise "fail: help example compiler unavailable";
    }
    (status, listdata) := files->readbytes(sys, "examples.txt", 1024);
    if (status != Idefileops->Ok) {
        raise "fail: help example manifest missing";
    }
    (count, names) := sys->tokenize(string listdata, "\n");
    if (count < 1 || count > 32) {
        raise "fail: invalid help example manifest";
    }
    for (; names != nil; names = tl names) {
        name := hd names;
        (sourceStatus, source) := files->readbytes(sys, name+".as3", Fircompiler->MaxWorkspaceSource);
        if (sourceStatus != Idefileops->Ok) {
            raise "fail: read help example "+name;
        }
        (stage, movie, nil, diagnostic, nil, line, nil, nil, path, detail) :=
            compiler->compileproject(1, 0, source, "/examples/"+name+".as3", nil);
        if (stage != Fircompiler->Ok) {
            raise sys->sprint("fail: %s:%d: %s %s", path, line, detail, diagnostic);
        }
        if (files->writebytes(sys, name+".swf", movie, 1) != Idefileops->Ok) {
            raise "fail: write help example "+name;
        }
    }
}
