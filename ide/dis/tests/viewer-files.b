# Copyright (c) 2026 bhgv
# EN: Read models and paged directory entries without an editor owner.
# RU: Читать модели и страницы каталога без владельца редактора.
implement ViewerFiles;
include "sys.m";
include "draw.m";
include "idefileops.m";
ViewerFiles: module { init: fn(nil: ref Draw->Context, nil: list of string); };
include "desktop-file-edit.b";
include "desktop-viewer-files.b";

init(nil: ref Draw->Context, nil: list of string)
{
    sys := load Sys Sys->PATH;
    files := load Idefileops Idefileops->PATH;
    if (files == nil) { raise "fail: file module"; }
    first := viewerlist(sys, "@MODEL_DIR@", 0);
    second := viewerlist(sys, "@MODEL_DIR@", 10);
    if (len first < 2 || len second < 2 || first[0:2] != "1\n" || second[0:2] != "0\n")
        raise "fail: pagination";
    model := viewerread(sys, files, "@MODEL_DIR@/woman.smd");
    if (len model < 70000 || model[0:11] != "kversion 1\n")
        raise "fail: full model copy";
    if (viewerread(sys, files, "@MODEL_DIR@/space name.obj") != "kv 0 0 0\n" ||
        viewerread(sys, files, "@MODEL_DIR@/bad.txt") != "!" ||
        viewerread(sys, files, "@MODEL_DIR@/large.txt") != "!" ||
        viewerread(sys, files, "@MODEL_DIR@") != "!" ||
        viewerlist(sys, "@MODEL_DIR@/woman.smd", 0) != "!" ||
        viewerlist(sys, "@MODEL_DIR@/../models", 0) != "!")
        raise "fail: checked read";
    sys->print("PASS viewer file pages, real SMD, spaces, invalid UTF-8 and size\n");
}
