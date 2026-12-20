# Copyright (c) 2026 bhgv
# EN: Build the checked course examples in a writable staging directory.
# RU: Собрать проверяемые примеры курса в отдельном каталоге для записи.
implement CourseBuild;
include "sys.m";
include "fircompiler.m";
include "idefileops.m";

CourseBuild: module { init: fn(); };

# EN: Compile each named source with the IDE project compiler and emit one new SWF.
# RU: Собрать каждый исходник компилятором проектов IDE и записать новый SWF.
init()
{
    sys := load Sys Sys->PATH;
    compiler := load Fircompiler Fircompiler->PATH;
    files := load Idefileops Idefileops->PATH;
    if (compiler == nil || files == nil) {
        raise "fail: compiler service unavailable";
    }
    (modelstatus, model) := files->readbytes(sys, "model/nextStep.as3", Fircompiler->MaxWorkspaceSource);
    if (modelstatus != Idefileops->Ok) {
        raise "fail: read model/nextStep.as3";
    }
    inputs := array[] of {("/course/model/nextStep.as3", model)};
    examples := array[] of {"Hello", "Steps", "ProgressDemo"};
    for (i := 0; i < len examples; i++) {
        name := examples[i];
        (status, source) := files->readbytes(sys, name + ".as3", Fircompiler->MaxWorkspaceSource);
        if (status != Idefileops->Ok) {
            raise "fail: read " + name;
        }
        (stage, movie, nil, diagnostic, nil, line, nil, nil, path, detail) :=
            compiler->compileproject(1, 0, source, "/course/" + name + ".as3", inputs);
        if (stage != Fircompiler->Ok) {
            raise sys->sprint("fail: %s:%d: %s %s", path, line, detail, diagnostic);
        }
        if (files->writebytes(sys, name + ".swf", movie, 1) != Idefileops->Ok) {
            raise "fail: choose a fresh build directory";
        }
    }
}
