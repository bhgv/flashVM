# Copyright (c) 2026 bhgv
# EN: Read models and paged directory entries without an editor owner.
# RU: Читать модели и страницы каталога без владельца редактора.
implement ViewerFiles;
include "sys.m";
include "draw.m";
include "idefileops.m";


# EN: Read-only test entry. No GUI context or arguments required.
# RU: Точка входа теста чтения. Контекст GUI и аргументы не нужны.
ViewerFiles: module
{
    init: fn(nil: ref Draw->Context, nil: list of string);
};
include "desktop-file-edit.b";
include "desktop-viewer-files.b";


# EN: Check both page flags and complete snapshots in the injected test directory.
# RU: Сверить флаги страниц и полные снимки во временном каталоге теста.
init(nil: ref Draw->Context, nil: list of string)
{
    sys := load Sys Sys->PATH;
    files := load Idefileops Idefileops->PATH;
    if (files == nil) {
        raise "fail: file module";
    }
    first := viewerlist(sys, "@MODEL_DIR@", 0);
    second := viewerlist(sys, "@MODEL_DIR@", 10);
    if (len first < 2 || len second < 2 || first[0:2] != "1\n" || second[0:2] != "0\n") {
        raise "fail: pagination";
    }
    model := viewerread(sys, files, "@MODEL_DIR@/woman.smd");
    if (len model < 70000 || model[0:11] != "kversion 1\n") {
        raise "fail: full model copy";
    }
    crystal := viewerread(sys, files, "@MODEL_DIR@/brilliant.stl");
    if (len crystal < 100 || crystal[0:17] != "ksolid Brilliant\n" ||
        crystal[len crystal - 19:] != "endsolid Brilliant\n") {
        raise "fail: STL source copy";
    }
    boat := viewerread(sys, files, "@MODEL_DIR@/boat.obj");
    if (len boat < 100 || boat[0:3] != "k# ") {
        raise "fail: OBJ source copy";
    }
    if (viewerread(sys, files, "@MODEL_DIR@/space name.obj") != "kv 0 0 0\n" ||
        viewerread(sys, files, "@MODEL_DIR@/bad.txt") != "!" ||
        viewerread(sys, files, "@MODEL_DIR@/large.txt") != "!" ||
        viewerread(sys, files, "@MODEL_DIR@") != "!" ||
        viewerlist(sys, "@MODEL_DIR@/woman.smd", 0) != "!" ||
        viewerlist(sys, "@MODEL_DIR@/../models", 0) != "!") {
        raise "fail: checked read";
    }
    sys->print("PASS viewer file pages, real OBJ/STL/SMD, spaces, invalid UTF-8 and size\n");
}
